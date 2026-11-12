# Report Notes: CPU Task Scheduler Simulator

Source files described here: `process.h`, `fifo_queue.*`, `circular_queue.*`, `min_heap.*`, `scheduler.*`, `report.*`, `main.cpp`. Notation: `n` = number of processes, `B` = sum of all burst times, `q` = time quantum, `S` = number of Gantt segments.

---

# Section A: Implementation Details

## A.1 The Process struct (`process.h`)

```cpp
struct Process {
    int id, arrival, burst, priority, remaining, completion, waiting, turnaround;
};
```

| Field | Meaning | Where it is set / used in the code |
|---|---|---|
| `id` | Process number, printed as `P<id>` | Set by `ProcessList::add` in `main.cpp` (manual entry assigns 1..n; file loading uses the id in the file). Used for Gantt labels and the per-process table. |
| `arrival` | Time the process arrives | Input. Used by `orderByArrival`, by the "admit arrived processes" checks, as the first tie-breaker in the heap, and in `turnaround = completion - arrival`. |
| `burst` | Total CPU time needed | Input. Run length in FCFS/SJF/Priority, heap key in SJF, and in `waiting = turnaround - burst`. |
| `priority` | Priority value, lower number = higher priority | Input. Heap key in Priority scheduling only. |
| `remaining` | CPU time still needed | `initResult` sets it to `burst`. Round Robin subtracts each slice from it; the other three algorithms set it to 0 when a process finishes. |
| `completion` | Time the process finishes | Set inside each algorithm when the process finishes. |
| `turnaround` | `completion - arrival` | Set by `computeMetrics`. |
| `waiting` | `turnaround - burst` | Set by `computeMetrics`. |

`ProcessList::add` (main.cpp) initialises `remaining = burst` and `completion = waiting = turnaround = 0`. Input values are limited to 1,000,000 (`kMaxValue`); burst must be >= 1 and arrival >= 0.

