#include "circular_queue.h"

CircularQueue::CircularQueue(int capacity)
    : data_(new int[capacity > 0 ? capacity : 1]),
      capacity_(capacity > 0 ? capacity : 1), head_(0), tail_(0), count_(0) {}

CircularQueue::~CircularQueue() { delete[] data_; }

// Write at tail, then wrap tail around the end of the array.
bool CircularQueue::enqueue(int value) {
    if (count_ == capacity_) return false;
    data_[tail_] = value;
    tail_ = (tail_ + 1) % capacity_;
    ++count_;
    return true;
}

// Read at head, then wrap head around the end of the array.
bool CircularQueue::dequeue(int& value) {
    if (count_ == 0) return false;
    value = data_[head_];
    head_ = (head_ + 1) % capacity_;
    --count_;
    return true;
}

bool CircularQueue::isEmpty() const { return count_ == 0; }
bool CircularQueue::isFull() const { return count_ == capacity_; }
int CircularQueue::size() const { return count_; }
