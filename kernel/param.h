#define NPROC       64                // maximum number of processes
#define NCPU        8                 // maximum number of CPUs
#define NOFILE      16                // open files per process
#define NFILE       100               // open files per system
#define NINODE      50                // maximum number of active i-nodes
#define NDEV        10                // maximum major device number
#define ROOTDEV     1                 // device number of file system root disk
#define MAXARG      32                // max exec arguments
#define MAXOPBLOCKS 10                // max # of blocks any FS op writes
#define LOGBLOCKS   (MAXOPBLOCKS * 3) // max data blocks in on-disk log
#define NBUF        (MAXOPBLOCKS * 3) // size of disk block cache
#define FSSIZE      2000              // size of file system in blocks
#define MAXPATH     128               // maximum file path name
#define USERSTACK   1                 // user stack pages

// Two-level queue scheduler (Module 10)
#define QHIGH      0    // high-priority queue (new processes start here)
#define QLOW       1    // low-priority queue
#define HIGH_SLICE 2    // time slice (timer ticks) for the high queue
#define LOW_SLICE  8    // time slice (timer ticks) for the low queue
#define TRACE_SIZE 1024 // max events kept in the scheduling trace
#define BOOST_INTERVAL 50  // default ticks between priority boosts (0 = off)
#define BOOST_MAX      1000 // largest value setboost() accepts
