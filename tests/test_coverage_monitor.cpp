#include <cstdint>
#include <iostream>
#include <vector>
#include "member3/coverage_monitor.h"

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
    CoverageMonitor mon;
    CoverageUpdate u;

    // ---- T1: new monitor state ----
    CHECK(mon.uniqueCount() == 0, "T1 uniqueCount is 0");
    CHECK(mon.totalHits() == 0,   "T1 totalHits is 0");
    CHECK(!mon.hasSeen(1),        "T1 hasSeen(1) is false");
    CHECK(mon.hitCount(1) == 0,   "T1 hitCount(1) is 0");

    // ---- T2: first execution, everything is new ----
    std::vector<CoverageId> run1;
    run1.push_back(1); run1.push_back(2); run1.push_back(3);
    u = mon.recordCoverage(run1);
    CHECK(u.newPoints == 3,       "T2 3 new points");
    CHECK(u.isInteresting(),      "T2 execution is interesting");
    CHECK(mon.uniqueCount() == 3, "T2 uniqueCount is 3");
    CHECK(mon.hasSeen(1) && mon.hasSeen(2) && mon.hasSeen(3), "T2 IDs 1,2,3 are seen");

    // ---- T3: same execution again, nothing new ----
    u = mon.recordCoverage(run1);
    CHECK(u.newPoints == 0,       "T3 0 new points");
    CHECK(!u.isInteresting(),     "T3 execution is NOT interesting");
    CHECK(mon.uniqueCount() == 3, "T3 uniqueCount is still 3");
    CHECK(mon.totalHits() == 6,   "T3 totalHits is 6");
    CHECK(mon.hitCount(1) == 2,   "T3 hitCount(1) is 2");

    // ---- T4: partly new execution ----
    std::vector<CoverageId> run2;
    run2.push_back(2); run2.push_back(3); run2.push_back(4); run2.push_back(5);
    u = mon.recordCoverage(run2);
    CHECK(u.newPoints == 2,       "T4 2 new points (4 and 5)");
    CHECK(mon.uniqueCount() == 5, "T4 uniqueCount is 5");
    CHECK(mon.hitCount(2) == 3,   "T4 hitCount(2) is 3");
    CHECK(mon.hitCount(5) == 1,   "T4 hitCount(5) is 1");
    CHECK(mon.totalHits() == 10,  "T4 totalHits is 10");

    // ---- T5: same ID repeated inside one execution ----
    std::vector<CoverageId> run3;
    run3.push_back(9); run3.push_back(9); run3.push_back(9);
    u = mon.recordCoverage(run3);
    CHECK(u.newPoints == 1,       "T5 only the first 9 is new");
    CHECK(u.hitsInRun == 3,       "T5 hitsInRun is 3");
    CHECK(mon.hitCount(9) == 3,   "T5 hitCount(9) is 3");
    CHECK(mon.uniqueCount() == 6, "T5 uniqueCount is 6");

    // ---- T6: empty coverage list ----
    std::vector<CoverageId> emptyRun;
    u = mon.recordCoverage(emptyRun);
    CHECK(u.newPoints == 0 && u.hitsInRun == 0, "T6 empty list adds nothing");
    CHECK(!u.isInteresting(),                   "T6 empty list is not interesting");
    CHECK(mon.uniqueCount() == 6,               "T6 uniqueCount is still 6");

    // ---- T7: recordResult with a crashing ExecutionResult ----
    ExecutionResult res;
    res.inputId   = 7;
    res.status    = ExecStatus::CRASH;
    res.crashType = CrashType::OUT_OF_BOUNDS_READ;
    res.coverage.push_back(100);
    res.coverage.push_back(101);
    u = mon.recordResult(res);
    CHECK(u.newPoints == 2,                     "T7 crash run: 2 new points");
    CHECK(mon.hasSeen(100) && mon.hasSeen(101), "T7 IDs 100 and 101 are seen");
    CHECK(mon.uniqueCount() == 8,               "T7 uniqueCount is 8");

    // ---- T8: large coverage list ----
    std::vector<CoverageId> many;
    for (CoverageId id = 1; id <= 1000; ++id) {
        many.push_back(id);
    }
    u = mon.recordCoverage(many);
    CHECK(u.newPoints == 992,        "T8 992 new points (8 were already known)");
    CHECK(mon.uniqueCount() == 1000, "T8 uniqueCount is 1000");
    CHECK(mon.hitCount(500) == 1,    "T8 hitCount(500) is 1");

    // ---- T9: reset ----
    mon.reset();
    CHECK(mon.uniqueCount() == 0, "T9 uniqueCount is 0 after reset");
    CHECK(mon.totalHits() == 0,   "T9 totalHits is 0 after reset");
    CHECK(!mon.hasSeen(1),        "T9 hasSeen(1) is false after reset");
    std::vector<CoverageId> one;
    one.push_back(1);
    u = mon.recordCoverage(one);
    CHECK(u.newPoints == 1,       "T9 monitor works after reset");

    std::cout << "\nPassed: " << (g_total - g_failed) << " / " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "SOME TESTS FAILED\n";
    return 1;
}