// report.h - console output: per-process table, Gantt chart, comparison table.
#ifndef REPORT_H
#define REPORT_H

#include "scheduler.h"

// Per-process table (arrival, burst, priority, completion, turnaround, waiting) + averages.
void printMetrics(const ScheduleResult& r);

// ASCII Gantt chart, wrapped to fit an ~80 column terminal.
void printGantt(const ScheduleResult& r);

// Table of average waiting / turnaround for `count` results; marks the best.
void printComparison(const ScheduleResult* results, int count);

#endif
