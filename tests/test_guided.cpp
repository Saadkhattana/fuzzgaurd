#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "member3/fuzz_engine.h"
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

// A source with a fixed list of fresh inputs and a predictable mutate():
//   COPY           -> the mutant is an exact copy of the seed (new id)
//   DROP_LAST_BYTE -> the mutant is the seed without its last byte (new id)
// Mutant ids are 101, 102, 103, ...
class GuidedSource : public IInputSource {
public:
    enum Mode { COPY, DROP_LAST_BYTE };

    GuidedSource(const std::vector<TestInput>& inputs, Mode mode)
        : inputs_(inputs), mode_(mode), next_(0), reports_(0) {}

    bool hasNext() const override { return next_ < inputs_.size(); }

    TestInput getNext() override {
        if (!hasNext()) return TestInput();
        return inputs_[next_++];
    }

    void reportInteresting(const TestInput&) override { ++reports_; }

    TestInput mutate(const TestInput& seed) override {
        mutatedFrom_.push_back(seed.id);
        TestInput out(static_cast<InputId>(100 + mutatedFrom_.size()), seed.data);
        if (mode_ == DROP_LAST_BYTE && !out.data.empty()) {
            out.data.pop_back();
        }
        return out;
    }

    std::size_t reportCount() const { return reports_; }
    std::size_t mutationCount() const { return mutatedFrom_.size(); }
    const std::vector<InputId>& mutatedFrom() const { return mutatedFrom_; }

private:
    std::vector<TestInput> inputs_;
    Mode                   mode_;
    std::size_t            next_;
    std::size_t            reports_;
    std::vector<InputId>   mutatedFrom_;
};

// Bundles everything one guided run needs.
struct GRig {
    GuidedSource   source;
    MockParser     parser;
    MockResultSink sink;
    FuzzEngine     engine;

    GRig(const std::vector<TestInput>& script, GuidedSource::Mode mode,
         std::size_t queueCapacity, std::size_t maxExecutions, std::size_t mutationsPerSeed)
        : source(script, mode),
          parser(),
          sink(),
          engine(source, parser, sink,
                 EngineConfig(queueCapacity, maxExecutions, mutationsPerSeed)) {}
};

// One valid type-2 packet: OK, 4 coverage points {1,3,6,9}.
static std::vector<TestInput> scriptOneSeed() {
    std::vector<TestInput> v;
    v.push_back(TestInput(1, std::vector<Byte>{0xA5, 2, 1, 0x30}));
    return v;
}

// P: valid type 1 (4 new points). Q: valid type 2 (1 new point after P).
static std::vector<TestInput> scriptTwoSeeds() {
    std::vector<TestInput> v;
    v.push_back(TestInput(1, std::vector<Byte>{0xA5, 1, 2, 0x10, 0x20}));  // P (5 bytes)
    v.push_back(TestInput(2, std::vector<Byte>{0xA5, 2, 1, 0x30}));        // Q (4 bytes)
    return v;
}

