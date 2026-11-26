#ifndef FUZZGUARD_MOCKS_MOCK_RESULT_SINK_H
#define FUZZGUARD_MOCKS_MOCK_RESULT_SINK_H

#include <cstddef>
#include <vector>
#include "common/interfaces.h"
#include "common/types.h"

// TEMPORARY stand-in for Member 4's crash analyzer.
// It is NOT part of Member 3's deliverable. Replace it in Step 11.
namespace fuzzguard {

class MockResultSink : public IResultSink {
public:
    MockResultSink() : executions_(0) {}

    void receiveExecution(const ExecutionResult& result) override {
        ++executions_;
        last_ = result;
    }

    void receiveCrash(const CrashRecord& record) override {
        crashes_.push_back(record);
    }

    std::size_t executionCount() const { return executions_; }
    std::size_t crashCount() const { return crashes_.size(); }
    const ExecutionResult& lastExecution() const { return last_; }
    const CrashRecord& crashAt(std::size_t index) const { return crashes_[index]; }

private:
    std::size_t              executions_;
    ExecutionResult          last_;
    std::vector<CrashRecord> crashes_;
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_MOCKS_MOCK_RESULT_SINK_H