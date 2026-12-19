// cpubound [units]
// CPU-bound workload: spins without blocking, so it should use up its
// high-queue slice and be demoted to the low queue.

#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

#define DEFAULT_UNITS 100
#define SPIN_PER_UNIT 10000000

static char *
qname(int q)
{
  return q == QHIGH ? "HIGH" : q == QLOW ? "LOW" : "?";
}

int
main(int argc, char *argv[])
{
  int units = DEFAULT_UNITS;
  volatile uint64 x = 0;

  if (argc > 1) {
    units = atoi(argv[1]);
    if (units <= 0) {
      fprintf(2, "usage: cpubound [units > 0]\n");
      exit(1);
    }
  }

  int pid = getpid();
  int qstart = getqueue(pid);
  int t0 = uptime();

  for (int u = 0; u < units; u++)
    for (int i = 0; i < SPIN_PER_UNIT; i++)
      x += i;

  int t1 = uptime();
  printf("cpubound pid %d: queue %s -> %s, %d ticks elapsed\n", pid,
         qname(qstart), qname(getqueue(pid)), t1 - t0);
  exit(0);
}
