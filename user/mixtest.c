// mixtest [-a]
// Mixed workload with a scheduling trace: two CPU-bound children and
// one sleeping child run together. The trace of their scheduling
// events is printed, then a per-process summary.
// -a also prints events of other processes (init, sh, mixtest).
// Run with CPUS=1 for a clear trace.

#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/schedtrace.h"
#include "user/user.h"

#define NCPU_CHILD    2
#define NCHILD        (NCPU_CHILD + 1)
#define CPU_UNITS     100
#define SPIN_PER_UNIT 10000000
#define SLEEP_ROUNDS  30

static struct schedevent buf[TRACE_SIZE];

static void
cpu_child(void)
{
  volatile uint64 x = 0;
  for (int u = 0; u < CPU_UNITS; u++)
    for (int i = 0; i < SPIN_PER_UNIT; i++)
      x += i;
  exit(0);
}

static void
sleep_child(void)
{
  volatile uint64 x = 0;
  for (int r = 0; r < SLEEP_ROUNDS; r++) {
    for (int i = 0; i < 10000; i++)
      x += i;
    pause(1);
  }
  exit(0);
}

static char *
qname(int q)
{
  return q == QHIGH ? "HIGH" : q == QLOW ? "LOW " : "?   ";
}

static char *
evname(int e)
{
  return e == EV_RUN      ? "RUN"
         : e == EV_DEMOTE ? "DEMOTE"
         : e == EV_SLEEP  ? "SLEEP"
         : e == EV_BOOST  ? "BOOST"
                          : "?";
}

int
main(int argc, char *argv[])
{
  int all = argc > 1 && strcmp(argv[1], "-a") == 0;
  int pids[NCHILD];
  char *kind[NCHILD];

  if (schedtrace(1) < 0) {
    fprintf(2, "mixtest: schedtrace failed\n");
    exit(1);
  }

  for (int i = 0; i < NCHILD; i++) {
    int pid = fork();
    if (pid < 0) {
      fprintf(2, "mixtest: fork failed\n");
      exit(1);
    }
    if (pid == 0) {
      if (i < NCPU_CHILD)
        cpu_child();
      else
        sleep_child();
    }
    pids[i] = pid;
    kind[i] = i < NCPU_CHILD ? "cpu" : "sleep";
  }

  for (int i = 0; i < NCHILD; i++)
    wait(0);

  int dropped = schedtrace(0);
  int n = getschedtrace(buf, TRACE_SIZE);
  if (n < 0) {
    fprintf(2, "mixtest: getschedtrace failed\n");
    exit(1);
  }

  uint t0 = n > 0 ? buf[0].tick : 0;

  printf("--- scheduling trace (tick relative to start) ---\n");
  for (int e = 0; e < n; e++) {
    int mine = -1;
    for (int i = 0; i < NCHILD; i++)
      if (buf[e].pid == pids[i])
        mine = i;
    if (mine < 0 && !all)
      continue;
    printf("t=%d pid=%d %s %s %s\n", buf[e].tick - t0, buf[e].pid,
           mine >= 0 ? kind[mine] : "other", qname(buf[e].queue),
           evname(buf[e].event));
  }

  printf("--- summary: %d events, %d dropped ---\n", n, dropped);
  for (int i = 0; i < NCHILD; i++) {
    int run_high = 0, run_low = 0, sleeps = 0, demote_at = -1;
    int first = -1, last = -1, prev_run = -1, max_gap = 0;

    for (int e = 0; e < n; e++) {
      if (buf[e].pid != pids[i])
        continue;
      int t = buf[e].tick - t0;
      if (first < 0)
        first = t;
      last = t;
      if (buf[e].event == EV_RUN) {
        if (buf[e].queue == QHIGH)
          run_high++;
        else
          run_low++;
        if (prev_run >= 0 && t - prev_run > max_gap)
          max_gap = t - prev_run;
        prev_run = t;
      } else if (buf[e].event == EV_DEMOTE) {
        demote_at = t;
      } else if (buf[e].event == EV_SLEEP) {
        sleeps++;
      }
    }

    printf("pid %d (%s): runs HIGH=%d LOW=%d, sleeps=%d, ", pids[i], kind[i],
           run_high, run_low, sleeps);
    if (demote_at >= 0)
      printf("demoted at t=%d, ", demote_at);
    else
      printf("never demoted, ");
    printf("active t=%d..%d, longest wait between runs=%d ticks\n", first, last,
           max_gap);
  }
  exit(0);
}
