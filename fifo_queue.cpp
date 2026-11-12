#include "fifo_queue.h"

FifoQueue::FifoQueue(int capacity)
    : data_(new int[capacity > 0 ? capacity : 1]),
      capacity_(capacity > 0 ? capacity : 1), head_(0), tail_(0) {}

FifoQueue::~FifoQueue() { delete[] data_; }

// Write at tail and advance it; the queue never wraps, so it is full at capacity.
bool FifoQueue::enqueue(int value) {
    if (tail_ >= capacity_) return false;
    data_[tail_++] = value;
    return true;
}

// Read at head and advance it; empty when head catches up with tail.
bool FifoQueue::dequeue(int& value) {
    if (head_ >= tail_) return false;
    value = data_[head_++];
    return true;
}

bool FifoQueue::isEmpty() const { return head_ >= tail_; }
int FifoQueue::size() const { return tail_ - head_; }
