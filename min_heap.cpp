#include "min_heap.h"

MinHeap::MinHeap(int capacity)
    : data_(new HeapNode[capacity > 0 ? capacity : 1]),
      capacity_(capacity > 0 ? capacity : 1), size_(0) {}

MinHeap::~MinHeap() { delete[] data_; }

// Lexicographic comparison on (key, tie1, tie2).
bool MinHeap::less(const HeapNode& a, const HeapNode& b) {
    if (a.key != b.key) return a.key < b.key;
    if (a.tie1 != b.tie1) return a.tie1 < b.tie1;
    return a.tie2 < b.tie2;
}

// Move node i up while it is smaller than its parent (parent of i is (i-1)/2).
void MinHeap::siftUp(int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!less(data_[i], data_[parent])) break;
        HeapNode tmp = data_[i]; data_[i] = data_[parent]; data_[parent] = tmp;
        i = parent;
    }
}

// Move node i down, swapping with its smaller child, until the heap property holds.
void MinHeap::siftDown(int i) {
    for (;;) {
        int l = 2 * i + 1, r = 2 * i + 2, smallest = i;
        if (l < size_ && less(data_[l], data_[smallest])) smallest = l;
        if (r < size_ && less(data_[r], data_[smallest])) smallest = r;
        if (smallest == i) break;
        HeapNode tmp = data_[i]; data_[i] = data_[smallest]; data_[smallest] = tmp;
        i = smallest;
    }
}

// Append at the end, then restore the heap order upward.
bool MinHeap::push(const HeapNode& node) {
    if (size_ == capacity_) return false;
    data_[size_] = node;
    siftUp(size_);
    ++size_;
    return true;
}

// Root is the minimum: take it, move the last node to the root, sift down.
bool MinHeap::pop(HeapNode& out) {
    if (size_ == 0) return false;
    out = data_[0];
    --size_;
    if (size_ > 0) {
        data_[0] = data_[size_];
        siftDown(0);
    }
    return true;
}

bool MinHeap::isEmpty() const { return size_ == 0; }
int MinHeap::size() const { return size_; }
