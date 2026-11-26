#ifndef FUZZGUARD_MEMBER3_CIRCULAR_QUEUE_H
#define FUZZGUARD_MEMBER3_CIRCULAR_QUEUE_H

#include <cstddef>
#include "common/types.h"

namespace fuzzguard {

// Fixed-capacity FIFO queue of TestInput, implemented manually
// with a dynamic array and wrap-around (modulo) indexing.
class CircularQueue {
public:
    explicit CircularQueue(std::size_t capacity);
    ~CircularQueue();

    // Copying is disabled: two queues must never own the same array.
    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    // Add at the back. Returns false if the queue is full.      O(1)
    bool enqueue(const TestInput& input);

    // Remove from the front into 'out'. False if empty.          O(1)
    bool dequeue(TestInput& out);

    // Copy the front item into 'out' without removing it.        O(1)
    bool peek(TestInput& out) const;

    bool        isEmpty() const;   // O(1)
    bool        isFull() const;    // O(1)
    std::size_t size() const;      // O(1)
    std::size_t capacity() const;  // O(1)

    // Remove everything.                                         O(capacity)
    void clear();

private:
    TestInput*  buffer_;    // the array that holds the items
    std::size_t capacity_;  // maximum number of items
    std::size_t head_;      // index of the front item
    std::size_t tail_;      // index where the next item will be written
    std::size_t count_;     // current number of items
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_MEMBER3_CIRCULAR_QUEUE_H