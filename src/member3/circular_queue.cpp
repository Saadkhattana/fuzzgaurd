#include "member3/circular_queue.h"

namespace fuzzguard {

CircularQueue::CircularQueue(std::size_t capacity)
    : buffer_(nullptr),
      capacity_(capacity == 0 ? 1 : capacity),  // avoid capacity 0
      head_(0),
      tail_(0),
      count_(0) {
    buffer_ = new TestInput[capacity_];
}

CircularQueue::~CircularQueue() {
    delete[] buffer_;
}

bool CircularQueue::enqueue(const TestInput& input) {
    if (isFull()) return false;
    buffer_[tail_] = input;
    tail_ = (tail_ + 1) % capacity_;   // wrap around
    ++count_;
    return true;
}

bool CircularQueue::dequeue(TestInput& out) {
    if (isEmpty()) return false;
    out = buffer_[head_];
    buffer_[head_] = TestInput();      // free the old bytes
    head_ = (head_ + 1) % capacity_;   // wrap around
    --count_;
    return true;
}

bool CircularQueue::peek(TestInput& out) const {
    if (isEmpty()) return false;
    out = buffer_[head_];
    return true;
}

bool CircularQueue::isEmpty() const { return count_ == 0; }
bool CircularQueue::isFull() const { return count_ == capacity_; }
std::size_t CircularQueue::size() const { return count_; }
std::size_t CircularQueue::capacity() const { return capacity_; }

void CircularQueue::clear() {
    for (std::size_t i = 0; i < capacity_; ++i) {
        buffer_[i] = TestInput();
    }
    head_ = 0;
    tail_ = 0;
    count_ = 0;
}

}  // namespace fuzzguard