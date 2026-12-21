// queuetest
// Reproducible tests for the two-level queue scheduler (Module 10).
// Every check prints the expected and the actual value.
//
//   1. normal operation   : demotion, sleepers stay high
//   2. boundary conditions: slice edge (1 tick vs 2 ticks), fork from a
//                           low-queue parent, reaped pid, trace overflow
//   3. invalid input      : bad pids, bad arguments, bad buffer
//   4. priority boost     : boost on vs boost off
//
// Run with one CPU so that tick counts are exact:  make qemu CPUS=1

#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/schedtrace.h"
#include "user/user.h"

static struct schedevent buf[TRACE_SIZE];
static int total, failures;

static void
check(char *name, int expected, int actual)
{
  total++;
  if (expected == actual) {
    printf("  [PASS] %s: expected %d, got %d\n", name, expected, actual);
  } else {
    failures++;
    printf("  [FAIL] %s: expected %d, got %d\n", name, expected, actual);
  }
}

static void
check_atleast(char *name, int min, int actual)
{
  total++;
  if (actual >= min) {
    printf("  [PASS] %s: expected >= %d, got %d\n", name, min, actual);
  } else {
    failures++;
    printf("  [FAIL] %s: expected >= %d, got %d\n", name, min, actual);
  }
}

// Run fn() in a child process; return the child's exit status.
static int
runchild(int (*fn)(void))
{
  int status = -1;
  int pid = fork();

  if (pid < 0) {
    printf("queuetest: fork failed\n");
    exit(1);
  }
  if (pid == 0)
    exit(fn());
  wait(&status);
  return status;
}

// Wait for the next timer tick.
static void
waittick(void)
{
  int t = uptime();
  while (uptime() == t)
    ;
}

// ---- child bodies; each returns 0 on success -------------------------

// Spin until the scheduler demotes us. 2 = did not start in HIGH,
// 1 = never demoted within 100 ticks.
static int
child_cpu_demoted(void)
{
  int t0 = uptime();

  if (getqueue(getpid()) != QHIGH)
    return 2;
  while (getqueue(getpid()) == QHIGH)
    if (uptime() - t0 > 100)
      return 1;
  return 0;
}

// A little work, then sleep, ten times: must stay in HIGH.
static int
child_sleeper(void)
{
  volatile int x = 0;

  for (int r = 0; r < 10; r++) {
    for (int i = 0; i < 10000; i++)
      x += i;
    if (getqueue(getpid()) != QHIGH)
      return 1;
    pause(1);
  }
  return 0;
}

// Work for exactly one tick (slice is 2), then sleep, five times.
static int
child_one_tick(void)
{
  for (int r = 0; r < 5; r++) {
    waittick();
    if (getqueue(getpid()) != QHIGH)
      return 1;
    pause(1);
  }
  return 0;
}

// Work for exactly two ticks (the whole slice): must be demoted.
static int
child_two_ticks(void)
{
  waittick();
  waittick();
  return getqueue(getpid()) == QLOW ? 0 : 1;
}

// Get demoted, then fork: the grandchild must start in HIGH.
static int
child_low_parent(void)
{
  int status = -1;
  int pid;

  if (child_cpu_demoted() != 0)
    return 2;
  pid = fork();
  if (pid < 0)
    return 3;
  if (pid == 0)
    exit(getqueue(getpid()) == QHIGH ? 0 : 1);
  wait(&status);
  return status;
}

// Run a CPU-bound child for 40 ticks with the boost set to 'period'
// ticks (0 = off), tracing on. Returns how many times that child was
// boosted from LOW to HIGH.
static int
count_boosts(int period)
{
  int pid, n, c = 0;

  setboost(period);
  schedtrace(1);
  pid = fork();
  if (pid < 0) {
    printf("queuetest: fork failed\n");
    exit(1);
  }
  if (pid == 0) {
    int t0 = uptime();
    while (uptime() - t0 < 40)
      ;
    exit(0);
  }
  wait(0);
  schedtrace(0);
  n = getschedtrace(buf, TRACE_SIZE);
  for (int e = 0; e < n; e++)
    if (buf[e].pid == pid && buf[e].event == EV_BOOST)
      c++;
  setboost(0);
  return c;
}

int
main(void)
{
  int pid, n, dropped;

  printf("queuetest: two-level queue scheduler tests\n");
  setboost(0); // boost off for tests 1-3

  printf("\nTest 1: normal operation\n");
  check("CPU-bound child starts HIGH, ends LOW", 0, runchild(child_cpu_demoted));
  check("sleeping child stays HIGH for 10 rounds", 0, runchild(child_sleeper));
  check("this process has a valid queue (>= 0)", 1, getqueue(getpid()) >= 0);

  printf("\nTest 2: boundary conditions\n");
  check("1 tick of work then sleep (x5) stays HIGH", 0,
        runchild(child_one_tick));
  check("2 ticks of work (whole slice) is demoted", 0,
        runchild(child_two_ticks));
  check("child of a LOW parent starts in HIGH", 0, runchild(child_low_parent));
  pid = fork();
  if (pid == 0)
    exit(0);
  wait(0);
  check("getqueue of an already reaped child", -1, getqueue(pid));
  // Trace overflow: about 3 events per fork/exit/wait round.
  schedtrace(1);
  for (int i = 0; i < 450; i++) {
    pid = fork();
    if (pid == 0)
      exit(0);
    wait(0);
  }
  dropped = schedtrace(0);
  n = getschedtrace(buf, TRACE_SIZE);
  check("full trace buffer holds exactly TRACE_SIZE events", TRACE_SIZE, n);
  check_atleast("events beyond TRACE_SIZE are counted as dropped", 1, dropped);

  printf("\nTest 3: invalid input\n");
  check("getqueue(0)", -1, getqueue(0));
  check("getqueue(-1)", -1, getqueue(-1));
  check("getqueue(100000), no such pid", -1, getqueue(100000));
  check("schedtrace(2)", -1, schedtrace(2));
  check("schedtrace(-1)", -1, schedtrace(-1));
  check("getschedtrace with max = -1", -1, getschedtrace(buf, -1));
  schedtrace(1);
  check("getschedtrace while still recording", -1,
        getschedtrace(buf, TRACE_SIZE));
  pause(1); // makes sure there is at least one event to copy
  schedtrace(0);
  check("getschedtrace into an invalid address", -1,
        getschedtrace((struct schedevent *)0xFFFFFFFF000L, 1));
  check("setboost(-1)", -1, setboost(-1));
  check("setboost(BOOST_MAX + 1)", -1, setboost(BOOST_MAX + 1));

  printf("\nTest 4: priority boost\n");
  check_atleast("boost every 10 ticks: CPU-bound child is boosted", 2,
                count_boosts(10));
  check("boost off: CPU-bound child is never boosted", 0, count_boosts(0));
  check("setboost(BOOST_INTERVAL) restores the default", 0,
        setboost(BOOST_INTERVAL));

  printf("\nqueuetest: %d of %d checks passed\n", total - failures, total);
  exit(failures ? 1 : 0);
}
