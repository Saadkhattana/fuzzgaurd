#ifndef FUZZGUARD_MEMBER3_MAX_HEAP_H
#define FUZZGUARD_MEMBER3_MAX_HEAP_H

#include <cstddef>
#include <cstdint>
#include "common/types.h"

namespace fuzzguard {

// A seed = an interesting input plus its scheduling priority.
struct Seed {
    TestInput     input;
    std::uint32_t priority;     // current score: higher = more promising (used by the heap)
    std::uint64_t sequence;     // insertion order (set by the heap itself)
    std::uint32_t baseScore;    // score when the seed was first found
    std::uint32_t timesChosen;  // how many times the scheduler picked this seed

    Seed() : priority(0), sequence(0), baseScore(0), timesChosen(0) {}
    Seed(const TestInput& in, std::uint32_t p)
        : input(in), priority(p), sequence(0), baseScore(p), timesChosen(0) {}
};

// Max-heap of Seeds, implemented manually on a dynamic array.
// Order: higher priority first; if equal, smaller input first;
// if still equal, the one inserted earlier comes first.
class MaxHeap {
public:
    explicit MaxHeap(std::size_t initialCapacity = 16);
    ~MaxHeap();

    // Copying is disabled: two heaps must never own the same array.
    MaxHeap(const MaxHeap&) = delete;
    MaxHeap& operator=(const MaxHeap&) = delete;

    // Add a seed (the array grows automatically).       O(log n) amortized
    void insert(const Seed& seed);

    // Remove the best seed into 'out'. False if empty.  O(log n)
    bool extractMax(Seed& out);

    // Copy the best seed into 'out' without removing.   O(1)
    bool peekMax(Seed& out) const;

    bool        isEmpty() const;    // O(1)
    std::size_t size() const;       // O(1)
    std::size_t capacity() const;   // O(1)

    // Remove everything.                                O(capacity)
    void clear();

private:
    Seed*         data_;           // the heap array
    std::size_t   capacity_;       // allocated slots
    std::size_t   size_;           // used slots
    std::uint64_t nextSequence_;   // counter for insertion order

    // True if 'a' must come out before 'b'.
    static bool higher(const Seed& a, const Seed& b);

    void siftUp(std::size_t index);
    void siftDown(std::size_t index);
    void grow();   // double the capacity
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_MEMBER3_MAX_HEAP_H