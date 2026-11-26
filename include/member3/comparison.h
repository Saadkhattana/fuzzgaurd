#ifndef FUZZGUARD_MEMBER3_COMPARISON_H
#define FUZZGUARD_MEMBER3_COMPARISON_H

#include <cstddef>
#include <cstdint>
#include <ostream>
#include "common/interfaces.h"
#include "member3/fuzz_engine.h"

namespace fuzzguard {

enum class FuzzMode { BLIND, GUIDED };

const char* toString(FuzzMode mode);

// The numbers of ONE fuzzing run, copied out of the engine.
struct RunSummary {
    FuzzMode      mode;
    std::uint64_t executions;
    std::uint64_t okCount;
    std::uint64_t rejectedCount;
    std::uint64_t crashCount;
    std::uint64_t timeoutCount;
    std::uint64_t interestingCount;
    std::size_t   uniqueCoverage;           // different branches reached
    std::uint64_t firstCrashExecution;      // 0 = no crash found
    std::uint64_t lastNewCoverageExecution; // 0 = nothing found
    std::size_t   seeds;                    // seeds in the scheduler (guided only)
    std::uint64_t mutations;                // mutants requested (guided only)
    double        elapsedSeconds;
    double        execsPerSecond;

    RunSummary();
};

// Run ONE experiment with a fresh engine and return its summary.
// The caller creates the source, parser and sink (mocks now, the real
// modules of Members 1, 2 and 4 in Step 11).
RunSummary runExperiment(FuzzMode mode, IInputSource& source, ITargetParser& parser,
                         IResultSink& sink, const EngineConfig& config);

// Collects many RunSummary objects and gives averages.
// fullCoverage = number of branches that means "everything was reached"
// (0 = not used).
class SummaryAverager {
public:
    explicit SummaryAverager(std::size_t fullCoverage = 0);

    void add(const RunSummary& run);                    // O(1)

    std::size_t runs() const;
    double      avgUniqueCoverage() const;
    double      avgCrashes() const;
    double      avgInteresting() const;
    std::size_t runsWithCrash() const;                  // runs that found at least one crash
    double      avgFirstCrashExecution() const;         // only over runs that found a crash, else 0
    std::size_t runsAtFullCoverage() const;             // runs with uniqueCoverage >= fullCoverage
    std::size_t fullCoverageTarget() const;

private:
    std::size_t   fullCoverage_;
    std::size_t   runs_;
    double        sumUnique_;
    double        sumCrashes_;
    double        sumInteresting_;
    std::size_t   runsWithCrash_;
    double        sumFirstCrash_;
    std::size_t   runsAtFull_;
};

// Side-by-side table of two single runs.
void printComparison(std::ostream& os, const RunSummary& blind, const RunSummary& guided);

// Table of the averages of two groups of runs.
void printAverages(std::ostream& os, const SummaryAverager& blind, const SummaryAverager& guided);

}  // namespace fuzzguard

#endif  // FUZZGUARD_MEMBER3_COMPARISON_H