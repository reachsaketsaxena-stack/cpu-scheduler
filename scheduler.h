// scheduler.h - the four scheduling algorithms and their result record.
#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"

// One block of the Gantt chart: process `pid` ran from `start` to `end`.
// pid == -1 means the CPU was idle.
struct Segment {
    int pid;
    int start;
    int end;
};

// Everything one algorithm run produces. Owns its arrays (freed in destructor).
struct ScheduleResult {
    const char* name;     // e.g. "FCFS"
    Process* procs;       // the algorithm's private copy, with metrics filled in
    int n;
    Segment* segs;        // Gantt segments in time order
    int nseg;
    int segCap;
    double avgWaiting;
    double avgTurnaround;

    ScheduleResult();
    ~ScheduleResult();
    ScheduleResult(const ScheduleResult&) = delete;
    ScheduleResult& operator=(const ScheduleResult&) = delete;
};

// Each function copies `src` (n processes, n >= 1), simulates, and fills `out`.
void runFCFS(const Process* src, int n, ScheduleResult& out);
void runSJF(const Process* src, int n, ScheduleResult& out);
void runPriority(const Process* src, int n, ScheduleResult& out);
void runRoundRobin(const Process* src, int n, int quantum, ScheduleResult& out);

#endif