int main() {
    // =============== MockInputGenerator::mutate ===============
    MockInputGenerator gen(10);
    TestInput a  = gen.getNext();
    TestInput m1 = gen.mutate(a);
    TestInput m2 = gen.mutate(a);
    TestInput n  = gen.getNext();
    CHECK(m1.id != a.id && m2.id != a.id && m1.id != m2.id &&
          n.id != a.id && n.id != m1.id && n.id != m2.id,
          "M1 mutants and fresh inputs all get different ids");
    CHECK(gen.mutationCount() == 2, "M2 mutationCount counts the calls");

    TestInput seedIn(7, std::vector<Byte>{0xA5, 2, 1, 0x30});
    MockInputGenerator gm(1);
    int  differs = 0;
    bool sizeOk  = true;
    for (int i = 0; i < 200; ++i) {
        TestInput m = gm.mutate(seedIn);
        if (m.data != seedIn.data) ++differs;
        if (m.size() < 3 || m.size() > 5) sizeOk = false;
    }
    CHECK(differs >= 150, "M3 at least 150 of 200 mutants differ from the seed");
    CHECK(sizeOk,         "M4 mutants of a 4-byte seed have 3 to 5 bytes");

    MockInputGenerator ma(1, 555), mb(1, 555);
    bool detOk = true;
    for (int i = 0; i < 20; ++i) {
        TestInput x = ma.mutate(seedIn);
        TestInput y = mb.mutate(seedIn);
        if (x.id != y.id || x.data != y.data) detOk = false;
    }
    CHECK(detOk, "M5 same generator seed gives the same mutants");

    MockInputGenerator me(1);
    TestInput fromEmpty = me.mutate(TestInput());
    CHECK(fromEmpty.size() == 1, "M6 mutating an empty seed inserts one byte");

    // =============== runGuided needs a budget ===============
    GRig g1(scriptOneSeed(), GuidedSource::COPY, 4, 0, 2);
    bool ran1 = g1.engine.runGuided();
    CHECK(!ran1,                                  "G1 runGuided returns false when maxExecutions is 0");
    CHECK(g1.engine.stats().totalExecutions() == 0, "G1 nothing was executed");

    // =============== One seed, mutants that crash ===============
    // capacity 4, 10 executions, 3 mutants per seed
    GRig g2(scriptOneSeed(), GuidedSource::DROP_LAST_BYTE, 4, 10, 3);
    bool ran2 = g2.engine.runGuided();
    const FuzzStats& s2 = g2.engine.stats();
    CHECK(ran2,                                        "G2 runGuided returns true");
    CHECK(s2.totalExecutions() == 10,                  "G2 10 executions");
    CHECK(s2.okCount() == 1 && s2.crashCount() == 9 && s2.rejectedCount() == 0,
                                                       "G2 1 OK (the seed) and 9 CRASH (the mutants)");
    CHECK(g2.engine.coverage().uniqueCount() == 6,     "G2 6 unique coverage points");
    CHECK(s2.interestingCount() == 2 && s2.newPointsTotal() == 6,
                                                       "G2 2 interesting inputs, 6 new points in total");
    CHECK(s2.firstCrashExecution() == 2 && s2.lastNewCoverageExecution() == 2,
                                                       "G2 first crash and last new coverage at execution 2");
    CHECK(g2.engine.seedCount() == 1,                  "G2 only the valid input is a seed (crashes are not)");
    CHECK(g2.engine.mutationsRequested() == 12 && g2.source.mutationCount() == 12,
                                                       "G2 12 mutants were requested");
    CHECK(g2.source.reportCount() == 2,                "G2 source was told about 2 interesting inputs");
    CHECK(g2.sink.crashCount() == 9,                   "G2 sink received 9 crash records");
    CHECK(g2.engine.pendingCount() == 3,               "G2 3 mutants are still waiting in the queue");
    CHECK(g2.sink.crashAt(0).input.id == 101,          "G2 first crash came from mutant 101");
    Seed top;
    bool hasTop = g2.engine.scheduler().peekMax(top);
    CHECK(hasTop && top.input.id == 1 && top.timesChosen == 10 &&
          top.priority == 4 * FuzzEngine::kScoreScale / 11,
          "G2 seed was chosen 10 times; priority decayed to 4096/11");

    // =============== Two seeds: priority order and fairness ===============
    // capacity 4, 5 executions, 2 mutants per seed, mutants are plain copies
    GRig g3(scriptTwoSeeds(), GuidedSource::COPY, 4, 5, 2);
    g3.engine.runGuided();
    std::vector<InputId> expectedLog = {1, 1, 1, 1, 2, 1};
    CHECK(g3.engine.stats().totalExecutions() == 5,   "G3 5 executions");
    CHECK(g3.source.mutatedFrom() == expectedLog,     "G3 seeds were mutated in the order 1,1,1,1,2,1");
    CHECK(g3.engine.seedCount() == 2,                 "G3 two seeds in the scheduler");
    CHECK(g3.engine.mutationsRequested() == 6,        "G3 6 mutants were requested");
    Seed top3;
    bool hasTop3 = g3.engine.scheduler().peekMax(top3);
    CHECK(hasTop3 && top3.input.id == 1 && top3.priority == 819,
                                                      "G3 best seed is input 1 with priority 4096/5 = 819");
    CHECK(g3.source.reportCount() == 2,               "G3 copies are not interesting: only 2 reports");
    CHECK(g3.engine.pendingCount() == 3,              "G3 3 mutants are still waiting in the queue");

    // =============== Empty source ===============
    GRig g4(std::vector<TestInput>(), GuidedSource::COPY, 4, 10, 2);
    bool ran4 = g4.engine.runGuided();
    CHECK(ran4,                                       "G4 runGuided returns true on an empty source");
    CHECK(g4.engine.stats().totalExecutions() == 0,   "G4 nothing to run: 0 executions");

    // =============== Real mocks end to end ===============
    MockInputGenerator gen5(500);
    MockParser         parser5;
    MockResultSink     sink5;
    FuzzEngine         engine5(gen5, parser5, sink5, EngineConfig(16, 500, 4));
    bool ran5 = engine5.runGuided();
    const FuzzStats& s5 = engine5.stats();
    CHECK(ran5 && s5.totalExecutions() == 500,        "G5 500 executions");
    CHECK(s5.okCount() + s5.rejectedCount() + s5.crashCount() + s5.timeoutCount() == 500,
                                                      "G5 status counters add up to 500");
    CHECK(sink5.executionCount() == 500,              "G5 sink received 500 executions");
    CHECK(gen5.interestingCount() == s5.interestingCount(),
                                                      "G5 generator was told about every interesting input");
    CHECK(engine5.coverage().uniqueCount() >= 6 && engine5.coverage().uniqueCount() <= 13,
                                                      "G5 unique coverage is between 6 and 13");
    CHECK(engine5.seedCount() >= 3,                   "G5 at least the 3 valid seeds are in the scheduler");
    CHECK(engine5.mutationsRequested() > 0 && engine5.mutationsRequested() == gen5.mutationCount(),
                                                      "G5 mutants were requested and counted correctly");
    CHECK(sink5.crashCount() >= 1 && sink5.crashCount() == s5.crashCount(),
                                                      "G5 guided mode found at least one crash");

    // =============== Report text ===============
    std::ostringstream oss;
    g2.engine.printReport(oss);
    std::string text = oss.str();
    CHECK(contains(text, "Seeds in scheduler    : 1"),   "G6 report shows 1 seed");
    CHECK(contains(text, "Mutations requested   : 12"),  "G6 report shows 12 mutations");

    std::cout << "\nPassed: " << (g_total - g_failed) << " / " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "SOME TESTS FAILED\n";
    return 1;
}