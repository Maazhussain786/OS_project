// starve [window_ticks] [runs]
// Starvation experiment for the two-level queue scheduler (Module 10).
//
// A "victim" is a CPU-bound process that ends up in the LOW queue. It
// counts how many units of work it finishes in a fixed time window.
// Three setups are compared:
//   alone   : the victim runs on its own (the most it can get)
//   no boost: three "churners" keep the HIGH queue busy, boost is off
//   boost   : same churners, priority boost every BOOST_EVERY ticks
//
// A churner forks short-lived children again and again. A child exits
// before its slice ends, so it is never demoted: there is always a
// fresh HIGH process ready, and a LOW process only runs when the HIGH
// queue is empty.
//
// Run with one CPU:  make qemu CPUS=1

#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

#define NCHURN      3
#define VICTIM_SPIN 1000000 // one unit of victim work
#define CHILD_SPIN  3000000 // far less than one slice
#define BOOST_EVERY 10
#define DEFAULT_WINDOW 50
#define DEFAULT_RUNS   3

static void
victim(int deadline)
{
  volatile uint64 x = 0;
  int units = 0;

  while (uptime() < deadline) {
    for (int i = 0; i < VICTIM_SPIN; i++)
      x += i;
    units++;
  }
  exit(units);
}

static void
churner(int deadline)
{
  volatile uint64 x = 0;

  while (uptime() < deadline) {
    int pid = fork();
    if (pid < 0)
      break;
    if (pid == 0) {
      for (int i = 0; i < CHILD_SPIN; i++)
        x += i;
      exit(0);
    }
    wait(0);
  }
  exit(0);
}

// One run. Returns the units of work the victim finished.
static int
experiment(int window, int nchurn, int boost)
{
  int deadline = uptime() + window;
  int vpid, units = -1;

  setboost(boost);
  vpid = fork();
  if (vpid < 0) {
    printf("starve: fork failed\n");
    exit(1);
  }
  if (vpid == 0)
    victim(deadline);

  for (int i = 0; i < nchurn; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("starve: fork failed\n");
      exit(1);
    }
    if (pid == 0)
      churner(deadline);
  }

  for (int i = 0; i < nchurn + 1; i++) {
    int status = -1;
    int pid = wait(&status);
    if (pid == vpid)
      units = status;
  }
  setboost(BOOST_INTERVAL);
  return units;
}

int
main(int argc, char *argv[])
{
  int window = DEFAULT_WINDOW;
  int runs = DEFAULT_RUNS;
  int alone[16], nob[16], withb[16];
  int sa = 0, sn = 0, sb = 0;

  if (argc > 1)
    window = atoi(argv[1]);
  if (argc > 2)
    runs = atoi(argv[2]);
  if (window <= 0 || runs <= 0 || runs > 16) {
    fprintf(2, "usage: starve [window_ticks > 0] [runs 1..16]\n");
    exit(1);
  }

  printf("starve: %d-tick window, %d runs, %d churners, boost every %d ticks\n",
         window, runs, NCHURN, BOOST_EVERY);
  for (int r = 0; r < runs; r++) {
    alone[r] = experiment(window, 0, 0);
    nob[r] = experiment(window, NCHURN, 0);
    withb[r] = experiment(window, NCHURN, BOOST_EVERY);
    printf("run %d: victim units  alone=%d  no boost=%d  boost=%d\n", r + 1,
           alone[r], nob[r], withb[r]);
    sa += alone[r];
    sn += nob[r];
    sb += withb[r];
  }

  printf("average units  alone=%d  no boost=%d  boost=%d\n", sa / runs,
         sn / runs, sb / runs);
  if (sa > 0)
    printf("share of the victim's alone-speed  no boost=%d%%  boost=%d%%\n",
           sn * 100 / sa, sb * 100 / sa);
  exit(0);
}
