#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "member3/comparison.h"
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

static bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

static bool near(double a, double b) {
    return std::fabs(a - b) < 1e-9;
}

static std::vector<CoverageId> makeCov(std::initializer_list<CoverageId> ids) {
    return std::vector<CoverageId>(ids);
}

static ExecutionResult runBytes(MockParser& p, std::vector<Byte> bytes) {
    return p.execute(TestInput(1, bytes));
}

static bool matches(const ExecutionResult& r, ExecStatus status, CrashType crash,
                    const std::vector<CoverageId>& cov) {
    return r.status == status && r.crashType == crash && r.coverage == cov;
}

// Build a RunSummary by hand (no fuzzing).
static RunSummary makeSummary(FuzzMode mode, std::uint64_t executions, std::size_t unique,
                              std::uint64_t interesting, std::uint64_t crashes,
                              std::uint64_t firstCrash) {
    RunSummary s;
    s.mode                = mode;
    s.executions          = executions;
    s.uniqueCoverage      = unique;
    s.interestingCount    = interesting;
    s.crashCount          = crashes;
    s.firstCrashExecution = firstCrash;
    return s;
}

static std::uint32_t trialSeed(int trial) {
    return static_cast<std::uint32_t>(1000 + trial * 7919);
}

static RunSummary runMock(FuzzMode mode, std::size_t budget, std::uint32_t seed, bool deep) {
    MockInputGenerator source(budget, seed);
    MockParser         parser(deep);
    MockResultSink     sink;
    return runExperiment(mode, source, parser, sink, EngineConfig(16, budget, 4));
}

