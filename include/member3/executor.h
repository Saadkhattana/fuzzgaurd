#ifndef FUZZGUARD_MEMBER3_EXECUTOR_H
#define FUZZGUARD_MEMBER3_EXECUTOR_H

#include "common/interfaces.h"
#include "common/types.h"
#include "member3/coverage_monitor.h"
#include "member3/fuzz_stats.h"

namespace fuzzguard {

// Everything we learned from running ONE input.
struct ExecutionReport {
    ExecutionResult result;    // raw result from the parser
    CoverageUpdate  coverage;  // what this run added to the global coverage

    bool isCrash() const { return result.status == ExecStatus::CRASH; }
    bool isInteresting() const { return coverage.isInteresting(); }
};

// Runs one input through the whole pipeline:
//   parser -> coverage monitor -> statistics -> result sink (Member 4).
// The Executor does not own anything: it only keeps references to
// objects that the fuzzing engine creates and owns.
class Executor {
public:
    Executor(ITargetParser& parser, CoverageMonitor& monitor,
             FuzzStats& stats, IResultSink& sink);

    // Copying makes no sense (it holds references).
    Executor(const Executor&) = delete;
    Executor& operator=(const Executor&) = delete;

    // Execute one input.   O(k) average + the parser's own running time,
    // where k = number of coverage IDs the parser reported.
    ExecutionReport run(const TestInput& input);

private:
    ITargetParser&   parser_;
    CoverageMonitor& monitor_;
    FuzzStats&       stats_;
    IResultSink&     sink_;
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_MEMBER3_EXECUTOR_H