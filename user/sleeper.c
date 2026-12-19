// sleeper [rounds]
// Interactive-style workload: a little work, then sleep for a tick,
// repeated. It gives up the CPU before its slice ends, so it should
// stay in the high queue.

#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

#define DEFAULT_ROUNDS 20
#define SPIN_PER_ROUND 10000

int
main(int argc, char *argv[])
{
  int rounds = DEFAULT_ROUNDS;
  volatile uint64 x = 0;

  if (argc > 1) {
    rounds = atoi(argv[1]);
    if (rounds <= 0) {
      fprintf(2, "usage: sleeper [rounds > 0]\n");
      exit(1);
    }
  }

  int pid = getpid();
  int high = 0;
  int t0 = uptime();

  for (int r = 0; r < rounds; r++) {
    for (int i = 0; i < SPIN_PER_ROUND; i++)
      x += i;
    if (getqueue(pid) == QHIGH)
      high++;
    pause(1);
  }

  int t1 = uptime();
  printf("sleeper pid %d: in HIGH for %d of %d rounds, ends in %s, "
         "%d ticks elapsed\n",
         pid, high, rounds, getqueue(pid) == QHIGH ? "HIGH" : "LOW",
         t1 - t0);
  exit(0);
}
