// Bounded in-kernel scheduling trace (Module 10).
//
// Recording is off until a program calls schedtrace(1), which clears
// the buffer and starts recording. schedtrace(0) stops recording and
// returns how many events were dropped. getschedtrace() copies the
// recorded events out; it is only allowed while recording is stopped.
//
// Overflow policy: when the buffer is full, new events are dropped
// (not overwritten) and counted, so the start of a run is kept.

#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "riscv.h"
#include "proc.h"
#include "defs.h"
#include "schedtrace.h"

static struct spinlock tracelock;
static struct schedevent tracebuf[TRACE_SIZE];
static int tracecount;    // events stored in tracebuf
static int tracedropped;  // events lost because tracebuf was full
static int tracing;       // 1 while recording

void
schedtrace_init(void)
{
  initlock(&tracelock, "schedtrace");
}

// Record one event. Called from the scheduler with p->lock held,
// so tracelock is always taken after p->lock, never before.
void
schedtrace_record(int pid, int queue, int event)
{
  if (!tracing)  // cheap unlocked check; rechecked under the lock
    return;

  acquire(&tracelock);
  if (tracing) {
    if (tracecount < TRACE_SIZE) {
      struct schedevent *e = &tracebuf[tracecount++];
      e->tick = ticks;  // read without tickslock: at worst off by one
      e->pid = pid;
      e->queue = queue;
      e->event = event;
    } else {
      tracedropped++;
    }
  }
  release(&tracelock);
}

// on == 1: clear the buffer and start recording; returns 0.
// on == 0: stop recording; returns the number of dropped events.
// Anything else: -1.
int
schedtrace_control(int on)
{
  int ret;

  if (on != 0 && on != 1)
    return -1;

  acquire(&tracelock);
  if (on) {
    tracecount = 0;
    tracedropped = 0;
    tracing = 1;
    ret = 0;
  } else {
    tracing = 0;
    ret = tracedropped;
  }
  release(&tracelock);
  return ret;
}

// Copy up to max events to user address dst.
// Returns the number copied, or -1 if recording is still on,
// max is negative, or the copy fails.
int
schedtrace_read(uint64 dst, int max)
{
  int n;

  if (max < 0)
    return -1;

  acquire(&tracelock);
  if (tracing) {
    release(&tracelock);
    return -1;
  }
  n = tracecount < max ? tracecount : max;
  release(&tracelock);

  // Recording is off, so tracebuf is not changing; copy without the
  // lock because copyout may need to allocate a page.
  if (n > 0 &&
      copyout(myproc()->pagetable, myproc()->sz, dst, (char *)tracebuf,
              n * sizeof(struct schedevent)) < 0)
    return -1;
  return n;
}
