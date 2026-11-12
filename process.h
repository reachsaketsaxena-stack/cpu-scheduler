// process.h - the Process record shared by every scheduling algorithm.
#ifndef PROCESS_H
#define PROCESS_H

struct Process {
    int id;          // user-visible process id (P<id>)
    int arrival;     // arrival time
    int burst;       // total CPU time needed
    int priority;    // smaller number = higher priority
    int remaining;   // CPU time still needed (used by Round Robin)
    int completion;  // time at which the process finishes
    int waiting;     // waiting = turnaround - burst
    int turnaround;  // turnaround = completion - arrival
};

#endif
