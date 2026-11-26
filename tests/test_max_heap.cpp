#include <cstdint>
#include <iostream>
#include "member3/max_heap.h"

using namespace fuzzguard;

static int g_total  = 0;
static int g_failed = 0;

#define CHECK(cond, name)                                  \
    do {                                                   \
        ++g_total;                                         \
        if (cond) {                                        \
            std::cout << "[PASS] " << (name) << "\n";      \
        } else {                                           \
            ++g_failed;                                    \
            std::cout << "[FAIL] " << (name) << "\n";      \
        }                                                  \
    } while (0)

// Build a seed with 'numBytes' zero bytes of data.
static Seed makeSeed(InputId id, std::uint32_t priority, std::size_t numBytes = 1) {
    return Seed(TestInput(id, std::vector<Byte>(numBytes, Byte(0))), priority);
}

int main() {
    Seed out;

    // ---- T1: new heap state ----
    MaxHeap h;
    CHECK(h.isEmpty(),         "T1 new heap is empty");
    CHECK(h.size() == 0,       "T1 size is 0");
    CHECK(h.capacity() == 16,  "T1 default capacity is 16");
    CHECK(!h.extractMax(out),  "T1 extractMax on empty heap fails");
    CHECK(!h.peekMax(out),     "T1 peekMax on empty heap fails");

    // ---- T2: insert and peek ----
    h.insert(makeSeed(1, 5));
    CHECK(h.size() == 1,                          "T2 size is 1 after insert");
    CHECK(h.peekMax(out) && out.input.id == 1,    "T2 peekMax returns id 1");
    CHECK(h.size() == 1,                          "T2 peekMax does not remove");

    // ---- T3: extraction order follows priority ----
    MaxHeap p;
    p.insert(makeSeed(1, 3));
    p.insert(makeSeed(2, 9));
    p.insert(makeSeed(3, 1));
    p.insert(makeSeed(4, 7));
    p.insert(makeSeed(5, 5));
    CHECK(p.peekMax(out) && out.input.id == 2,    "T3 peekMax is the highest priority (id 2)");
    CHECK(p.extractMax(out) && out.input.id == 2, "T3 extract #1 -> id 2 (priority 9)");
    CHECK(p.extractMax(out) && out.input.id == 4, "T3 extract #2 -> id 4 (priority 7)");
    CHECK(p.extractMax(out) && out.input.id == 5, "T3 extract #3 -> id 5 (priority 5)");
    CHECK(p.extractMax(out) && out.input.id == 1, "T3 extract #4 -> id 1 (priority 3)");
    CHECK(p.extractMax(out) && out.input.id == 3, "T3 extract #5 -> id 3 (priority 1)");
    CHECK(p.isEmpty(),                            "T3 heap is empty after 5 extractions");

    // ---- T4: tie-breaking (same priority) ----
    MaxHeap t;
    t.insert(makeSeed(10, 4, 5));   // 5 bytes
    t.insert(makeSeed(11, 4, 2));   // 2 bytes, inserted first among the 2-byte ones
    t.insert(makeSeed(12, 4, 2));   // 2 bytes, inserted second
    t.insert(makeSeed(13, 4, 8));   // 8 bytes
    CHECK(t.extractMax(out) && out.input.id == 11, "T4 smallest input first, earlier insert wins (id 11)");
    CHECK(t.extractMax(out) && out.input.id == 12, "T4 next: same size, inserted later (id 12)");
    CHECK(t.extractMax(out) && out.input.id == 10, "T4 next: 5 bytes (id 10)");
    CHECK(t.extractMax(out) && out.input.id == 13, "T4 last: 8 bytes (id 13)");

    // ---- T5: automatic growth and sorted extraction ----
    MaxHeap big(2);
    for (std::uint32_t i = 0; i < 100; ++i) {
        big.insert(makeSeed(i, (i * 37) % 101));   // 100 distinct priorities
    }
    CHECK(big.size() == 100,   "T5 size is 100 after 100 inserts");
    CHECK(big.capacity() > 2,  "T5 array grew automatically");

    bool firstOk = big.extractMax(out) && out.priority == 100;
    std::uint32_t prev = out.priority;
    bool orderOk = true;
    for (int i = 1; i < 100; ++i) {
        if (!big.extractMax(out) || out.priority > prev) orderOk = false;
        prev = out.priority;
    }
    CHECK(firstOk,         "T5 first extracted priority is 100 (the maximum)");
    CHECK(orderOk,         "T5 all 100 extractions are in non-increasing order");
    CHECK(prev == 0,       "T5 last extracted priority is 0 (the minimum)");
    CHECK(big.isEmpty(),   "T5 heap is empty after 100 extractions");

    // ---- T6: data is preserved ----
    MaxHeap d;
    d.insert(Seed(TestInput(42, std::vector<Byte>{0xAA, 0xBB}), 10));
    CHECK(d.extractMax(out) && out.input.id == 42 && out.priority == 10,
          "T6 id and priority preserved");
    CHECK(out.input.data.size() == 2 && out.input.data[0] == 0xAA && out.input.data[1] == 0xBB,
          "T6 input bytes preserved");

    // ---- T7: mixed insert and extract ----
    MaxHeap m;
    m.insert(makeSeed(1, 5));
    m.insert(makeSeed(2, 8));
    CHECK(m.extractMax(out) && out.input.id == 2, "T7 extract -> id 2 (priority 8)");
    m.insert(makeSeed(3, 6));
    m.insert(makeSeed(4, 9));
    CHECK(m.extractMax(out) && out.input.id == 4, "T7 extract -> id 4 (priority 9)");
    CHECK(m.extractMax(out) && out.input.id == 3, "T7 extract -> id 3 (priority 6)");
    CHECK(m.extractMax(out) && out.input.id == 1, "T7 extract -> id 1 (priority 5)");
    CHECK(m.isEmpty(),                            "T7 heap is empty at the end");

    // ---- T8: clear ----
    h.insert(makeSeed(2, 8));
    h.insert(makeSeed(3, 2));
    h.clear();
    CHECK(h.isEmpty(),   "T8 heap is empty after clear");
    CHECK(h.size() == 0, "T8 size is 0 after clear");
    h.insert(makeSeed(9, 1));
    CHECK(h.peekMax(out) && out.input.id == 9, "T8 heap works after clear");

    std::cout << "\nPassed: " << (g_total - g_failed) << " / " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "SOME TESTS FAILED\n";
    return 1;
}