// queue [pid ...]
// Show which scheduler queue each process is in.
// With no arguments, shows the queue of the queue command itself.

#include "kernel/types.h"
#include "kernel/param.h"
#include "user/user.h"

// Parse an optionally negative decimal number. Returns 0 if s is not
// a number, so that "abc" is reported as invalid instead of as pid 0.
static int
parsenum(const char *s, int *out)
{
  int neg = 0, n = 0;

  if (*s == '-') {
    neg = 1;
    s++;
  }
  if (*s == 0)
    return 0;
  for (; *s; s++) {
    if (*s < '0' || *s > '9')
      return 0;
    n = n * 10 + (*s - '0');
  }
  *out = neg ? -n : n;
  return 1;
}

static void
show(int pid)
{
  int q = getqueue(pid);

  if (q == QHIGH)
    printf("pid %d: HIGH\n", pid);
  else if (q == QLOW)
    printf("pid %d: LOW\n", pid);
  else
    printf("pid %d: no such process\n", pid);
}

int
main(int argc, char *argv[])
{
  int pid, status = 0;

  if (argc < 2) {
    show(getpid());
    exit(0);
  }

  for (int i = 1; i < argc; i++) {
    if (!parsenum(argv[i], &pid)) {
      fprintf(2, "queue: invalid pid '%s'\n", argv[i]);
      status = 1;
      continue;
    }
    if (getqueue(pid) < 0)
      status = 1;
    show(pid);
  }
  exit(status);
}
