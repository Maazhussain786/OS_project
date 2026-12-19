# CS-333 Semester Project: Module 10, Two-Level Queue Scheduler (xv6-RISC-V)

**Group:** Gp-B12 (CS14B)
**Members:** Muhammad Ramis Khan (504650), Muhammad Bilal Atif (501863), Maaz Hussain (532844)

Base: [mit-pdos/xv6-riscv](https://github.com/mit-pdos/xv6-riscv) at commit
`fa2ddcb7ca87a77af579380a6eafd5aff163b44f`. The original xv6 README is in `README`.

## Build and run

```
make qemu CPUS=1     # use one CPU for scheduling experiments
```

Toolchain used: `riscv64-linux-gnu-gcc`, `qemu-system-riscv64`.

## Scheduler design

| Item | Policy |
|------|--------|
| Queues | `QHIGH` (0) and `QLOW` (1), stored per process in `struct proc.queue` |
| Time slices | `HIGH_SLICE = 2` ticks, `LOW_SLICE = 8` ticks (`kernel/param.h`) |
| Rule 1 | A new process (`allocproc`) always starts in `QHIGH` |
| Rule 2 | A `QHIGH` process that uses its whole slice is moved to `QLOW` |
| Rule 3 | A `QLOW` process stays in `QLOW` |
| Rule 4 | A process that sleeps before its slice ends keeps its queue and gets a fresh slice next time it runs |
| Between queues | Strict priority: `QLOW` runs only when no `QHIGH` process is RUNNABLE |
| Within a queue | Round-robin, using one cursor per queue (`rr_next[]`) |
| Preemption | On a timer tick, `tick_slice()` charges the tick; the process yields only when its slice is used up |

## System calls

| Call | Returns |
|------|---------|
| `getqueue(pid)` | `0` (HIGH) or `1` (LOW); `-1` if `pid <= 0` or no such process |
| `schedtrace(1)` | Clears the trace buffer and starts recording; returns `0` |
| `schedtrace(0)` | Stops recording; returns the number of events dropped |
| `schedtrace(other)` | `-1` |
| `getschedtrace(buf, max)` | Copies up to `max` events into `buf` and returns how many; `-1` if recording is still on, `max < 0`, or the copy fails |

### Scheduling trace

- Bounded buffer of `TRACE_SIZE = 1024` events (`kernel/param.h`). Each event is `{tick, pid, queue, event}` (`kernel/schedtrace.h`).
- Events: `RUN` when the scheduler dispatches a process, `DEMOTE` when a process moves HIGH to LOW, and `SLEEP` when a process blocks.
- Overflow policy: once the buffer is full, new events are **dropped and counted**, not overwritten, so the start of a run is kept.
- The tick is read without `tickslock`, so it can be off by one.

## User programs

| Program | What it does |
|---------|--------------|
| `queue [pid ...]` | Prints the queue of each pid; with no argument, prints its own. Reports missing or invalid pids |
| `cpubound [units]` | CPU-bound spin (default 100 units). Prints its queue at start and end, and the ticks elapsed |
| `sleeper [rounds]` | A little work, then `pause(1)`, repeated (default 20). Reports how many rounds it was in HIGH |
| `mixtest [-a]` | Runs 2 CPU-bound children and 1 sleeper together with tracing on, then prints the trace and a per-process summary. `-a` includes other processes |

Run these with `make qemu CPUS=1`. Loop sizes were picked on our machine, so tick counts will differ on yours.

### Sample run (`CPUS=1`, sleeper lines left out of the trace)

```
$ cpubound
cpubound pid 3: queue HIGH -> LOW, 67 ticks elapsed
$ mixtest
t=0 pid=5 cpu HIGH RUN
t=2 pid=5 cpu LOW  DEMOTE
t=2 pid=6 cpu HIGH RUN
t=4 pid=6 cpu LOW  DEMOTE
t=4 pid=5 cpu LOW  RUN
t=12 pid=6 cpu LOW  RUN
t=20 pid=5 cpu LOW  RUN
...
pid 5 (cpu): runs HIGH=1 LOW=7, sleeps=0, demoted at t=2, active t=0..100, longest wait between runs=16 ticks
pid 6 (cpu): runs HIGH=1 LOW=7, sleeps=0, demoted at t=4, active t=2..107, longest wait between runs=16 ticks
pid 7 (sleep): runs HIGH=31 LOW=0, sleeps=30, never demoted, active t=4..129, longest wait between runs=8 ticks
```

Observation: the sleeper stays in HIGH, but it can wait up to 8 ticks (one full LOW slice) after it wakes up, because a running LOW process is not preempted when a HIGH process becomes RUNNABLE.

### Changed files

- `kernel/param.h`: queue IDs and time-slice constants
- `kernel/proc.h`: `queue` and `ticks_used` fields in `struct proc`
- `kernel/proc.c`: queue setup in `allocproc()`, `pick_from_queue()`, new `scheduler()`, `tick_slice()`, slice reset in `sleep()`, `kgetqueue()`, trace hooks
- `kernel/trap.c`: timer interrupts call `tick_slice()` before `yield()`
- `kernel/schedtrace.c`, `kernel/schedtrace.h` (new): trace buffer
- `kernel/syscall.h`, `kernel/syscall.c`, `kernel/sysproc.c`: `getqueue`, `schedtrace`, `getschedtrace`
- `kernel/defs.h`, `kernel/main.c`: prototypes and trace initialisation
- `user/usys.pl`, `user/user.h`: user-space stubs
- `user/queue.c`, `user/cpubound.c`, `user/sleeper.c`, `user/mixtest.c` (new); `Makefile`: build them

## Progress

Done:
- [x] Per-process queue level and slice accounting
- [x] Two-level selection (strict priority between queues, round-robin within a queue)
- [x] Per-queue time slices and demotion rule
- [x] Kernel builds and boots; stock `usertests -q` passes
- [x] `getqueue` syscall and `queue` command
- [x] Scheduling trace (`schedtrace`, `getschedtrace`)
- [x] Test programs: `cpubound`, `sleeper`, `mixtest`

To do:
- [ ] Test cases: normal, boundary, invalid input (expected vs actual)
- [ ] Decide on starvation handling (e.g. periodic boost of `QLOW` to `QHIGH`) and measure starvation risk
- [ ] Decide whether a waking `QHIGH` process should preempt a running `QLOW` process right away
- [ ] Report: analysis, limitations, contribution table, AI-use declaration