int main() {
    // =============== D: the deep stages of the mock parser ===============
    MockParser shallow(false);
    MockParser deep(true);
    ExecutionResult r;

    r = runBytes(shallow, {0xA5, 1, 2, 0x7F, 0x80});
    CHECK(matches(r, ExecStatus::OK, CrashType::NONE, makeCov({1, 3, 5, 9})),
          "D1 shallow parser ignores the deep stage");

    r = runBytes(deep, {0xA5, 1, 2, 0x7F, 0x80});
    CHECK(matches(r, ExecStatus::CRASH, CrashType::OUT_OF_BOUNDS_WRITE, makeCov({1, 3, 5, 9, 14, 15})),
          "D2 deep parser: 0x7F 0x80 triggers bug 3");

    r = runBytes(deep, {0xA5, 1, 2, 0x7F, 0x00});
    CHECK(matches(r, ExecStatus::OK, CrashType::NONE, makeCov({1, 3, 5, 9, 14})),
          "D3 deep parser: only 0x7F reaches branch 14");

    r = runBytes(deep, {0xA5, 1, 2, 0x10, 0x20});
    CHECK(matches(r, ExecStatus::OK, CrashType::NONE, makeCov({1, 3, 5, 9})),
          "D4 deep parser: normal packet is unchanged");

    r = runBytes(deep, {0xA5, 1, 3, 0x7F, 0x80, 0x00});
    CHECK(matches(r, ExecStatus::OK, CrashType::NONE, makeCov({1, 3, 5, 9})),
          "D5 deep stage needs exactly 2 payload bytes");

    r = runBytes(deep, {0xA5, 2, 2, 0x7F, 0x80});
    CHECK(matches(r, ExecStatus::OK, CrashType::NONE, makeCov({1, 3, 6, 9})),
          "D6 deep stage only exists for type 1");

    // =============== R: runExperiment ===============
    RunSummary blind100 = runMock(FuzzMode::BLIND, 100, 12345, false);
    CHECK(blind100.mode == FuzzMode::BLIND && blind100.executions == 100,
          "R1 blind run: mode BLIND, 100 executions");
    CHECK(blind100.okCount + blind100.rejectedCount + blind100.crashCount + blind100.timeoutCount == 100,
          "R1 blind run: status counters add up to 100");
    CHECK(blind100.seeds == 0 && blind100.mutations == 0,
          "R1 blind run: no seeds and no mutations");
    CHECK(blind100.uniqueCoverage >= 6,
          "R1 blind run: the 3 valid inputs give at least 6 points");

    RunSummary guided100 = runMock(FuzzMode::GUIDED, 100, 12345, false);
    CHECK(guided100.mode == FuzzMode::GUIDED && guided100.executions == 100,
          "R2 guided run: mode GUIDED, 100 executions");
    CHECK(guided100.mutations > 0 && guided100.seeds >= 3,
          "R2 guided run: mutants requested and at least 3 seeds");

    RunSummary g1 = runMock(FuzzMode::GUIDED, 300, 777, false);
    RunSummary g2 = runMock(FuzzMode::GUIDED, 300, 777, false);
    CHECK(g1.executions == g2.executions && g1.uniqueCoverage == g2.uniqueCoverage &&
          g1.crashCount == g2.crashCount && g1.interestingCount == g2.interestingCount &&
          g1.firstCrashExecution == g2.firstCrashExecution &&
          g1.lastNewCoverageExecution == g2.lastNewCoverageExecution &&
          g1.seeds == g2.seeds && g1.mutations == g2.mutations,
          "R3 same seed and budget give exactly the same result");

    {
        MockInputGenerator source(100, 12345);
        MockParser         parser;
        MockResultSink     sink;
        RunSummary noBudget = runExperiment(FuzzMode::GUIDED, source, parser, sink, EngineConfig(16, 0, 4));
        CHECK(noBudget.executions == 0, "R4 guided mode without a budget runs nothing");
    }

    RunSummary deepBlind  = runMock(FuzzMode::BLIND,  2000, 12345, true);
    RunSummary deepGuided = runMock(FuzzMode::GUIDED, 2000, 12345, true);
    CHECK(deepBlind.uniqueCoverage < 15,   "R5 blind mode never gets through the deep stage");
    CHECK(deepGuided.uniqueCoverage == 15, "R5 guided mode reaches all 15 points");

    SummaryAverager trialsBlind;
    SummaryAverager trialsGuided;
    for (int t = 0; t < 10; ++t) {
        trialsBlind.add(runMock(FuzzMode::BLIND,  2000, trialSeed(t), true));
        trialsGuided.add(runMock(FuzzMode::GUIDED, 2000, trialSeed(t), true));
    }
    CHECK(trialsBlind.runs() == 10 && trialsGuided.runs() == 10,
          "R6 10 runs were collected for each mode");
    CHECK(trialsGuided.avgUniqueCoverage() > trialsBlind.avgUniqueCoverage(),
          "R6 on average guided mode reaches more coverage than blind mode");

    // =============== A: SummaryAverager ===============
    RunSummary s1 = makeSummary(FuzzMode::BLIND, 100, 10, 4, 5, 20);
    RunSummary s2 = makeSummary(FuzzMode::BLIND, 100, 14, 6, 0, 0);
    RunSummary s3 = makeSummary(FuzzMode::BLIND, 100, 15, 8, 3, 40);

    SummaryAverager avg(15);
    avg.add(s1);
    avg.add(s2);
    avg.add(s3);
    CHECK(avg.runs() == 3,                              "A1 3 runs were added");
    CHECK(near(avg.avgUniqueCoverage(), 13.0),          "A2 average unique coverage is 13");
    CHECK(near(avg.avgCrashes(), 8.0 / 3.0),            "A3 average crashes is 8/3");
    CHECK(near(avg.avgInteresting(), 6.0),              "A4 average interesting inputs is 6");
    CHECK(avg.runsWithCrash() == 2,                     "A5 2 runs found a crash");
    CHECK(near(avg.avgFirstCrashExecution(), 30.0),     "A6 average first crash is 30 (only crashed runs count)");
    CHECK(avg.runsAtFullCoverage() == 1 && avg.fullCoverageTarget() == 15,
                                                        "A7 1 run reached all 15 points");

    SummaryAverager empty(15);
    CHECK(empty.runs() == 0 && near(empty.avgUniqueCoverage(), 0.0) &&
          near(empty.avgCrashes(), 0.0) && empty.runsWithCrash() == 0 &&
          near(empty.avgFirstCrashExecution(), 0.0),
          "A8 an empty averager returns zeros (no divide by zero)");

    SummaryAverager noTarget;
    noTarget.add(s3);
    CHECK(noTarget.runsAtFullCoverage() == 0,           "A9 without a full-coverage target nothing is counted");

    // =============== P: printing ===============
    RunSummary pb;
    pb.mode = FuzzMode::BLIND;
    pb.executions = 500;
    pb.uniqueCoverage = 13;
    pb.interestingCount = 9;
    pb.crashCount = 40;
    pb.firstCrashExecution = 0;
    pb.lastNewCoverageExecution = 300;
    pb.elapsedSeconds = 0.5;
    pb.execsPerSecond = 1000.0;

    RunSummary pg;
    pg.mode = FuzzMode::GUIDED;
    pg.executions = 500;
    pg.uniqueCoverage = 15;
    pg.interestingCount = 11;
    pg.crashCount = 60;
    pg.firstCrashExecution = 12;
    pg.lastNewCoverageExecution = 450;
    pg.seeds = 8;
    pg.mutations = 499;
    pg.elapsedSeconds = 0.25;
    pg.execsPerSecond = 2000.0;

    std::ostringstream oss;
    printComparison(oss, pb, pg);
    std::string text = oss.str();
    CHECK(contains(text, "BLIND vs GUIDED"),          "P1 table has a title");
    CHECK(contains(text, "13        15\n"),           "P2 unique coverage row shows 13 and 15");
    CHECK(contains(text, "none        12\n"),         "P3 a missing crash is printed as none");
    CHECK(contains(text, "0.500     0.250\n"),        "P4 elapsed time is printed with 3 decimals");

    oss.str("");
    oss << 0.5;
    CHECK(oss.str() == "0.5",                         "P5 the stream format is restored after printing");

    SummaryAverager pab(15);
    SummaryAverager pag(15);
    pab.add(makeSummary(FuzzMode::BLIND,  100, 13, 9, 5, 20));
    pab.add(makeSummary(FuzzMode::BLIND,  100, 13, 9, 0, 0));
    pag.add(makeSummary(FuzzMode::GUIDED, 100, 15, 11, 7, 10));
    pag.add(makeSummary(FuzzMode::GUIDED, 100, 15, 12, 9, 14));

    std::ostringstream oss2;
    printAverages(oss2, pab, pag);
    std::string text2 = oss2.str();
    CHECK(contains(text2, "AVERAGES OVER 2 RUNS"),    "P6 averages table shows the number of runs");
    CHECK(contains(text2, "1 / 2     2 / 2\n"),       "P7 runs that found a crash: 1 / 2 and 2 / 2");
    CHECK(contains(text2, "0 / 2     2 / 2\n"),       "P8 runs with all 15 points: 0 / 2 and 2 / 2");

    std::cout << "\nPassed: " << (g_total - g_failed) << " / " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "SOME TESTS FAILED\n";
    return 1;
}