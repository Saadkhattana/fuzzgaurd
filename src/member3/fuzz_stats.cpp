#include "member3/fuzz_stats.h"

#include <ios>
#include <iomanip>

namespace fuzzguard {

FuzzStats::FuzzStats() {
    reset();
}

void FuzzStats::reset() {
    totalExecutions_ = 0;
    okCount_ = 0;
    rejectedCount_ = 0;
    crashCount_ = 0;
    timeoutCount_ = 0;
    interestingCount_ = 0;
    newPointsTotal_ = 0;
    lastNewCoverageExecution_ = 0;
    firstCrashExecution_ = 0;
    started_ = false;
    running_ = false;
    startTime_ = std::chrono::steady_clock::time_point();
    endTime_ = std::chrono::steady_clock::time_point();
}

void FuzzStats::start() {
    startTime_ = std::chrono::steady_clock::now();
    started_ = true;
    running_ = true;
}

void FuzzStats::stop() {
    if (started_ && running_) {
        endTime_ = std::chrono::steady_clock::now();
        running_ = false;
    }
}

void FuzzStats::recordExecution(ExecStatus status, std::size_t newPoints) {
    ++totalExecutions_;

    switch (status) {
        case ExecStatus::OK:       ++okCount_;       break;
        case ExecStatus::REJECTED: ++rejectedCount_; break;
        case ExecStatus::CRASH:    ++crashCount_;    break;
        case ExecStatus::TIMEOUT:  ++timeoutCount_;  break;
    }

    if (newPoints > 0) {
        ++interestingCount_;
        newPointsTotal_ += newPoints;
        lastNewCoverageExecution_ = totalExecutions_;
    }

    if (status == ExecStatus::CRASH && firstCrashExecution_ == 0) {
        firstCrashExecution_ = totalExecutions_;
    }
}

std::uint64_t FuzzStats::totalExecutions() const { return totalExecutions_; }
std::uint64_t FuzzStats::okCount() const { return okCount_; }
std::uint64_t FuzzStats::rejectedCount() const { return rejectedCount_; }
std::uint64_t FuzzStats::crashCount() const { return crashCount_; }
std::uint64_t FuzzStats::timeoutCount() const { return timeoutCount_; }
std::uint64_t FuzzStats::interestingCount() const { return interestingCount_; }
std::uint64_t FuzzStats::newPointsTotal() const { return newPointsTotal_; }
std::uint64_t FuzzStats::lastNewCoverageExecution() const { return lastNewCoverageExecution_; }
std::uint64_t FuzzStats::firstCrashExecution() const { return firstCrashExecution_; }

double FuzzStats::elapsedSeconds() const {
    if (!started_) return 0.0;
    std::chrono::steady_clock::time_point end =
        running_ ? std::chrono::steady_clock::now() : endTime_;
    return std::chrono::duration<double>(end - startTime_).count();
}

double FuzzStats::computeRate(std::uint64_t count, double seconds) {
    if (seconds <= 0.0) return 0.0;
    return static_cast<double>(count) / seconds;
}

double FuzzStats::execsPerSecond() const {
    return computeRate(totalExecutions_, elapsedSeconds());
}

void FuzzStats::print(std::ostream& os) const {
    // Remember the stream's formatting so we can restore it afterwards.
    std::ios_base::fmtflags oldFlags = os.flags();
    std::streamsize oldPrecision = os.precision();

    os << "===== Fuzzing Statistics =====\n";
    os << "Total executions     : " << totalExecutions_ << "\n";
    os << "  OK                 : " << okCount_ << "\n";
    os << "  Rejected           : " << rejectedCount_ << "\n";
    os << "  Crashes            : " << crashCount_ << "\n";
    os << "  Timeouts           : " << timeoutCount_ << "\n";
    os << "Interesting inputs   : " << interestingCount_ << "\n";
    os << "New coverage points  : " << newPointsTotal_ << "\n";

    os << "Last new coverage at : ";
    if (lastNewCoverageExecution_ == 0) os << "none\n";
    else os << "execution #" << lastNewCoverageExecution_ << "\n";

    os << "First crash at       : ";
    if (firstCrashExecution_ == 0) os << "none\n";
    else os << "execution #" << firstCrashExecution_ << "\n";

    os << std::fixed;
    os << "Elapsed time         : " << std::setprecision(3) << elapsedSeconds() << " s\n";
    os << "Speed                : " << std::setprecision(1) << execsPerSecond() << " exec/s\n";
    os << "==============================\n";

    os.flags(oldFlags);
    os.precision(oldPrecision);
}

}  // namespace fuzzguard