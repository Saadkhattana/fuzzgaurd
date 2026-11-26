#include <iostream>
#include <vector>
#include "member3/executor.h"
#include "mocks/mock_input_generator.h"
#include "mocks/mock_parser.h"
#include "mocks/mock_result_sink.h"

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

static std::vector<CoverageId> makeCov(std::initializer_list<CoverageId> ids) {
    return std::vector<CoverageId>(ids);
}

int main() {
    MockParser      parser;
    CoverageMonitor monitor;
    FuzzStats       stats;
    MockResultSink  sink;
    Executor        executor(parser, monitor, stats, sink);

    TestInput inA (1, std::vector<Byte>{0xA5, 1, 2, 0x10, 0x20});  // valid type 1
    TestInput inA2(2, inA.data);                                   // same bytes, new id
    TestInput inC (3, std::vector<Byte>{0xA5, 2, 1, 0x30});        // valid type 2
    TestInput inD (4, std::vector<Byte>{0xA5, 2, 5, 0x01});        // bug 1 (crash)
    TestInput inE (5, std::vector<Byte>());                        // empty input
    TestInput inF (6, std::vector<Byte>{0xA5, 3, 0, 0x01});        // bug 2 (crash)

    std::vector<CoverageId> covD = makeCov({1, 3, 6, 10, 11});

    // ---- T1: first valid input ----
    ExecutionReport rep = executor.run(inA);
    CHECK(rep.result.status == ExecStatus::OK,              "T1 status is OK");
    CHECK(rep.coverage.newPoints == 4,                      "T1 4 new coverage points");
    CHECK(rep.isInteresting(),                              "T1 report is interesting");
    CHECK(rep.result.inputId == 1,                          "T1 result carries the input id");
    CHECK(monitor.uniqueCount() == 4,                       "T1 monitor knows 4 points");
    CHECK(stats.totalExecutions() == 1,                     "T1 stats counted 1 execution");
    CHECK(sink.executionCount() == 1 && sink.crashCount() == 0,
                                                            "T1 sink got 1 execution, 0 crashes");

    // ---- T2: same bytes again ----
    rep = executor.run(inA2);
    CHECK(rep.coverage.newPoints == 0,                      "T2 0 new points");
    CHECK(!rep.isInteresting(),                             "T2 report is NOT interesting");
    CHECK(stats.totalExecutions() == 2,                     "T2 stats counted 2 executions");
    CHECK(stats.interestingCount() == 1,                    "T2 only 1 interesting input so far");
    CHECK(sink.executionCount() == 2,                       "T2 sink got 2 executions");

    // ---- T3: valid type 2 ----
    rep = executor.run(inC);
    CHECK(rep.coverage.newPoints == 1,                      "T3 1 new point (branch 6)");
    CHECK(monitor.uniqueCount() == 5,                       "T3 monitor knows 5 points");
    CHECK(stats.okCount() == 3,                             "T3 stats okCount is 3");

    // ---- T4: first crash ----
    rep = executor.run(inD);
    CHECK(rep.result.status == ExecStatus::CRASH,           "T4 status is CRASH");
    CHECK(rep.isCrash(),                                    "T4 report says crash");
    CHECK(rep.coverage.newPoints == 2,                      "T4 crash path found 2 new points");
    CHECK(sink.crashCount() == 1,                           "T4 sink received 1 crash record");
    CHECK(sink.crashAt(0).input.id == 4 && sink.crashAt(0).input.data == inD.data,
                                                            "T4 crash record holds the crashing input");
    CHECK(sink.crashAt(0).crashType == CrashType::OUT_OF_BOUNDS_READ,
                                                            "T4 crash record has the right crash type");
    CHECK(sink.crashAt(0).coverage == covD,                 "T4 crash record has the coverage path");
    CHECK(stats.crashCount() == 1 && stats.firstCrashExecution() == 4,
                                                            "T4 stats: 1 crash, first at execution 4");

    // ---- T5: rejected input ----
    rep = executor.run(inE);
    CHECK(rep.result.status == ExecStatus::REJECTED,        "T5 status is REJECTED");
    CHECK(rep.coverage.newPoints == 1,                      "T5 1 new point (branch 2)");
    CHECK(stats.rejectedCount() == 1,                       "T5 stats rejectedCount is 1");
    CHECK(sink.crashCount() == 1,                           "T5 no extra crash record");

    // ---- T6: second crash ----
    rep = executor.run(inF);
    CHECK(sink.crashCount() == 2,                           "T6 sink has 2 crash records");
    CHECK(sink.crashAt(1).crashType == CrashType::INTEGER_OVERFLOW,
                                                            "T6 second crash is INTEGER_OVERFLOW");
    CHECK(monitor.uniqueCount() == 11,                      "T6 monitor knows 11 points");
    CHECK(stats.totalExecutions() == 6,                     "T6 stats counted 6 executions");
    CHECK(stats.crashCount() == 2,                          "T6 stats crashCount is 2");
    CHECK(stats.lastNewCoverageExecution() == 6,            "T6 last new coverage at execution 6");

    // ---- T7: full loop with the mock generator ----
    MockInputGenerator gen(200);
    MockParser         p2;
    CoverageMonitor    m2;
    FuzzStats          s2;
    MockResultSink     k2;
    Executor           ex2(p2, m2, s2, k2);

    s2.start();
    while (gen.hasNext()) {
        TestInput in = gen.getNext();
        ExecutionReport r2 = ex2.run(in);
        if (r2.isInteresting()) {
            gen.reportInteresting(in);
        }
    }
    s2.stop();

    CHECK(s2.totalExecutions() == 200,  "T7 200 executions counted");
    CHECK(k2.executionCount() == 200,   "T7 sink received 200 executions");
    CHECK(s2.okCount() + s2.rejectedCount() + s2.crashCount() + s2.timeoutCount() == 200,
                                        "T7 status counters add up to 200");
    CHECK(m2.uniqueCount() >= 6 && m2.uniqueCount() <= 13,
                                        "T7 unique coverage is between 6 and 13");
    CHECK(gen.interestingCount() == s2.interestingCount() && gen.interestingCount() >= 3,
                                        "T7 generator was told about every interesting input");
    CHECK(k2.crashCount() == s2.crashCount(),
                                        "T7 sink crash records equal stats crash count");
    CHECK(s2.newPointsTotal() == m2.uniqueCount(),
                                        "T7 total new points equals unique coverage");

    std::cout << "\nPassed: " << (g_total - g_failed) << " / " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "SOME TESTS FAILED\n";
    return 1;
}