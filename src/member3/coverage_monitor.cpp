#include "member3/coverage_monitor.h"

namespace fuzzguard {

CoverageMonitor::CoverageMonitor(std::size_t initialBuckets)
    : map_(initialBuckets), totalHits_(0) {}

CoverageUpdate CoverageMonitor::recordCoverage(const std::vector<CoverageId>& coverage) {
    CoverageUpdate update;
    for (std::size_t i = 0; i < coverage.size(); ++i) {
        // increment() returns true only the FIRST time a key is seen.
        if (map_.increment(coverage[i])) {
            ++update.newPoints;
        }
        ++update.hitsInRun;
        ++totalHits_;
    }
    return update;
}

CoverageUpdate CoverageMonitor::recordResult(const ExecutionResult& result) {
    return recordCoverage(result.coverage);
}

bool CoverageMonitor::hasSeen(CoverageId id) const {
    return map_.contains(id);
}

std::uint32_t CoverageMonitor::hitCount(CoverageId id) const {
    std::uint32_t value = 0;
    if (map_.get(id, value)) {
        return value;
    }
    return 0;
}

std::size_t CoverageMonitor::uniqueCount() const {
    return map_.size();
}

std::uint64_t CoverageMonitor::totalHits() const {
    return totalHits_;
}

void CoverageMonitor::reset() {
    map_.clear();
    totalHits_ = 0;
}

}  // namespace fuzzguard