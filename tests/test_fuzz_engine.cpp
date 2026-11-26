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

// A source that serves a fixed list of inputs and counts feedback calls.
class ScriptedSource : public IInputSource {
public:
    explicit ScriptedSource(const std::vector<TestInput>& inputs)
        : inputs_(inputs), next_(0), reports_(0) {}

    bool hasNext() const override { return next_ < inputs_.size(); }

    TestInput getNext() override {
        if (!hasNext()) return TestInput();
        return inputs_[next_++];
    }

    void reportInteresting(const TestInput&) override { ++reports_; }

    std::size_t reportCount() const { return reports_; }

private:
    std::vector<TestInput> inputs_;
    std::size_t            next_;
    std::size_t            reports_;
};

// 8 inputs. With the mock parser they give:
//   ids 1,2,3 -> OK   ids 5,7 -> REJECTED   ids 4,6,8 -> CRASH
//   12 unique coverage points in total.
static std::vector<TestInput> makeScript() {
    std::vector<TestInput> v;
    v.push_back(TestInput(1, std::vector<Byte>{0xA5, 1, 2, 0x10, 0x20}));  // valid type 1
    v.push_back(TestInput(2, std::vector<Byte>{0xA5, 1, 2, 0x10, 0x20}));  // same again
    v.push_back(TestInput(3, std::vector<Byte>{0xA5, 2, 1, 0x30}));        // valid type 2
    v.push_back(TestInput(4, std::vector<Byte>{0xA5, 2, 5, 0x01}));        // bug 1 (crash)
    v.push_back(TestInput(5, std::vector<Byte>()));                        // empty
    v.push_back(TestInput(6, std::vector<Byte>{0xA5, 3, 0, 0x01}));        // bug 2 (crash)
    v.push_back(TestInput(7, std::vector<Byte>{0x00, 1, 1, 9}));           // bad magic
    v.push_back(TestInput(8, std::vector<Byte>{0xA5, 2, 5, 0x01}));        // bug 1 again
    return v;
}

// Bundles everything one engine run needs.
struct Rig {
    ScriptedSource source;
    MockParser     parser;
    MockResultSink sink;
    FuzzEngine     engine;

    Rig(const std::vector<TestInput>& script, std::size_t queueCapacity, std::size_t maxExecutions)
        : source(script),
          parser(),
          sink(),
          engine(source, parser, sink, EngineConfig(queueCapacity, maxExecutions)) {}
};

int main() {
    // ---- E1: run everything, queue (3) smaller than the script (8) ----
    Rig r1(makeScript(), 3, 0);
    r1.engine.runBlind();
    const FuzzStats& s1 = r1.engine.stats();
    CHECK(s1.totalExecutions() == 8,                 "E1 8 executions");
    CHECK(s1.okCount() == 3,                         "E1 3 OK");
    CHECK(s1.rejectedCount() == 2,                   "E1 2 REJECTED");
    CHECK(s1.crashCount() == 3,                      "E1 3 CRASH");
    CHECK(r1.engine.coverage().uniqueCount() == 12,  "E1 12 unique coverage points");
    CHECK(r1.sink.executionCount() == 8,             "E1 sink received 8 executions");
    CHECK(r1.sink.crashCount() == 3,                 "E1 sink received 3 crash records");
    CHECK(s1.firstCrashExecution() == 4 && s1.lastNewCoverageExecution() == 7,
                                                     "E1 first crash at #4, last new coverage at #7");
    CHECK(r1.source.reportCount() == 0,              "E1 blind mode gives NO feedback to the source");
    CHECK(r1.engine.pendingCount() == 0 && !r1.source.hasNext(),
                                                     "E1 queue is empty and the source is exhausted");
    double t1 = s1.elapsedSeconds();
    double t2 = s1.elapsedSeconds();
    CHECK(t1 == t2,                                  "E1 clock is stopped after the run");

    // ---- E2: FIFO order is preserved ----
    CHECK(r1.sink.crashAt(0).input.id == 4,          "E2 first crash record is input 4");
    CHECK(r1.sink.crashAt(1).input.id == 6,          "E2 second crash record is input 6");
    CHECK(r1.sink.crashAt(2).input.id == 8,          "E2 third crash record is input 8");
    CHECK(r1.sink.lastExecution().inputId == 8,      "E2 last executed input is 8");

    // ---- E3: queue size does not change the result ----
    Rig r2(makeScript(), 1, 0);
    r2.engine.runBlind();
    CHECK(r2.engine.stats().totalExecutions() == 8 && r2.engine.coverage().uniqueCount() == 12,
          "E3 queue capacity 1 gives the same results");

    Rig r3(makeScript(), 100, 0);
    r3.engine.runBlind();
    CHECK(r3.engine.stats().totalExecutions() == 8 && r3.engine.coverage().uniqueCount() == 12,
          "E3 queue capacity 100 gives the same results");

    // ---- E4: execution limit ----
    Rig r4(makeScript(), 3, 5);
    r4.engine.runBlind();
    const FuzzStats& s4 = r4.engine.stats();
    CHECK(s4.totalExecutions() == 5,                 "E4 stops after 5 executions");
    CHECK(r4.engine.coverage().uniqueCount() == 8,   "E4 8 unique points after 5 inputs");
    CHECK(r4.sink.crashCount() == 1,                 "E4 only 1 crash was reached");
    CHECK(s4.lastNewCoverageExecution() == 5,        "E4 last new coverage at #5");
    CHECK(r4.engine.pendingCount() == 2,             "E4 2 inputs are still waiting in the queue");
    CHECK(r4.source.hasNext(),                       "E4 the source still has input 8");

    // ---- E5: empty source ----
    Rig r5(std::vector<TestInput>(), 4, 0);
    r5.engine.runBlind();
    CHECK(r5.engine.stats().totalExecutions() == 0,  "E5 empty source: 0 executions");
    CHECK(r5.engine.coverage().uniqueCount() == 0 && r5.sink.crashCount() == 0,
                                                     "E5 empty source: no coverage, no crashes");

    // ---- E6: with the random mock generator ----
    MockInputGenerator gen(100);
    MockParser         parser6;
    MockResultSink     sink6;
    FuzzEngine         engine6(gen, parser6, sink6, EngineConfig(8, 0));
    engine6.runBlind();
    const FuzzStats& s6 = engine6.stats();
    CHECK(s6.totalExecutions() == 100,               "E6 100 executions");
    CHECK(s6.okCount() + s6.rejectedCount() + s6.crashCount() + s6.timeoutCount() == 100,
                                                     "E6 status counters add up to 100");
    CHECK(sink6.executionCount() == 100,             "E6 sink received 100 executions");
    CHECK(gen.interestingCount() == 0,               "E6 blind mode never reports interesting inputs");
    CHECK(engine6.coverage().uniqueCount() >= 6,     "E6 coverage is still measured (>= 6 points)");

    // ---- E7: report text ----
    std::ostringstream oss;
    r1.engine.printReport(oss);
    std::string text = oss.str();
    CHECK(contains(text, "Total executions     : 8"), "E7 report shows 8 executions");
    CHECK(contains(text, "Unique coverage points: 12"), "E7 report shows 12 unique points");

    std::cout << "\nPassed: " << (g_total - g_failed) << " / " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "SOME TESTS FAILED\n";
    return 1;
}