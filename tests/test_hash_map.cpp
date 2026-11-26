#include <cstdint>
#include <iostream>
#include "member3/hash_map.h"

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

int main() {
    std::uint32_t v = 0;
    HashMap m;

    // ---- T1: new map state ----
    CHECK(m.isEmpty(),          "T1 new map is empty");
    CHECK(m.size() == 0,        "T1 size is 0");
    CHECK(m.bucketCount() == 16,"T1 default bucket count is 16");
    CHECK(!m.contains(5),       "T1 contains(5) is false");

    // ---- T2: insert and get ----
    CHECK(m.insert(10, 100),       "T2 insert(10,100) returns true (new key)");
    CHECK(m.size() == 1,           "T2 size is 1");
    CHECK(m.contains(10),          "T2 contains(10) is true");
    CHECK(m.get(10, v) && v == 100,"T2 get(10) returns 100");
    CHECK(!m.get(99, v),           "T2 get(99) fails (missing key)");

    // ---- T3: update an existing key ----
    CHECK(!m.insert(10, 200),      "T3 insert(10,200) returns false (not new)");
    CHECK(m.size() == 1,           "T3 size is still 1");
    CHECK(m.get(10, v) && v == 200,"T3 value updated to 200");

    // ---- T4: increment ----
    CHECK(m.increment(7) && m.get(7, v) && v == 1,  "T4 first increment creates key with value 1");
    CHECK(!m.increment(7) && m.get(7, v) && v == 2, "T4 second increment gives value 2");
    CHECK(!m.increment(7) && m.get(7, v) && v == 3, "T4 third increment gives value 3");
    CHECK(m.size() == 2,                            "T4 size is 2");

    // ---- T5: remove ----
    CHECK(m.remove(10),        "T5 remove(10) succeeds");
    CHECK(!m.contains(10),     "T5 key 10 is gone");
    CHECK(m.size() == 1,       "T5 size is 1");
    CHECK(!m.remove(10),       "T5 remove(10) again fails");
    CHECK(!m.remove(12345),    "T5 remove of a never-inserted key fails");

    // ---- T6: heavy collisions (start with only 1 bucket) ----
    HashMap tiny(1);
    bool allInserted = true;
    for (CoverageId k = 0; k < 50; ++k) {
        if (!tiny.insert(k, k * 2)) allInserted = false;
    }
    CHECK(allInserted,         "T6 50 inserts into a 1-bucket map are all new");
    CHECK(tiny.size() == 50,   "T6 size is 50");

    bool valuesOk = true;
    for (CoverageId k = 0; k < 50; ++k) {
        std::uint32_t val = 0;
        if (!tiny.get(k, val) || val != k * 2) valuesOk = false;
    }
    CHECK(valuesOk,            "T6 every key returns its own value");

    bool removedOk = true;
    for (CoverageId k = 0; k < 50; k += 2) {
        if (!tiny.remove(k)) removedOk = false;
    }
    CHECK(removedOk,           "T6 removing all even keys succeeds");

    bool restOk = true;
    for (CoverageId k = 0; k < 50; ++k) {
        std::uint32_t val = 0;
        bool present = tiny.get(k, val);
        if (k % 2 == 0) {
            if (present) restOk = false;
        } else if (!present || val != k * 2) {
            restOk = false;
        }
    }
    CHECK(restOk,              "T6 even keys gone, odd keys intact");
    CHECK(tiny.size() == 25,   "T6 size is 25");

    // ---- T7: automatic growth ----
    HashMap big;
    bool bigOk = true;
    for (CoverageId i = 0; i < 1000; ++i) {
        if (!big.insert(i * 7 + 1, i)) bigOk = false;
    }
    CHECK(bigOk,               "T7 1000 inserts are all new");
    CHECK(big.size() == 1000,  "T7 size is 1000");

    bool lookupOk = true;
    for (CoverageId i = 0; i < 1000; ++i) {
        std::uint32_t val = 0;
        if (!big.get(i * 7 + 1, val) || val != i) lookupOk = false;
    }
    CHECK(lookupOk,                  "T7 all 1000 keys retrievable with correct values");
    CHECK(big.bucketCount() > 16,    "T7 table grew automatically");
    CHECK(big.loadFactor() <= 0.75,  "T7 load factor stays <= 0.75");

    // ---- T8: clear ----
    m.clear();
    CHECK(m.isEmpty(),         "T8 map is empty after clear");
    CHECK(m.size() == 0,       "T8 size is 0 after clear");
    CHECK(!m.contains(7),      "T8 old key 7 is gone after clear");
    CHECK(m.insert(1, 1) && m.get(1, v) && v == 1, "T8 map works after clear");

    std::cout << "\nPassed: " << (g_total - g_failed) << " / " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "SOME TESTS FAILED\n";
    return 1;
}