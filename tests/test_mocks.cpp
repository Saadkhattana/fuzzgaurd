#include <initializer_list>
#include <iostream>
#include <vector>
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

static ExecutionResult runBytes(MockParser& p, InputId id, std::vector<Byte> bytes) {
    return p.execute(TestInput(id, bytes));
}

static bool matches(const ExecutionResult& r, ExecStatus status, CrashType crash,
                    const std::vector<CoverageId>& cov) {
    return r.status == status && r.crashType == crash && r.coverage == cov;
}

int main() {
    // =============== MockParser ===============
    MockParser parser;
    ExecutionResult r;

    r = runBytes(parser, 1, {});
    CHECK(matches(r, ExecStatus::REJECTED, CrashType::NONE, makeCov({1, 2})),
          "P1 empty input -> REJECTED, coverage {1,2}");

    r = runBytes(parser, 2, {0x00, 1, 1, 9});
    CHECK(matches(r, ExecStatus::REJECTED, CrashType::NONE, makeCov({1, 4})),
          "P2 bad magic -> REJECTED, coverage {1,4}");

    r = runBytes(parser, 3, {0xA5, 1, 2, 0x10, 0x20});
    CHECK(matches(r, ExecStatus::OK, CrashType::NONE, makeCov({1, 3, 5, 9})),
          "P3 valid type 1 -> OK, coverage {1,3,5,9}");
    CHECK(r.inputId == 3, "P3 result carries the input id");

    r = runBytes(parser, 4, {0xA5, 2, 1, 0x30});
    CHECK(matches(r, ExecStatus::OK, CrashType::NONE, makeCov({1, 3, 6, 9})),
          "P4 valid type 2 -> OK, coverage {1,3,6,9}");

    r = runBytes(parser, 5, {0xA5, 3, 1, 0x40});
    CHECK(matches(r, ExecStatus::OK, CrashType::NONE, makeCov({1, 3, 7, 9})),
          "P5 valid type 3 -> OK, coverage {1,3,7,9}");

    r = runBytes(parser, 6, {0xA5, 9, 0});
    CHECK(matches(r, ExecStatus::REJECTED, CrashType::NONE, makeCov({1, 3, 8})),
          "P6 unknown type -> REJECTED, coverage {1,3,8}");

    r = runBytes(parser, 7, {0xA5, 1, 5, 0x01});
    CHECK(matches(r, ExecStatus::REJECTED, CrashType::NONE, makeCov({1, 3, 5, 10})),
          "P7 type 1, length too big -> REJECTED, coverage {1,3,5,10}");

    r = runBytes(parser, 8, {0xA5, 2, 5, 0x01});
    CHECK(matches(r, ExecStatus::CRASH, CrashType::OUT_OF_BOUNDS_READ, makeCov({1, 3, 6, 10, 11})),
          "P8 type 2, length too big -> CRASH (bug 1)");

    r = runBytes(parser, 9, {0xA5, 1, 0, 0x01});
    CHECK(matches(r, ExecStatus::OK, CrashType::NONE, makeCov({1, 3, 5, 12})),
          "P9 type 1, length too small -> OK, coverage {1,3,5,12}");

    r = runBytes(parser, 10, {0xA5, 3, 0, 0x01});
    CHECK(matches(r, ExecStatus::CRASH, CrashType::INTEGER_OVERFLOW, makeCov({1, 3, 7, 12, 13})),
          "P10 type 3, length 0 with extra byte -> CRASH (bug 2)");

    r = runBytes(parser, 11, {0xA5, 3, 0});
    CHECK(matches(r, ExecStatus::OK, CrashType::NONE, makeCov({1, 3, 7, 9})),
          "P11 type 3, length 0, no payload -> OK");

    CHECK(parser.executionCount() == 11, "P12 parser counted 11 executions");

    // =============== MockInputGenerator ===============
    MockInputGenerator g(10);
    CHECK(g.hasNext() && g.producedCount() == 0, "G1 new generator has inputs, produced 0");

    TestInput a = g.getNext();
    TestInput b = g.getNext();
    TestInput c = g.getNext();
    std::vector<Byte> seed1 = {0xA5, 1, 2, 0x10, 0x20};
    std::vector<Byte> seed2 = {0xA5, 2, 1, 0x30};
    std::vector<Byte> seed3 = {0xA5, 3, 1, 0x40};
    CHECK(a.id == 1 && a.data == seed1, "G2 first input is the handcrafted type 1 seed");
    CHECK(b.id == 2 && b.data == seed2, "G2 second input is the handcrafted type 2 seed");
    CHECK(c.id == 3 && c.data == seed3, "G2 third input is the handcrafted type 3 seed");

    int      produced   = 3;
    bool     idsOk      = true;
    InputId  expectedId = 4;
    while (g.hasNext()) {
        TestInput in = g.getNext();
        if (in.id != expectedId) idsOk = false;
        ++expectedId;
        ++produced;
    }
    CHECK(produced == 10,                          "G3 produced exactly 10 inputs");
    CHECK(!g.hasNext(),                            "G3 hasNext is false after 10 inputs");
    CHECK(idsOk && g.producedCount() == 10,        "G3 ids are 1..10 and producedCount is 10");

    MockInputGenerator longRun(500);
    bool lengthOk = true;
    while (longRun.hasNext()) {
        TestInput in = longRun.getNext();
        if (in.size() < 1 || in.size() > 12) lengthOk = false;
    }
    CHECK(lengthOk, "G4 all 500 inputs have 1 to 12 bytes");

    MockInputGenerator g1(50, 777), g2(50, 777), g3(50, 999);
    bool same = true;
    bool differs = false;
    while (g1.hasNext()) {
        TestInput x = g1.getNext();
        TestInput y = g2.getNext();
        TestInput z = g3.getNext();
        if (x.id != y.id || x.data != y.data) same = false;
        if (x.data != z.data) differs = true;
    }
    CHECK(same,    "G5 same seed gives the same sequence");
    CHECK(differs, "G5 different seed gives a different sequence");

    MockInputGenerator h(5);
    h.reportInteresting(a);
    h.reportInteresting(b);
    CHECK(h.interestingCount() == 2, "G6 reportInteresting calls are counted");

    // =============== MockResultSink ===============
    MockResultSink sink;
    CHECK(sink.executionCount() == 0 && sink.crashCount() == 0, "S1 new sink is empty");

    ExecutionResult e1;
    e1.inputId = 11;
    ExecutionResult e2;
    e2.inputId = 12;
    sink.receiveExecution(e1);
    sink.receiveExecution(e2);
    CHECK(sink.executionCount() == 2,          "S2 two executions counted");
    CHECK(sink.lastExecution().inputId == 12,  "S2 last execution is id 12");

    CrashRecord rec;
    rec.input     = TestInput(12, std::vector<Byte>(1, Byte(0)));
    rec.crashType = CrashType::OUT_OF_BOUNDS_READ;
    sink.receiveCrash(rec);
    CHECK(sink.crashCount() == 1,                                      "S3 crash record stored");
    CHECK(sink.crashAt(0).input.id == 12,                              "S3 crash record keeps the input id");
    CHECK(sink.crashAt(0).crashType == CrashType::OUT_OF_BOUNDS_READ,  "S3 crash record keeps the crash type");

    std::cout << "\nPassed: " << (g_total - g_failed) << " / " << g_total << "\n";
    if (g_failed == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << "SOME TESTS FAILED\n";
    return 1;
}
