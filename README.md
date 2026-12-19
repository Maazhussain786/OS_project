# CS-333 Semester Project: Module 10, Two-Level Queue Scheduler (xv6-RISC-V)

**Group:** Gp-B12 (CS14B)
**Members:** Muhammad Ramis Khan (504650), Muhammad Bilal Atif (501863), Maaz Hussain (532844)

Base: [mit-pdos/xv6-riscv](https://github.com/mit-pdos/xv6-riscv) at commit
`fa2ddcb7ca87a77af579380a6eafd5aff163b44f`. The original xv6 README is in `README.xv6`.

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
| Between queues | Strict priority: `QLOW` runs only when no `QHIGH` process is RUNNABLE |
| Within a queue | Round-robin, using one cursor per queue (`rr_next[]`) |
| Preemption | On a timer tick, `tick_slice()` charges the tick; the process yields only when its slice is used up |

### Changed files

- `kernel/param.h`: queue IDs and time-slice constants
- `kernel/proc.h`: `queue` and `ticks_used` fields in `struct proc`
- `kernel/proc.c`: queue setup in `allocproc()`, `pick_from_queue()`, new `scheduler()`, `tick_slice()`
- `kernel/trap.c`: timer interrupts call `tick_slice()` before `yield()`
- `kernel/defs.h`: prototype for `tick_slice()`

## Progress

Done:
- [x] Per-process queue level and slice accounting
- [x] Two-level selection (strict priority between queues, round-robin within a queue)
- [x] Per-queue time slices and demotion rule
- [x] Kernel builds and boots; stock `usertests -q` passes

To do:
- [ ] Syscall to read a process's queue (`getqueue`) and a user command to show it
- [ ] Scheduling trace (log of pid, queue, tick) for the analysis
- [ ] Test programs: CPU-bound, sleeping/interactive, mixed workload
- [ ] Test cases: normal, boundary, invalid input (expected vs actual)
- [ ] Decide on starvation handling (e.g. periodic boost of `QLOW` to `QHIGH`) and measure starvation risk
- [ ] Decide whether a waking `QHIGH` process should preempt a running `QLOW` process right away
- [ ] Report: analysis, limitations, contribution table, AI-use declaration
