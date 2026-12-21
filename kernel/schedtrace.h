// Scheduling trace shared by the kernel and user programs (Module 10).
// Only plain ints so user programs can include it directly.

#define EV_RUN    0 // process was dispatched (picked by scheduler)
#define EV_DEMOTE 1 // process used its whole high slice, moved to low
#define EV_SLEEP  2 // process blocked (went to sleep)
#define EV_BOOST  3 // periodic boost moved a low-queue process to high

struct schedevent {
  uint tick; // value of the global ticks counter
  int pid;   // process the event is about
  int queue; // queue of the process at that moment (QHIGH/QLOW)
  int event; // EV_RUN, EV_DEMOTE or EV_SLEEP
};
