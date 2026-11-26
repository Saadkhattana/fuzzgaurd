#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include "member3/fuzz_stats.h"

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

static bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

int main() {
    FuzzStats s;

    // ---- T1: new stats ----
    CHECK(s.totalExecutions() == 0 && s.okCount() == 0 && s.rejectedCount() == 0 &&
          s.crashCount() == 0 && s.timeoutCount() == 0 && s.interestingCount() == 0 &&
          s.newPointsTotal() == 0,
          "T1 all counters start at 0");
    CHECK(s.lastNewCoverageExecution() == 0 && s.firstCrashExecution() == 0,
          "T1 markers start at 0");
    CHECK(s.elapsedSeconds() == 0.0, "T1 elapsed time is 0 before start");
    CHECK(s.execsPerSecond() == 0.0, "T1 speed is 0 before start");

    // ---- T2: first four executions ----
    s.recordExecution(ExecStatus::OK, 3);
    s.recordExecution(ExecStatus::OK, 0);
    s.recordExecution(ExecStatus::REJECTED, 0);
    s.recordExecution(ExecStatus::CRASH, 2);
    CHECK(s.totalExecutions() == 4,          "T2 totalExecutions is 4");
    CHECK(s.okCount() == 2,                  "T2 okCount is 2");
    CHECK(s.rejectedCount() == 1,            "T2 rejectedCount is 1");
    CHECK(s.crashCount() == 1,               "T2 crashCount is 1");
    CHECK(s.interestingCount() == 2,         "T2 interestingCount is 2");
    CHECK(s.newPointsTotal() == 5,           "T2 newPointsTotal is 5");
    CHECK(s.lastNewCoverageExecution() == 4, "T2 last new coverage at execution 4");
    CHECK(s.firstCrashExecution() == 4,      "T2 first crash at execution 4");

    // ---- T3: two more executions ----
    s.recordExecution(ExecStatus::TIMEOUT, 0);
    s.recordExecution(ExecStatus::CRASH, 0);
    CHECK(s.totalExecutions() == 6,          "T3 totalExecutions is 6");
    CHECK(s.timeoutCount() == 1,             "T3 timeoutCount is 1");
    CHECK(s.crashCount() == 2,               "T3 crashCount is 2");
    CHECK(s.firstCrashExecution() == 4,      "T3 first crash stays at execution 4");
    CHECK(s.lastNewCoverageExecution() == 4, "T3 last new coverage stays at 4");

    // ---- T4: computeRate ----
    CHECK(FuzzStats::computeRate(100, 2.0) == 50.0, "T4 100 execs in 2 s = 50/s");
    CHECK(FuzzStats::computeRate(100, 0.0) == 0.0,  "T4 zero seconds gives 0 (no divide by zero)");
    CHECK(FuzzStats::computeRate(0, 5.0) == 0.0,    "T4 zero execs gives 0");

    // ---- T5: clock ----
    s.start();
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    s.stop();
    double e1 = s.elapsedSeconds();
    double e2 = s.elapsedSeconds();
    double speed = s.execsPerSecond();
    CHECK(e1 >= 0.015,                "T5 elapsed time is at least 0.015 s after a 20 ms sleep");
    CHECK(e1 == e2,                   "T5 clock is frozen after stop()");
    CHECK(speed > 0.0 && speed < 400.0, "T5 speed is positive and realistic");

    // ---- T6: print ----
    std::cout << "\n--- sample report ---\n";
    s.print(std::cout);
    std::cout << "--- end of sample ---\n\n";

    std::ostringstream oss;
    s.print(oss);
    std::string text = oss.str();
    CHECK(contains(text, "Total executions     : 6"),          "T6 report shows 6 executions");
    CHECK(contains(text, "  Crashes            : 2"),          "T6 report shows 2 crashes");
    CHECK(contains(text, "First crash at       : execution #4"), "T6 report shows first crash at #4");
    CHECK(contains(text, "Last new coverage at : execution #4"), "T6 report shows last new coverage at #4");

    FuzzStats fresh;
    std::ostringstream oss2;
    fresh.print(oss2);
    std::string text2 = oss2.str();
    CHECK(contains(text2, "First crash at       : none"),      "T6 fresh report says no crash yet");
    CHECK(contains(text2, "Elapsed time         : 0.000 s"),   "T6 fresh report shows 0.000 s");

    // ---- T7: reset ----
    s.reset();
    CHECK(s.totalExecutions() == 0 && s.okCount() == 0 && s.crashCount() == 0 &&
          s.interestingCount() == 0 && s.newPointsTotal() == 0,
          "T7 counters are 0 after reset");
    CHECK(s.lastNewCoverageExecution() == 0 && s.firstCrashExecution() == 0,
          "T7 markers are 0 after reset");
    CHECK(s.elapsedSeconds() == 0.0, "T7 elapsed time is 0 after reset");
    s.recordExecution(ExecStatus::OK, 1);
    CHECK(s.totalExecutions() == 1 && s.lastNewCoverageExecution() == 1,
          "T7 stats work after reset");

    std::cout << "\nPassed: " << (g_total - g_failed) << " / " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "SOME TESTS FAILED\n";
    return 1;
}