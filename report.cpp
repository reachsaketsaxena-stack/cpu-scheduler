#include "report.h"

#include <cstdio>
#include <string>

// Per-process metrics in input order, followed by the two averages.
void printMetrics(const ScheduleResult& r) {
    std::printf("\n=== %s ===\n", r.name);
    std::printf("%-5s %8s %6s %5s %11s %11s %8s\n", "PID", "Arrival", "Burst",
                "Prio", "Completion", "Turnaround", "Waiting");
    for (int i = 0; i < r.n; ++i) {
        const Process& p = r.procs[i];
        char label[24];
        std::snprintf(label, sizeof label, "P%d", p.id);
        std::printf("%-5s %8d %6d %5d %11d %11d %8d\n", label, p.arrival,
                    p.burst, p.priority, p.completion, p.turnaround, p.waiting);
    }
    std::printf("Average waiting time    : %.2f\n", r.avgWaiting);
    std::printf("Average turnaround time : %.2f\n", r.avgTurnaround);
}

// Write `num` into line `s` starting at column `pos` (pads with spaces; if the
// line is already past `pos`, adds one separating space and appends).
static void placeNumber(std::string& s, size_t pos, int num) {
    if (s.size() < pos) s.append(pos - s.size(), ' ');
    else if (!s.empty()) s += ' ';   // no room: keep numbers from running together
    s += std::to_string(num);
}

// Gantt chart: each segment is a cell "|  P1  |"; width grows with duration
// (2 chars per time unit, between the label width and 10). Times are printed
// under each cell border. Rows wrap before exceeding the terminal width.
void printGantt(const ScheduleResult& r) {
    const size_t kMaxWidth = 78;
    std::printf("\nGantt chart (%s):\n", r.name);

    int i = 0;
    while (i < r.nseg) {
        std::string bar, top, times;
        top = "+";
        bar = "|";
        int first = i;
        for (; i < r.nseg; ++i) {
            const Segment& s = r.segs[i];
            std::string label = s.pid < 0 ? "IDLE" : "P" + std::to_string(s.pid);
            int dur = s.end - s.start;
            size_t w = label.size() + 2;
            size_t want = dur * 2 > 10 ? 10 : (size_t)dur * 2;
            if (want > w) w = want;
            if (i > first && top.size() + w + 1 > kMaxWidth) break;  // wrap

            size_t left = (w - label.size()) / 2;
            placeNumber(times, top.size() - 1, s.start);  // under the left border
            top += std::string(w, '-') + "+";
            bar += std::string(left, ' ') + label +
                   std::string(w - left - label.size(), ' ') + "|";
        }
        placeNumber(times, top.size() - 1, r.segs[i - 1].end);  // row's final time
        std::printf("%s\n%s\n%s\n%s\n", top.c_str(), bar.c_str(), top.c_str(),
                    times.c_str());
    }
}

// Comparison of every algorithm run on the same workload; lowest is best.
void printComparison(const ScheduleResult* results, int count) {
    int bestW = 0, bestT = 0;
    for (int i = 1; i < count; ++i) {
        if (results[i].avgWaiting < results[bestW].avgWaiting) bestW = i;
        if (results[i].avgTurnaround < results[bestT].avgTurnaround) bestT = i;
    }
    std::printf("\n=== Comparison ===\n");
    std::printf("%-14s %18s %20s\n", "Algorithm", "Avg Waiting Time",
                "Avg Turnaround Time");
    for (int i = 0; i < count; ++i) {
        std::printf("%-14s %14.2f %s %16.2f %s\n", results[i].name,
                    results[i].avgWaiting, i == bestW ? "*" : " ",
                    results[i].avgTurnaround, i == bestT ? "*" : " ");
    }
    std::printf("(* = lowest; the first algorithm wins a tie)\n");
}
