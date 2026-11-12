// main.cpp - menu-driven front end for the CPU Task Scheduler Simulator.
//
// Interactive:   ./scheduler
// Non-interactive (handy for testing):
//                ./scheduler <file> <fcfs|sjf|priority|rr|all> [quantum]

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "process.h"
#include "report.h"
#include "scheduler.h"

// ------------------------------------------------------- process storage

// Dynamically allocated array of processes that doubles when full.
struct ProcessList {
    Process* data = nullptr;
    int n = 0;
    int cap = 0;

    ProcessList() {}
    ProcessList(const ProcessList&) = delete;
    ProcessList& operator=(const ProcessList&) = delete;
    ~ProcessList() { delete[] data; }

    void clear() { n = 0; }

    bool hasId(int id) const {
        for (int i = 0; i < n; ++i) if (data[i].id == id) return true;
        return false;
    }

    void add(int id, int arrival, int burst, int priority) {
        if (n == cap) {                          // grow: allocate 2x, copy, free old
            int newCap = cap ? cap * 2 : 8;
            Process* bigger = new Process[newCap];
            for (int i = 0; i < n; ++i) bigger[i] = data[i];
            delete[] data;
            data = bigger;
            cap = newCap;
        }
        Process& p = data[n++];
        p.id = id; p.arrival = arrival; p.burst = burst; p.priority = priority;
        p.remaining = burst; p.completion = 0; p.waiting = 0; p.turnaround = 0;
    }
};

// ----------------------------------------------------------- input helpers

