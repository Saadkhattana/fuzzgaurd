#include "member3/max_heap.h"

#include <utility>   // std::swap, std::move

namespace fuzzguard {

MaxHeap::MaxHeap(std::size_t initialCapacity)
    : data_(nullptr),
      capacity_(initialCapacity == 0 ? 1 : initialCapacity),
      size_(0),
      nextSequence_(0) {
    data_ = new Seed[capacity_];
}

MaxHeap::~MaxHeap() {
    delete[] data_;
}

// Ordering rule used everywhere in the heap.
bool MaxHeap::higher(const Seed& a, const Seed& b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    if (a.input.size() != b.input.size()) return a.input.size() < b.input.size();
    return a.sequence < b.sequence;   // sequences are unique, so no ties
}

// Move the item at 'index' UP until its parent is better than it.
void MaxHeap::siftUp(std::size_t index) {
    while (index > 0) {
        std::size_t parent = (index - 1) / 2;
        if (higher(data_[index], data_[parent])) {
            std::swap(data_[index], data_[parent]);
            index = parent;
        } else {
            break;
        }
    }
}

// Move the item at 'index' DOWN until both children are worse than it.
void MaxHeap::siftDown(std::size_t index) {
    while (true) {
        std::size_t left  = 2 * index + 1;
        std::size_t right = left + 1;
        std::size_t best  = index;

        if (left < size_ && higher(data_[left], data_[best]))   best = left;
        if (right < size_ && higher(data_[right], data_[best])) best = right;

        if (best == index) break;           // heap rule satisfied
        std::swap(data_[index], data_[best]);
        index = best;
    }
}

// Double the array size. Items are moved, not copied.
void MaxHeap::grow() {
    std::size_t newCapacity = capacity_ * 2;
    Seed* newData = new Seed[newCapacity];
    for (std::size_t i = 0; i < size_; ++i) {
        newData[i] = std::move(data_[i]);
    }
    delete[] data_;
    data_ = newData;
    capacity_ = newCapacity;
}

void MaxHeap::insert(const Seed& seed) {
    if (size_ == capacity_) grow();
    data_[size_] = seed;
    data_[size_].sequence = nextSequence_++;   // remember insertion order
    ++size_;
    siftUp(size_ - 1);
}

bool MaxHeap::extractMax(Seed& out) {
    if (size_ == 0) return false;

    out = data_[0];                 // the best seed is always at index 0
    --size_;
    if (size_ > 0) {
        data_[0] = std::move(data_[size_]);   // last item goes to the top
    }
    data_[size_] = Seed();          // release the old slot's memory
    if (size_ > 1) {
        siftDown(0);                // restore the heap rule
    }
    return true;
}

bool MaxHeap::peekMax(Seed& out) const {
    if (size_ == 0) return false;
    out = data_[0];
    return true;
}

bool MaxHeap::isEmpty() const { return size_ == 0; }
std::size_t MaxHeap::size() const { return size_; }
std::size_t MaxHeap::capacity() const { return capacity_; }

void MaxHeap::clear() {
    for (std::size_t i = 0; i < capacity_; ++i) {
        data_[i] = Seed();
    }
    size_ = 0;
    nextSequence_ = 0;
}

}  // namespace fuzzguard