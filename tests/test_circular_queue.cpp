#include <iostream>
#include "member3/circular_queue.h"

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

static TestInput makeInput(InputId id, Byte b) {
    return TestInput(id, std::vector<Byte>(1, b));
}

int main() {
    TestInput out;

    // ---- T1: new queue state ----
    CircularQueue q(3);
    CHECK(q.isEmpty(),       "T1 new queue is empty");
    CHECK(!q.isFull(),       "T1 new queue is not full");
    CHECK(q.size() == 0,     "T1 size is 0");
    CHECK(q.capacity() == 3, "T1 capacity is 3");

    // ---- T2: operations on an empty queue ----
    CHECK(!q.dequeue(out), "T2 dequeue on empty queue fails");
    CHECK(!q.peek(out),    "T2 peek on empty queue fails");

    // ---- T3: filling the queue ----
    CHECK(q.enqueue(makeInput(1, 0x11)),  "T3 enqueue #1");
    CHECK(q.enqueue(makeInput(2, 0x22)),  "T3 enqueue #2");
    CHECK(q.enqueue(makeInput(3, 0x33)),  "T3 enqueue #3");
    CHECK(q.isFull(),                     "T3 queue is full");
    CHECK(!q.enqueue(makeInput(4, 0x44)), "T3 enqueue on full queue fails");
    CHECK(q.size() == 3,                  "T3 size is 3");

    // ---- T4: peek does not remove ----
    CHECK(q.peek(out) && out.id == 1, "T4 peek returns id 1");
    CHECK(q.size() == 3,              "T4 peek does not remove");

    // ---- T5: FIFO order and data preserved ----
    CHECK(q.dequeue(out) && out.id == 1 && out.data[0] == 0x11, "T5 dequeue -> id 1, data 0x11");
    CHECK(q.dequeue(out) && out.id == 2 && out.data[0] == 0x22, "T5 dequeue -> id 2, data 0x22");
    CHECK(q.dequeue(out) && out.id == 3 && out.data[0] == 0x33, "T5 dequeue -> id 3, data 0x33");
    CHECK(q.isEmpty(), "T5 queue is empty again");

    // ---- T6: wrap-around ----
    CircularQueue w(3);
    CHECK(w.enqueue(makeInput(1, 1)) && w.enqueue(makeInput(2, 2)) && w.enqueue(makeInput(3, 3)),
          "T6 fill queue with ids 1,2,3");
    CHECK(w.dequeue(out) && out.id == 1, "T6 dequeue id 1");
    CHECK(w.dequeue(out) && out.id == 2, "T6 dequeue id 2");
    CHECK(w.enqueue(makeInput(4, 4)) && w.enqueue(makeInput(5, 5)),
          "T6 enqueue ids 4,5 (wrap-around)");
    CHECK(w.isFull(), "T6 queue is full after wrap-around");
    CHECK(w.dequeue(out) && out.id == 3, "T6 dequeue id 3");
    CHECK(w.dequeue(out) && out.id == 4, "T6 dequeue id 4");
    CHECK(w.dequeue(out) && out.id == 5, "T6 dequeue id 5");

    // ---- T7: clear ----
    CHECK(q.enqueue(makeInput(7, 7)) && q.enqueue(makeInput(8, 8)), "T7 enqueue two items");
    q.clear();
    CHECK(q.isEmpty(),   "T7 queue is empty after clear");
    CHECK(q.size() == 0, "T7 size is 0 after clear");
    CHECK(q.enqueue(makeInput(9, 9)) && q.dequeue(out) && out.id == 9,
          "T7 queue works after clear");

    std::cout << "\nPassed: " << (g_total - g_failed) << " / " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "SOME TESTS FAILED\n";
    return 1;
}