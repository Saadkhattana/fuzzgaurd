#ifndef FUZZGUARD_MEMBER3_COVERAGE_MONITOR_H
#define FUZZGUARD_MEMBER3_COVERAGE_MONITOR_H

#include <cstddef>
#include <cstdint>
#include <vector>
#include "common/types.h"
#include "member3/hash_map.h"

namespace fuzzguard {

// What one execution added to the global coverage.
struct CoverageUpdate {
    std::size_t newPoints;   // coverage IDs seen for the FIRST time
    std::size_t hitsInRun;   // total coverage IDs reported in this run

    CoverageUpdate() : newPoints(0), hitsInRun(0) {}

    // An execution is interesting if it reached something new.
    bool isInteresting() const { return newPoints > 0; }
};

// Tracks which code branches the fuzzer has ever reached.
// Built on top of the manual HashMap (key = CoverageId, value = hit count).
class CoverageMonitor {
public:
    explicit CoverageMonitor(std::size_t initialBuckets = 64);

    // Record the coverage list of one execution.   O(k) average,
    // where k = number of IDs in the list.
    CoverageUpdate recordCoverage(const std::vector<CoverageId>& coverage);

    // Same, but takes the whole ExecutionResult (from Member 1).   O(k)
    CoverageUpdate recordResult(const ExecutionResult& result);

    // Has this branch ever been reached?                O(1) average
    bool hasSeen(CoverageId id) const;

    // How many times was this branch reached (0 if never)?   O(1) average
    std::uint32_t hitCount(CoverageId id) const;

    // Number of different branches reached so far.       O(1)
    std::size_t uniqueCount() const;

    // Total number of hits over all executions.          O(1)
    std::uint64_t totalHits() const;

    // Forget everything.                                 O(n + buckets)
    void reset();

private:
    HashMap       map_;        // CoverageId -> hit count
    std::uint64_t totalHits_;  // every recorded ID counts once
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_MEMBER3_COVERAGE_MONITOR_H