**Result record (`scheduler.h`).** `Segment {pid, start, end}` is one Gantt block (`pid == -1` means IDLE). `ScheduleResult` holds `name`, `procs` (the algorithm's private copy), `n`, `segs`, `nseg`, `segCap`, `avgWaiting`, `avgTurnaround`. It owns its arrays (freed in the destructor); its copy constructor and assignment are deleted.

**Fresh copy per algorithm.** `initResult` (scheduler.cpp) copies the input array, resets `remaining`, `completion`, `waiting` and `turnaround`, and allocates `total burst + n + 1` Gantt segments. Each `run...` function calls it first, so every algorithm works on its own copy of the same input.

## A.2 Data structures

All three store `int` or `HeapNode` values in an array allocated with `new[]` and freed with `delete[]` in the destructor. Copy constructor and assignment are deleted on each. No `std::queue`, `std::priority_queue` or `std::vector` is used.

### FIFO queue: `fifo_queue.h`, `fifo_queue.cpp` (class `FifoQueue`)
Array `data_` with `head_` (next to remove) and `tail_` (next free slot). The indices only move forward and never wrap, so capacity must cover every enqueue ever made (FCFS enqueues exactly `n` items).

| Function | What it does | Time |
|---|---|---|
| `FifoQueue(int capacity)` | allocates the array (capacity below 1 becomes 1) | O(1) allocation |
| `enqueue(int)` | writes at `tail_`, increments it; returns false if `tail_ >= capacity_` | O(1) |
| `dequeue(int&)` | reads at `head_`, increments it; returns false if empty | O(1) |
| `isEmpty()` | `head_ >= tail_` | O(1) |
| `size()` | `tail_ - head_` | O(1) |
| `~FifoQueue()` | `delete[]` | O(1) |

Space: O(capacity).

### Circular queue: `circular_queue.h`, `circular_queue.cpp` (class `CircularQueue`)
Array `data_` with `head_`, `tail_` and `count_`. Both indices advance with `% capacity_`, so freed slots are reused. `count_` tells full from empty (`head_ == tail_` is true in both cases).

| Function | What it does | Time |
|---|---|---|
| `CircularQueue(int capacity)` | allocates the array | O(1) allocation |
| `enqueue(int)` | writes at `tail_`, `tail_ = (tail_+1) % capacity_`, `count_++`; false if full | O(1) |
| `dequeue(int&)` | reads at `head_`, `head_ = (head_+1) % capacity_`, `count_--`; false if empty | O(1) |
| `isEmpty()`, `isFull()`, `size()` | compare / return `count_` | O(1) |
| `~CircularQueue()` | `delete[]` | O(1) |

Space: O(capacity). Round Robin creates it with capacity `n`, because a process is in the queue at most once.

### Binary min-heap: `min_heap.h`, `min_heap.cpp` (class `MinHeap`, struct `HeapNode`)
A complete binary tree stored in an array: parent of `i` is `(i-1)/2`, children are `2i+1` and `2i+2`; every parent compares less than or equal to its children, so the minimum is at index 0.

`HeapNode {key, tie1, tie2, index}`: `key` is the primary key, `tie1` and `tie2` are tie-breakers, `index` is the process's position in the process array. The private `less(a, b)` compares `key`, then `tie1`, then `tie2`.

| Function | What it does | Time |
|---|---|---|
| `MinHeap(int capacity)` | allocates the node array | O(1) allocation |
| `push(const HeapNode&)` | appends at index `size_`, then `siftUp`; false if full | O(log n) |
| `siftUp(i)` (private) | swaps the node with its parent while it is smaller | O(log n) |
| `pop(HeapNode&)` | returns the root, moves the last node to the root, then `siftDown(0)`; false if empty | O(log n) |
| `siftDown(i)` (private) | swaps the node with its smaller child until neither child is smaller | O(log n) |
| `isEmpty()`, `size()` | compare / return `size_` | O(1) |
| `~MinHeap()` | `delete[]` | O(1) |

Space: O(capacity). The scheduler creates it with capacity `n`.

## A.3 Shared helpers in `scheduler.cpp`

- **`orderByArrival(p, n)`**: returns an array of process indices sorted by arrival time using a stable insertion sort (equal arrivals keep input order). The process array itself is not rearranged. Time O(n²) worst case, O(n) extra space.
- **`addSegment(out, pid, start, end)`**: appends a Gantt segment; ignores empty ones; if the previous segment has the same `pid` and ends exactly at `start`, it extends that segment instead of adding a new one. O(1).
- **`computeMetrics(out)`**: see A.5. O(n).
- **`initResult`**: see A.1. O(n).

## A.4 The four algorithms

### FCFS: `runFCFS` (scheduler.cpp)
Data structure: `FifoQueue`.
1. `initResult` makes the private copy.
2. `orderByArrival` sorts the indices by arrival time.
3. Enqueue all `n` indices into a `FifoQueue` in that order.
4. Set `time = 0`. Dequeue one process at a time.
5. If `time < arrival`, the CPU is idle: add an IDLE segment from `time` to `arrival` and set `time = arrival`.
6. Add a segment `[time, time + burst]` for the process, set `time += burst`, `remaining = 0`, `completion = time`.
7. When the queue is empty, call `computeMetrics`.

Time: O(n²) worst case overall (insertion sort); the queue loop itself is O(n).

### SJF, non-preemptive: `runSJF` calls `runHeapScheduler(..., byBurst = true, ...)`
Data structure: `MinHeap` keyed on burst time.

### Priority, non-preemptive: `runPriority` calls `runHeapScheduler(..., byBurst = false, ...)`
Data structure: `MinHeap` keyed on priority value (lower = sooner).

`runHeapScheduler` steps (shared by both):
1. `initResult`, then `orderByArrival`; create a `MinHeap` of capacity `n`. Set `time = 0`, `next = 0`, `done = 0`.
2. While `done < n`: push into the heap every process in the sorted list with `arrival <= time`, using the node `{key, arrival, input index, input index}` where `key` is `burst` (SJF) or `priority` (Priority). Advance `next` for each.
3. If the heap is empty, nobody is ready: add an IDLE segment from `time` to the next process's arrival, set `time` to it and go back to step 2.
4. Otherwise `pop` the minimum, add a segment `[time, time + burst]`, set `time += burst`, `remaining = 0`, `completion = time`, `done++`. The process runs to completion (non-preemptive).
5. After the loop, `computeMetrics`.

Tie-breaking comes from the node: equal key, then earlier arrival, then smaller input index.
Time: the loop does `n` pushes and `n` pops, O(n log n); with the O(n²) worst-case insertion sort the total is O(n²) worst case.

### Round Robin: `runRoundRobin(src, n, quantum, out)`
Data structure: `CircularQueue` of capacity `n`.
1. `initResult`, `orderByArrival`; `time = 0`, `next = 0`, `done = 0`.
2. While `done < n`: enqueue every process with `arrival <= time` (in sorted order).
3. If the queue is empty (`dequeue` fails): add an IDLE segment up to the next arrival, set `time` to it, and repeat.
4. Dequeue the front process. `slice = min(remaining, quantum)`. Add a segment `[time, time + slice]`, `time += slice`, `remaining -= slice`.
5. Enqueue every process that arrived by the new `time`. This happens before step 6, so new arrivals go ahead of the process just preempted.
6. If `remaining > 0`, enqueue the process again at the back; otherwise set `completion = time` and `done++`.
7. After the loop, `computeMetrics`.

Time: each loop iteration handles one slice or one idle jump and does O(1) queue work; there are at most `B/q + n` slices plus at most `n` idle jumps, so the loop is O(B/q + n); with the insertion sort the total is O(n² + B/q).

## A.5 How waiting time, turnaround time and the Gantt chart are computed

**Completion time** is recorded inside each algorithm at the moment the process finishes (`time` after its last slice).

**`computeMetrics`** then loops over all processes:
```
turnaround = completion - arrival
waiting    = turnaround - burst
avgWaiting    = (sum of waiting) / n
avgTurnaround = (sum of turnaround) / n
```
Example from the textbook test, P3 under Round Robin: completion 26, arrival 2, burst 9, so turnaround = 24 and waiting = 15.

**Gantt chart.**
1. *Recording* (`addSegment`): every time the CPU runs a process or sits idle, a `Segment {pid, start, end}` is appended (`pid = -1` for idle). Consecutive time for the same process is merged into one segment.
2. *Printing* (`printGantt` in `report.cpp`): each segment becomes one cell. The label is `P<id>` or `IDLE`. Cell width is `max(label length + 2, min(2 * duration, 10))`; the label is centred. Three strings are built together (the `+---+` border, the `|  P1  |` label line, and the time line); `placeNumber` writes each start time under the cell's left border, and the final end time is written after the last cell. A row is wrapped to a new line when adding the next cell would pass 78 characters.
3. *Time:* O(S) segments printed.

**Printing the tables.** `printMetrics` prints one row per process in input order plus the two averages. `printComparison` prints the average waiting and turnaround of all four algorithms and puts `*` on the lowest value of each column (the first algorithm wins a tie).

## A.6 Complexity summary

| Algorithm | Function | Data structure | Scheduling loop | Whole function (with the insertion sort) |
|---|---|---|---|---|
| FCFS | `runFCFS` | `FifoQueue` | O(n) | O(n²) worst case |
| SJF | `runSJF` (`runHeapScheduler`) | `MinHeap` (burst) | O(n log n) | O(n²) worst case |
| Priority | `runPriority` (`runHeapScheduler`) | `MinHeap` (priority) | O(n log n) | O(n²) worst case |
| Round Robin | `runRoundRobin` | `CircularQueue` | O(B/q + n) | O(n² + B/q) |

The O(n²) term comes only from `orderByArrival` (insertion sort). Space is O(n) for each algorithm plus O(B + n) for the Gantt segment array.

---

# Section B: Results

All outputs below are the real output of `scheduler.exe <file> all 4` (Round Robin quantum 4). Input format: `id arrival burst priority`.

## Test 1: Standard textbook example (`tests/01_textbook.txt`)

**Input**

```
# Classic textbook workload: id arrival burst priority
1 0 8 3
2 1 4 2
3 2 9 1
4 3 5 4
```

**Program output** (`scheduler.exe tests/01_textbook.txt all 4`)

```
Loaded 4 processes from 'tests/01_textbook.txt'.

PID    Arrival  Burst  Prio
P1           0      8     3
P2           1      4     2
P3           2      9     1
P4           3      5     4

=== FCFS ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      8     3           8           8        0
P2           1      4     2          12          11        7
P3           2      9     1          21          19       10
P4           3      5     4          26          23       18
Average waiting time    : 8.75
Average turnaround time : 15.25

Gantt chart (FCFS):
+----------+--------+----------+----------+
|    P1    |   P2   |    P3    |    P4    |
+----------+--------+----------+----------+
0          8        12         21         26

=== SJF ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      8     3           8           8        0
P2           1      4     2          12          11        7
P3           2      9     1          26          24       15
P4           3      5     4          17          14        9
Average waiting time    : 7.75
Average turnaround time : 14.25

Gantt chart (SJF):
+----------+--------+----------+----------+
|    P1    |   P2   |    P4    |    P3    |
+----------+--------+----------+----------+
0          8        12         17         26

=== Priority ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      8     3           8           8        0
P2           1      4     2          21          20       16
P3           2      9     1          17          15        6
P4           3      5     4          26          23       18
Average waiting time    : 10.00
Average turnaround time : 16.50

Gantt chart (Priority):
+----------+----------+--------+----------+
|    P1    |    P3    |   P2   |    P4    |
+----------+----------+--------+----------+
0          8          17       21         26

=== Round Robin ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      8     3          20          20       12
P2           1      4     2           8           7        3
P3           2      9     1          26          24       15
P4           3      5     4          25          22       17
Average waiting time    : 11.75
Average turnaround time : 18.25

Gantt chart (Round Robin):
+--------+--------+--------+--------+--------+--------+----+----+
|   P1   |   P2   |   P3   |   P4   |   P1   |   P3   | P4 | P3 |
+--------+--------+--------+--------+--------+--------+----+----+
0        4        8        12       16       20       24   25   26

Round Robin time quantum = 4

=== Comparison ===
Algorithm        Avg Waiting Time  Avg Turnaround Time
FCFS                     8.75              15.25
SJF                      7.75 *            14.25 *
Priority                10.00              16.50
Round Robin             11.75              18.25
(* = lowest; the first algorithm wins a tie)
```

**Analysis**

- SJF has the lowest averages (7.75 waiting, 14.25 turnaround). After P1 finishes at 8, it runs the shortest ready jobs first (P2 with burst 4, then P4 with burst 5, then P3 with burst 9), so the 9-unit P3 goes last and delays nobody else.
- FCFS (8.75 / 15.25) simply follows arrival order, so P4 waits 18 behind the 9-unit P3. Priority is worse (10.00 / 16.50) because after P1 it picks P3 (priority 1, but the longest job at burst 9) and makes P2 and P4 wait for it: P2 waits 16 and P4 waits 18.
- Round Robin (quantum 4) has the highest averages (11.75 / 18.25) because P1 and P3 are split into several slices, so P1 finishes at 20 instead of 8. Its benefit is that P2 finishes at 8 with waiting time 3, compared with 7 under FCFS and SJF and 16 under Priority.

---

## Test 2: All processes arrive at time 0 (`tests/02_all_arrive_zero.txt`)

**Input**

```
# Every process arrives at time 0: id arrival burst priority
1 0 10 3
2 0 1 1
3 0 2 4
4 0 1 5
5 0 5 2
```

**Program output** (`scheduler.exe tests/02_all_arrive_zero.txt all 4`)

```
Loaded 5 processes from 'tests/02_all_arrive_zero.txt'.

PID    Arrival  Burst  Prio
P1           0     10     3
P2           0      1     1
P3           0      2     4
P4           0      1     5
P5           0      5     2

=== FCFS ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0     10     3          10          10        0
P2           0      1     1          11          11       10
P3           0      2     4          13          13       11
P4           0      1     5          14          14       13
P5           0      5     2          19          19       14
Average waiting time    : 9.60
Average turnaround time : 13.40

Gantt chart (FCFS):
+----------+----+----+----+----------+
|    P1    | P2 | P3 | P4 |    P5    |
+----------+----+----+----+----------+
0          10   11   13   14         19

=== SJF ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0     10     3          19          19        9
P2           0      1     1           1           1        0
P3           0      2     4           4           4        2
P4           0      1     5           2           2        1
P5           0      5     2           9           9        4
Average waiting time    : 3.20
Average turnaround time : 7.00

Gantt chart (SJF):
+----+----+----+----------+----------+
| P2 | P4 | P3 |    P5    |    P1    |
+----+----+----+----------+----------+
0    1    2    4          9          19

=== Priority ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0     10     3          16          16        6
P2           0      1     1           1           1        0
P3           0      2     4          18          18       16
P4           0      1     5          19          19       18
P5           0      5     2           6           6        1
Average waiting time    : 8.20
Average turnaround time : 12.00

Gantt chart (Priority):
+----+----------+----------+----+----+
| P2 |    P5    |    P1    | P3 | P4 |
+----+----------+----------+----+----+
0    1          6          16   18   19

=== Round Robin ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0     10     3          19          19        9
P2           0      1     1           5           5        4
P3           0      2     4           7           7        5
P4           0      1     5           8           8        7
P5           0      5     2          17          17       12
Average waiting time    : 7.40
Average turnaround time : 11.20

Gantt chart (Round Robin):
+--------+----+----+----+--------+--------+----+----+
|   P1   | P2 | P3 | P4 |   P5   |   P1   | P5 | P1 |
+--------+----+----+----+--------+--------+----+----+
0        4    5    7    8        12       16   17   19

Round Robin time quantum = 4

=== Comparison ===
Algorithm        Avg Waiting Time  Avg Turnaround Time
FCFS                     9.60              13.40
SJF                      3.20 *             7.00 *
Priority                 8.20              12.00
Round Robin              7.40              11.20
(* = lowest; the first algorithm wins a tie)
```

**Analysis**

- SJF is clearly best (3.20 waiting, 7.00 turnaround) because the order 1, 1, 2, 5, 10 (P2, P4, P3, P5, P1) puts the short jobs first. FCFS is worst (9.60 / 13.40): P1 (burst 10) runs first, so every other process waits at least 10 units.
- Priority (8.20 / 12.00) runs P2, P5, P1, P3, P4. P3 and P4 have priority values 4 and 5, so they run last and wait 16 and 18 even though their bursts are only 2 and 1.
- Round Robin with quantum 4 (7.40 / 11.20) lets the short jobs P2, P3 and P4 finish at 5, 7 and 8, but P1 and P5 are split and finish at 19 and 17. It sits between FCFS and SJF.
- P2 and P4 both have burst 1 and arrive at 0, so SJF ran P2 first by input order; this is the tie-break rule at work.

---

## Test 3: Idle CPU gap (`tests/03_idle_gap.txt`)

**Input**

```
# CPU is idle between time 3 and 10: id arrival burst priority
1 0 3 2
2 10 2 1
3 11 4 3
```

**Program output** (`scheduler.exe tests/03_idle_gap.txt all 4`)

```
Loaded 3 processes from 'tests/03_idle_gap.txt'.

PID    Arrival  Burst  Prio
P1           0      3     2
P2          10      2     1
P3          11      4     3

=== FCFS ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      3     2           3           3        0
P2          10      2     1          12           2        0
P3          11      4     3          16           5        1
Average waiting time    : 0.33
Average turnaround time : 3.33

Gantt chart (FCFS):
+------+----------+----+--------+
|  P1  |   IDLE   | P2 |   P3   |
+------+----------+----+--------+
0      3          10   12       16

=== SJF ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      3     2           3           3        0
P2          10      2     1          12           2        0
P3          11      4     3          16           5        1
Average waiting time    : 0.33
Average turnaround time : 3.33

Gantt chart (SJF):
+------+----------+----+--------+
|  P1  |   IDLE   | P2 |   P3   |
+------+----------+----+--------+
0      3          10   12       16

=== Priority ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      3     2           3           3        0
P2          10      2     1          12           2        0
P3          11      4     3          16           5        1
Average waiting time    : 0.33
Average turnaround time : 3.33

Gantt chart (Priority):
+------+----------+----+--------+
|  P1  |   IDLE   | P2 |   P3   |
+------+----------+----+--------+
0      3          10   12       16

=== Round Robin ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      3     2           3           3        0
P2          10      2     1          12           2        0
P3          11      4     3          16           5        1
Average waiting time    : 0.33
Average turnaround time : 3.33

Gantt chart (Round Robin):
+------+----------+----+--------+
|  P1  |   IDLE   | P2 |   P3   |
+------+----------+----+--------+
0      3          10   12       16

Round Robin time quantum = 4

=== Comparison ===
Algorithm        Avg Waiting Time  Avg Turnaround Time
FCFS                     0.33 *             3.33 *
SJF                      0.33               3.33
Priority                 0.33               3.33
Round Robin              0.33               3.33
(* = lowest; the first algorithm wins a tie)
```

**Analysis**

- All four algorithms produce the same schedule and the same averages (0.33 waiting, 3.33 turnaround): P1 runs 0 to 3, the CPU is IDLE from 3 to 10, P2 runs 10 to 12 and P3 runs 12 to 16.
- They agree because there is never a real choice: P1 is alone, and P3 (arrives at 11) is the only process waiting when P2 finishes at 12. The only waiting time is P3's 1 unit (12 - 11).
- The idle interval is not counted in anyone's waiting time because no process was present then. With quantum 4, P3 (burst 4) fits in one slice, so Round Robin does not preempt anything. The comparison table marks FCFS with `*` only because the first algorithm wins a tie.

---

## Test 4: Single process (`tests/04_single_process.txt`)

**Input**

```
# One process that arrives late (CPU idle 0-5): id arrival burst priority
1 5 7 1
```

**Program output** (`scheduler.exe tests/04_single_process.txt all 4`)

```
Loaded 1 processes from 'tests/04_single_process.txt'.

PID    Arrival  Burst  Prio
P1           5      7     1

=== FCFS ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           5      7     1          12           7        0
Average waiting time    : 0.00
Average turnaround time : 7.00

Gantt chart (FCFS):
+----------+----------+
|   IDLE   |    P1    |
+----------+----------+
0          5          12

=== SJF ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           5      7     1          12           7        0
Average waiting time    : 0.00
Average turnaround time : 7.00

Gantt chart (SJF):
+----------+----------+
|   IDLE   |    P1    |
+----------+----------+
0          5          12

=== Priority ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           5      7     1          12           7        0
Average waiting time    : 0.00
Average turnaround time : 7.00

Gantt chart (Priority):
+----------+----------+
|   IDLE   |    P1    |
+----------+----------+
0          5          12

=== Round Robin ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           5      7     1          12           7        0
Average waiting time    : 0.00
Average turnaround time : 7.00

Gantt chart (Round Robin):
+----------+----------+
|   IDLE   |    P1    |
+----------+----------+
0          5          12

Round Robin time quantum = 4

=== Comparison ===
Algorithm        Avg Waiting Time  Avg Turnaround Time
FCFS                     0.00 *             7.00 *
SJF                      0.00               7.00
Priority                 0.00               7.00
Round Robin              0.00               7.00
(* = lowest; the first algorithm wins a tie)
```

**Analysis**

- All four algorithms give the same result: the CPU is IDLE from 0 to 5 (the process arrives at 5), then P1 runs 5 to 12. Completion 12, turnaround 7, waiting 0.
- With one process there is nothing to choose between, so the choice of algorithm cannot matter. Turnaround equals the burst time (7) and waiting is 0.
- In Round Robin the process is cut at the quantum (5 to 9, then 9 to 12), but it is alone in the queue and runs again immediately; `addSegment` merges the two slices into one block, which is why the chart shows a single P1 cell.

---

## Test 5: Tied burst times and priorities (`tests/05_ties.txt`)

**Input**

```
# Tied burst times and tied priorities: id arrival burst priority
1 0 4 2
2 0 4 2
3 0 4 1
4 2 4 1
5 2 3 1
```

**Program output** (`scheduler.exe tests/05_ties.txt all 4`)

```
Loaded 5 processes from 'tests/05_ties.txt'.

PID    Arrival  Burst  Prio
P1           0      4     2
P2           0      4     2
P3           0      4     1
P4           2      4     1
P5           2      3     1

=== FCFS ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      4     2           4           4        0
P2           0      4     2           8           8        4
P3           0      4     1          12          12        8
P4           2      4     1          16          14       10
P5           2      3     1          19          17       14
Average waiting time    : 7.20
Average turnaround time : 11.00

Gantt chart (FCFS):
+--------+--------+--------+--------+------+
|   P1   |   P2   |   P3   |   P4   |  P5  |
+--------+--------+--------+--------+------+
0        4        8        12       16     19

=== SJF ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      4     2           4           4        0
P2           0      4     2          11          11        7
P3           0      4     1          15          15       11
P4           2      4     1          19          17       13
P5           2      3     1           7           5        2
Average waiting time    : 6.60
Average turnaround time : 10.40

Gantt chart (SJF):
+--------+------+--------+--------+--------+
|   P1   |  P5  |   P2   |   P3   |   P4   |
+--------+------+--------+--------+--------+
0        4      7        11       15       19

=== Priority ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      4     2          15          15       11
P2           0      4     2          19          19       15
P3           0      4     1           4           4        0
P4           2      4     1           8           6        2
P5           2      3     1          11           9        6
Average waiting time    : 6.80
Average turnaround time : 10.60

Gantt chart (Priority):
+--------+--------+------+--------+--------+
|   P3   |   P4   |  P5  |   P1   |   P2   |
+--------+--------+------+--------+--------+
0        4        8      11       15       19

=== Round Robin ===
PID    Arrival  Burst  Prio  Completion  Turnaround  Waiting
P1           0      4     2           4           4        0
P2           0      4     2           8           8        4
P3           0      4     1          12          12        8
P4           2      4     1          16          14       10
P5           2      3     1          19          17       14
Average waiting time    : 7.20
Average turnaround time : 11.00

Gantt chart (Round Robin):
+--------+--------+--------+--------+------+
|   P1   |   P2   |   P3   |   P4   |  P5  |
+--------+--------+--------+--------+------+
0        4        8        12       16     19

Round Robin time quantum = 4

=== Comparison ===
Algorithm        Avg Waiting Time  Avg Turnaround Time
FCFS                     7.20              11.00
SJF                      6.60 *            10.40 *
Priority                 6.80              10.60
Round Robin              7.20              11.00
(* = lowest; the first algorithm wins a tie)
```

**Analysis**

- SJF is best (6.60 / 10.40), then Priority (6.80 / 10.60), then FCFS and Round Robin (both 7.20 / 11.00). SJF picks P5 (burst 3) first at time 4; the remaining ties on burst 4 (P2, P3, P4) are broken by arrival time and then input order, giving P2, P3, P4.
- Priority runs P3 first (priority 1, the best among the processes that have arrived at time 0). At time 4, P4 and P5 tie on priority 1 and arrival 2, so input order puts P4 first; P1 and P2 tie on priority 2 and arrival 0, so P1 runs before P2.
- Round Robin gives exactly the same schedule and numbers as FCFS because every burst (4, 4, 4, 4, 3) is at most the quantum of 4, so no process is ever preempted and the queue order is arrival order.
- The results differ because the algorithms order the same ties differently: SJF favours the shorter P5, while FCFS and Round Robin keep input order.
