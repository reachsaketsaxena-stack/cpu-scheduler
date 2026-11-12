// fifo_queue.h - plain (non-circular) FIFO queue of ints on a raw array.
// Front index only moves forward, so each slot is used once; the capacity
// must be >= the total number of enqueue calls (fine for FCFS: n processes).
#ifndef FIFO_QUEUE_H
#define FIFO_QUEUE_H

class FifoQueue {
public:
    explicit FifoQueue(int capacity);
    ~FifoQueue();
    FifoQueue(const FifoQueue&) = delete;
    FifoQueue& operator=(const FifoQueue&) = delete;

    bool enqueue(int value);        // false if no slot is left
    bool dequeue(int& value);       // false if empty
    bool isEmpty() const;
    int size() const;

private:
    int* data_;
    int capacity_;
    int head_;   // index of the next element to remove
    int tail_;   // index where the next element is written
};

#endif
