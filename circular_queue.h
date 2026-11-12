// circular_queue.h - fixed-capacity circular queue of ints (ring buffer).
// Head and tail wrap around with modulo, so freed slots are reused.
#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H

class CircularQueue {
public:
    explicit CircularQueue(int capacity);
    ~CircularQueue();
    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    bool enqueue(int value);        // false if full
    bool dequeue(int& value);       // false if empty
    bool isEmpty() const;
    bool isFull() const;
    int size() const;

private:
    int* data_;
    int capacity_;
    int head_;   // index of the front element
    int tail_;   // index where the next element is written
    int count_;  // number of stored elements (distinguishes full from empty)
};

#endif
