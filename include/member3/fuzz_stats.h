#ifndef FUZZGUARD_MEMBER3_FUZZ_STATS_H
#define FUZZGUARD_MEMBER3_FUZZ_STATS_H

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include "common/types.h"

namespace fuzzguard {

// Execution statistics of one fuzzing run.
class FuzzStats {
public:
    FuzzStats();

    // ---- clock ----
    void start();   // start measuring time                    O(1)
    void stop();    // freeze the clock                        O(1)

    // ---- recording ----
    // Call once after EVERY execution.
    // newPoints = number of new coverage IDs found by this execution.   O(1)
    void recordExecution(ExecStatus status, std::size_t newPoints);

    // ---- counters (all O(1)) ----
    std::uint64_t totalExecutions() const;
    std::uint64_t okCount() const;
    std::uint64_t rejectedCount() const;
    std::uint64_t crashCount() const;          // every crash, duplicates included
    std::uint64_t timeoutCount() const;
    std::uint64_t interestingCount() const;    // executions that found new coverage
    std::uint64_t newPointsTotal() const;      // total new coverage IDs found

    // Execution number of the last run that found new coverage (0 = none).
    std::uint64_t lastNewCoverageExecution() const;

    // Execution number of the first crash (0 = no crash yet).
    std::uint64_t firstCrashExecution() const;

    // ---- time and speed ----
    double elapsedSeconds() const;   // 0.0 if start() was never called
    double execsPerSecond() const;   // 0.0 if no time has passed

    // count / seconds, or 0.0 when seconds <= 0 (separate so it is easy to test).
    static double computeRate(std::uint64_t count, double seconds);

    // ---- output ----
    void print(std::ostream& os) const;   // O(1)

    // Set everything back to zero (also stops and clears the clock).
    void reset();

private:
    std::uint64_t totalExecutions_;
    std::uint64_t okCount_;
    std::uint64_t rejectedCount_;
    std::uint64_t crashCount_;
    std::uint64_t timeoutCount_;
    std::uint64_t interestingCount_;
    std::uint64_t newPointsTotal_;
    std::uint64_t lastNewCoverageExecution_;
    std::uint64_t firstCrashExecution_;

    bool started_;   // start() was called
    bool running_;   // clock is still running
    std::chrono::steady_clock::time_point startTime_;
    std::chrono::steady_clock::time_point endTime_;
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_MEMBER3_FUZZ_STATS_H