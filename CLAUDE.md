# CPU Task Scheduler Simulator

C++17 console project for the JIIT Noida DSA Design Lab (25B17CI578). Synopsis: "A Comparative Simulation of FCFS, SJF, Priority, and Round Robin CPU Scheduling Algorithms".

## What it does
Takes a set of processes (id, arrival, burst, priority), runs four scheduling algorithms on the same workload, and reports per-process waiting/turnaround time, averages, an ASCII Gantt chart per algorithm, and a final comparison table.

## Design (from the synopsis)
- `Process` struct: id, arrival, burst, priority, remaining, completion, waiting, turnaround. Stored in a dynamically allocated array.
- Each algorithm is its own function and works on a **fresh copy** of the process array, so results are comparable.
- FCFS: FIFO queue, ordered by arrival time.
- SJF (non-preemptive): min-heap keyed on burst time among arrived processes.
- Priority (non-preemptive): min-heap keyed on priority value (lower = higher priority), tie-break on arrival time.
- Round Robin: circular queue + user-given time quantum, tracking remaining time.
- waiting = turnaround - burst; turnaround = completion - arrival.
- Must handle idle CPU gaps, tied values, and a single process.

## Rules
- Standard C++17 only. No `windows.h`, `conio.h`, `system("cls")`. Must build with g++/MinGW and clang++ on macOS.
- FIFO queue, circular queue and binary min-heap are implemented manually on raw arrays/pointers. **Do not use** `std::queue`, `std::priority_queue` or `std::vector`.
- Short comments explaining the logic in each function.

## Layout
- `process.h` - Process struct
- `fifo_queue.*`, `circular_queue.*`, `min_heap.*` - data structures
- `scheduler.*` - the four algorithms, metrics, `ScheduleResult`
- `report.*` - metrics table, Gantt chart, comparison table
- `main.cpp` - menu + command-line mode
- `tests/` - five input files; `Makefile`; `README.md`

## Conventions
- Input file lines: `id arrival burst priority` (`#` comments and blank lines allowed).
- Ties: heap order is (key, arrival, input order). Round Robin admits newly arrived processes before re-queuing the preempted one.
- Build: `make`; test all files: `make test`.
