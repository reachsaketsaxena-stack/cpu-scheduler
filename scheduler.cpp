#include "scheduler.h"
#include "fifo_queue.h"
#include "circular_queue.h"
#include "min_heap.h"

ScheduleResult::ScheduleResult()
    : name(""), procs(nullptr), n(0), segs(nullptr), nseg(0), segCap(0),
      avgWaiting(0.0), avgTurnaround(0.0) {}

ScheduleResult::~ScheduleResult() {
    delete[] procs;
    delete[] segs;
}

// ---------------------------------------------------------------- helpers

// Give `out` a fresh copy of the input and an empty segment list.
// A run has at most (total burst) CPU slices plus (n) idle gaps.
static void initResult(ScheduleResult& out, const char* name,
                       const Process* src, int n) {
    delete[] out.procs;
    delete[] out.segs;
    out.name = name;
    out.n = n;
    out.procs = new Process[n];
    long total = 0;
    for (int i = 0; i < n; ++i) {
        out.procs[i] = src[i];
        out.procs[i].remaining = src[i].burst;
        out.procs[i].completion = 0;
        out.procs[i].waiting = 0;
        out.procs[i].turnaround = 0;
        total += src[i].burst;
    }
    out.segCap = (int)total + n + 1;
    out.segs = new Segment[out.segCap];
    out.nseg = 0;
    out.avgWaiting = out.avgTurnaround = 0.0;
}

// Append a Gantt segment; extend the previous one if the same pid continues.
static void addSegment(ScheduleResult& out, int pid, int start, int end) {
    if (end <= start) return;
    if (out.nseg > 0 && out.segs[out.nseg - 1].pid == pid &&
        out.segs[out.nseg - 1].end == start) {
        out.segs[out.nseg - 1].end = end;
        return;
    }
    out.segs[out.nseg].pid = pid;
    out.segs[out.nseg].start = start;
    out.segs[out.nseg].end = end;
    ++out.nseg;
}

// Return process indices sorted by arrival time. Stable insertion sort, so
// equal arrivals keep their input order. Caller frees with delete[].
static int* orderByArrival(const Process* p, int n) {
    int* ord = new int[n];
    for (int i = 0; i < n; ++i) {
        int j = i;
        while (j > 0 && p[ord[j - 1]].arrival > p[i].arrival) {
            ord[j] = ord[j - 1];
            --j;
        }
        ord[j] = i;
    }
    return ord;
}

// turnaround = completion - arrival; waiting = turnaround - burst; then averages.
static void computeMetrics(ScheduleResult& out) {
    double sumW = 0, sumT = 0;
    for (int i = 0; i < out.n; ++i) {
        Process& p = out.procs[i];
        p.turnaround = p.completion - p.arrival;
        p.waiting = p.turnaround - p.burst;
        sumW += p.waiting;
        sumT += p.turnaround;
    }
    out.avgWaiting = sumW / out.n;
    out.avgTurnaround = sumT / out.n;
}

// ------------------------------------------------------------------- FCFS

// FCFS: sort by arrival, push into a FIFO queue, then serve in queue order.
// If the CPU is free before the next arrival, it sits idle until then.
void runFCFS(const Process* src, int n, ScheduleResult& out) {
    initResult(out, "FCFS", src, n);
    int* ord = orderByArrival(out.procs, n);
    FifoQueue q(n);
    for (int i = 0; i < n; ++i) q.enqueue(ord[i]);

    int time = 0, idx;
    while (q.dequeue(idx)) {
        Process& p = out.procs[idx];
        if (time < p.arrival) {                 // idle gap
            addSegment(out, -1, time, p.arrival);
            time = p.arrival;
        }
        addSegment(out, p.id, time, time + p.burst);
        time += p.burst;
        p.remaining = 0;
        p.completion = time;
    }
    delete[] ord;
    computeMetrics(out);
}

// ------------------------------------------- non-preemptive heap scheduling

// Shared engine for SJF and Priority. At every decision point: move all
// processes that have arrived into the min-heap, pop the best one, run it to
// completion. If the heap is empty, jump the clock to the next arrival (idle).
// `byBurst` picks the heap key: burst time (SJF) or priority value (Priority).
// Ties on the key fall back to arrival time, then input order.
static void runHeapScheduler(const Process* src, int n, bool byBurst,
                             const char* name, ScheduleResult& out) {
    initResult(out, name, src, n);
    int* ord = orderByArrival(out.procs, n);
    MinHeap heap(n);

    int time = 0, next = 0, done = 0;
    while (done < n) {
        // admit everything that has arrived by `time`
        while (next < n && out.procs[ord[next]].arrival <= time) {
            const Process& p = out.procs[ord[next]];
            HeapNode node = { byBurst ? p.burst : p.priority, p.arrival,
                              ord[next], ord[next] };
            heap.push(node);
            ++next;
        }
        if (heap.isEmpty()) {                   // idle until the next arrival
            int t = out.procs[ord[next]].arrival;
            addSegment(out, -1, time, t);
            time = t;
            continue;
        }
        HeapNode best;
        heap.pop(best);
        Process& p = out.procs[best.index];
        addSegment(out, p.id, time, time + p.burst);
        time += p.burst;
        p.remaining = 0;
        p.completion = time;
        ++done;
    }
    delete[] ord;
    computeMetrics(out);
}

// SJF (non-preemptive): heap keyed on burst time among arrived processes.
void runSJF(const Process* src, int n, ScheduleResult& out) {
    runHeapScheduler(src, n, true, "SJF", out);
}

// Priority (non-preemptive): heap keyed on priority value (lower = sooner),
// tie broken by arrival time.
void runPriority(const Process* src, int n, ScheduleResult& out) {
    runHeapScheduler(src, n, false, "Priority", out);
}

// ------------------------------------------------------------ Round Robin

// Round Robin: ready processes wait in a circular queue. Take the front one,
// run it for min(quantum, remaining), admit anything that arrived meanwhile,
// and only then put the unfinished process at the back (so new arrivals go
// ahead of the process that was just preempted). Idle if the queue is empty.
void runRoundRobin(const Process* src, int n, int quantum, ScheduleResult& out) {
    initResult(out, "Round Robin", src, n);
    int* ord = orderByArrival(out.procs, n);
    CircularQueue q(n);   // a process is in the queue at most once

    int time = 0, next = 0, done = 0, idx;
    while (done < n) {
        while (next < n && out.procs[ord[next]].arrival <= time)
            q.enqueue(ord[next++]);
        if (!q.dequeue(idx)) {                  // nobody ready: idle gap
            int t = out.procs[ord[next]].arrival;
            addSegment(out, -1, time, t);
            time = t;
            continue;
        }
        Process& p = out.procs[idx];
        int slice = p.remaining < quantum ? p.remaining : quantum;
        addSegment(out, p.id, time, time + slice);
        time += slice;
        p.remaining -= slice;
        while (next < n && out.procs[ord[next]].arrival <= time)
            q.enqueue(ord[next++]);
        if (p.remaining > 0) {
            q.enqueue(idx);                     // back of the line
        } else {
            p.completion = time;
            ++done;
        }
    }
    delete[] ord;
    computeMetrics(out);
}
