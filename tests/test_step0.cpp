#include <iostream>
#include "common/interfaces.h"
#include "common/types.h"

using namespace fuzzguard;

// ---- Throwaway test implementations (NOT the real mocks) ----
class DummySource : public IInputSource {
    int sent_ = 0;
public:
    bool hasNext() const override { return sent_ < 2; }

    TestInput getNext() override {
        ++sent_;
        if (sent_ == 1) return TestInput(1, {0x41, 0x42});
        return TestInput(2, {0xFF});
    }

    void reportInteresting(const TestInput&) override {}
};

class DummyParser : public ITargetParser {
public:
    ExecutionResult execute(const TestInput& input) override {
        ExecutionResult r;
        r.inputId = input.id;
        r.coverage.push_back(1);

        if (input.data.empty()) {
            r.status = ExecStatus::REJECTED;
            return r;
        }
        r.coverage.push_back(2);
        if (input.data[0] == 0xFF) {
            r.coverage.push_back(3);
            r.status    = ExecStatus::CRASH;
            r.crashType = CrashType::OUT_OF_BOUNDS_READ;
        }
        return r;
    }
};

class DummySink : public IResultSink {
public:
    void receiveExecution(const ExecutionResult& r) override {
        std::cout << "[sink] input " << r.inputId
                  << " status=" << toString(r.status)
                  << " coverage=" << r.coverage.size() << "\n";
    }
    void receiveCrash(const CrashRecord& c) override {
        std::cout << "[sink] CRASH input " << c.input.id
                  << " type=" << toString(c.crashType) << "\n";
    }
};

int main() {
    DummySource source;
    DummyParser parser;
    DummySink   sink;

    while (source.hasNext()) {
        TestInput       in = source.getNext();
        ExecutionResult r  = parser.execute(in);
        sink.receiveExecution(r);

        if (r.status == ExecStatus::CRASH) {
            CrashRecord c;
            c.input     = in;
            c.crashType = r.crashType;
            c.coverage  = r.coverage;
            sink.receiveCrash(c);
        }
    }
    std::cout << "Step 0 OK\n";
    return 0;
}