// Read a line from stdin and parse an int in [lo, hi]; re-prompt until valid.
// Returns false if input ends (EOF).
static bool readInt(const char* prompt, int lo, int hi, int& out) {
    std::string line;
    for (;;) {
        std::cout << prompt << std::flush;
        if (!std::getline(std::cin, line)) return false;
        std::istringstream ss(line);
        long v; char extra;
        if ((ss >> v) && !(ss >> extra) && v >= lo && v <= hi) {
            out = (int)v;
            return true;
        }
        std::cout << "  Please enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

static const int kMaxValue = 1000000;  // keeps all time arithmetic far from int overflow

// Enter processes by hand. IDs are assigned 1..n automatically.
static void enterManually(ProcessList& list) {
    int n;
    if (!readInt("Number of processes (1-100): ", 1, 100, n)) return;
    ProcessList tmp;
    for (int i = 1; i <= n; ++i) {
        int a, b, p;
        std::printf("-- Process P%d --\n", i);
        if (!readInt("  Arrival time (>= 0): ", 0, kMaxValue, a)) return;
        if (!readInt("  Burst time   (>= 1): ", 1, kMaxValue, b)) return;
        if (!readInt("  Priority (lower number = higher priority): ", -kMaxValue, kMaxValue, p)) return;
        tmp.add(i, a, b, p);
    }
    list.clear();
    for (int i = 0; i < tmp.n; ++i)
        list.add(tmp.data[i].id, tmp.data[i].arrival, tmp.data[i].burst, tmp.data[i].priority);
    std::printf("Loaded %d processes.\n", list.n);
}

// Load "id arrival burst priority" lines from a file. Blank lines and lines
// starting with '#' are ignored. On any error nothing is loaded.
static bool loadFromFile(const std::string& path, ProcessList& list) {
    std::ifstream in(path.c_str());
    if (!in) {
        std::printf("Cannot open file '%s'.\n", path.c_str());
        return false;
    }
    ProcessList tmp;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        size_t s = line.find_first_not_of(" \t\r\n");
        if (s == std::string::npos || line[s] == '#') continue;
        std::istringstream ss(line);
        long id, a, b, p; char extra;
        if (!(ss >> id >> a >> b >> p) || (ss >> extra)) {
            std::printf("Line %d: expected 4 integers: id arrival burst priority.\n", lineNo);
            return false;
        }
        if (a < 0 || b < 1 || a > kMaxValue || b > kMaxValue || p < -kMaxValue ||
            p > kMaxValue || id < 0 || id > kMaxValue) {
            std::printf("Line %d: need arrival >= 0, burst >= 1 and values <= %d.\n",
                        lineNo, kMaxValue);
            return false;
        }
        if (tmp.hasId((int)id)) {
            std::printf("Line %d: duplicate process id %ld.\n", lineNo, id);
            return false;
        }
        tmp.add((int)id, (int)a, (int)b, (int)p);
    }
    if (tmp.n == 0) {
        std::printf("File '%s' contains no processes.\n", path.c_str());
        return false;
    }
    list.clear();
    for (int i = 0; i < tmp.n; ++i)
        list.add(tmp.data[i].id, tmp.data[i].arrival, tmp.data[i].burst, tmp.data[i].priority);
    std::printf("Loaded %d processes from '%s'.\n", list.n, path.c_str());
    return true;
}

static void showProcesses(const ProcessList& list) {
    std::printf("\n%-5s %8s %6s %5s\n", "PID", "Arrival", "Burst", "Prio");
    for (int i = 0; i < list.n; ++i)
        std::printf("P%-4d %8d %6d %5d\n", list.data[i].id, list.data[i].arrival,
                    list.data[i].burst, list.data[i].priority);
}

// ------------------------------------------------------------ running

static void showResult(const ScheduleResult& r) {
    printMetrics(r);
    printGantt(r);
}

// Run one algorithm (1=FCFS 2=SJF 3=Priority 4=RR) on a fresh copy of the list.
static void runOne(const ProcessList& list, int which, int quantum) {
    ScheduleResult r;
    switch (which) {
        case 1: runFCFS(list.data, list.n, r); break;
        case 2: runSJF(list.data, list.n, r); break;
        case 3: runPriority(list.data, list.n, r); break;
        default: runRoundRobin(list.data, list.n, quantum, r); break;
    }
    showResult(r);
}

// Run all four, show each, then the comparison table.
static void runAll(const ProcessList& list, int quantum) {
    ScheduleResult results[4];
    runFCFS(list.data, list.n, results[0]);
    runSJF(list.data, list.n, results[1]);
    runPriority(list.data, list.n, results[2]);
    runRoundRobin(list.data, list.n, quantum, results[3]);
    for (int i = 0; i < 4; ++i) showResult(results[i]);
    std::printf("\nRound Robin time quantum = %d\n", quantum);
    printComparison(results, 4);
}

// ------------------------------------------------------------ entry point

static int runCommandLine(const char* file, const char* algo, int quantum) {
    ProcessList list;
    if (!loadFromFile(file, list)) return 1;
    showProcesses(list);
    if (quantum < 1) { std::printf("Quantum must be >= 1.\n"); return 1; }
    if (!std::strcmp(algo, "all")) runAll(list, quantum);
    else if (!std::strcmp(algo, "fcfs")) runOne(list, 1, quantum);
    else if (!std::strcmp(algo, "sjf")) runOne(list, 2, quantum);
    else if (!std::strcmp(algo, "priority")) runOne(list, 3, quantum);
    else if (!std::strcmp(algo, "rr")) runOne(list, 4, quantum);
    else {
        std::printf("Unknown algorithm '%s' (use fcfs, sjf, priority, rr or all).\n", algo);
        return 1;
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc >= 3) {
        int q = argc >= 4 ? std::atoi(argv[3]) : 2;
        return runCommandLine(argv[1], argv[2], q);
    }

    ProcessList list;
    int quantum = 2;
    for (;;) {
        std::printf("\n===== CPU Task Scheduler Simulator =====\n"
                    "  1. Enter processes manually\n"
                    "  2. Load processes from a text file\n"
                    "  3. Show current processes\n"
                    "  4. Run one algorithm\n"
                    "  5. Run all four and compare\n"
                    "  0. Exit\n");
        int choice;
        if (!readInt("Choice: ", 0, 5, choice) || choice == 0) break;

        if (choice == 1) {
            enterManually(list);
        } else if (choice == 2) {
            std::cout << "File path: " << std::flush;
            std::string path;
            if (!std::getline(std::cin, path)) break;
            loadFromFile(path, list);
        } else if (choice == 3) {
            if (list.n == 0) std::printf("No processes loaded yet.\n");
            else showProcesses(list);
        } else {
            if (list.n == 0) { std::printf("Load or enter processes first.\n"); continue; }
            int which = 0;
            if (choice == 4) {
                std::printf("  1. FCFS\n  2. SJF (non-preemptive)\n"
                            "  3. Priority (non-preemptive)\n  4. Round Robin\n");
                if (!readInt("Algorithm: ", 1, 4, which)) break;
            }
            if (choice == 5 || which == 4) {
                if (!readInt("Time quantum (>= 1): ", 1, kMaxValue, quantum)) break;
            }
            if (choice == 5) runAll(list, quantum);
            else runOne(list, which, quantum);
        }
    }
    std::printf("Goodbye.\n");
    return 0;
}
