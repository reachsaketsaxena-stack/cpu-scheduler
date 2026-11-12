// min_heap.h - binary min-heap on a raw array.
// Each node carries a primary key plus two tie-breakers, compared in order
// (key, tie1, tie2), and the index of the process it refers to.
#ifndef MIN_HEAP_H
#define MIN_HEAP_H

struct HeapNode {
    int key;    // primary key (burst time for SJF, priority for Priority)
    int tie1;   // first tie-breaker (arrival time)
    int tie2;   // second tie-breaker (input order) so the result is deterministic
    int index;  // index of the process in the process array
};

class MinHeap {
public:
    explicit MinHeap(int capacity);
    ~MinHeap();
    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;

    bool push(const HeapNode& node);   // O(log n); false if full
    bool pop(HeapNode& out);           // O(log n); removes the minimum
    bool isEmpty() const;
    int size() const;

private:
    HeapNode* data_;
    int capacity_;
    int size_;

    static bool less(const HeapNode& a, const HeapNode& b);
    void siftUp(int i);
    void siftDown(int i);
};

#endif
