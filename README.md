# CPU Task Scheduler Simulator

Compares FCFS, SJF (non-preemptive), Priority (non-preemptive) and Round Robin on the same set of processes. Standard C++17, no platform-specific headers. The queues and the min-heap are hand-written on raw arrays (no `std::queue`, `std::priority_queue` or `std::vector`).

preemptive: the task at hand can run dynamically i.e it can work on a task uptill the quant time alloted. this decreases the avg waiting time.

non preemptive: the task at hand has to be completed fully once started no matter the burst time. this increases the avg waiting time

## Compile

Windows (MinGW g++) or Linux:
```
g++ -std=c++17 -Wall -Wextra -O2 -o scheduler main.cpp scheduler.cpp report.cpp fifo_queue.cpp circular_queue.cpp min_heap.cpp
```
macOS (clang++):
```
clang++ -std=c++17 -Wall -Wextra -O2 -o scheduler main.cpp scheduler.cpp report.cpp fifo_queue.cpp circular_queue.cpp min_heap.cpp
```
Or with make (`mingw32-make` on MinGW; set the compiler with `make CXX=clang++`):
```
make
```

## Run

Menu mode (Windows: `scheduler.exe`):
```
./scheduler
```
Menu: enter processes manually, load from a file, show processes, run one algorithm, or run all four and compare. Round Robin asks for a time quantum.

Command-line mode: `./scheduler <file> <fcfs|sjf|priority|rr|all> [quantum]`
```
./scheduler tests/01_textbook.txt all 4
```
Run every test file: `make test`

## Input file format

One process per line: `id arrival burst priority`. Lower priority number = higher priority. Lines starting with `#` and blank lines are ignored. Burst must be >= 1, arrival >= 0, ids unique.
```
# id arrival burst priority
1 0 8 3
2 1 4 2
```

## Test files (`tests/`)
| File | Case |
|---|---|
| `01_textbook.txt` | Standard 4-process example with staggered arrivals |
| `02_all_arrive_zero.txt` | All processes arrive at time 0 |
| `03_idle_gap.txt` | CPU idle between time 3 and 10 |
| `04_single_process.txt` | One process, arriving at time 5 |
| `05_ties.txt` | Tied burst times and tied priorities |

## Tie-breaking and idle time
- SJF/Priority ties: smaller arrival time first, then input order.
- Round Robin: processes that arrive during a time slice join the queue before the preempted process goes to the back.
- If no process is ready, the CPU idles until the next arrival; this shows as `IDLE` in the Gantt chart.
