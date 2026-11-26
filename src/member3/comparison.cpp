#include "member3/comparison.h"

#include <iomanip>
#include <ios>
#include <sstream>
#include <string>

namespace fuzzguard {

const char* toString(FuzzMode mode) {
    switch (mode) {
        case FuzzMode::BLIND:  return "BLIND";
        case FuzzMode::GUIDED: return "GUIDED";
    }
    return "UNKNOWN";
}

RunSummary::RunSummary()
    : mode(FuzzMode::BLIND),
      executions(0),
      okCount(0),
      rejectedCount(0),
      crashCount(0),
      timeoutCount(0),
      interestingCount(0),
      uniqueCoverage(0),
      firstCrashExecution(0),
      lastNewCoverageExecution(0),
      seeds(0),
      mutations(0),
      elapsedSeconds(0.0),
      execsPerSecond(0.0) {}

RunSummary runExperiment(FuzzMode mode, IInputSource& source, ITargetParser& parser,
                         IResultSink& sink, const EngineConfig& config) {
    FuzzEngine engine(source, parser, sink, config);

    if (mode == FuzzMode::BLIND) {
        engine.runBlind();
    } else {
        engine.runGuided();
    }

    const FuzzStats& s = engine.stats();
    RunSummary r;
    r.mode                     = mode;
    r.executions               = s.totalExecutions();
    r.okCount                  = s.okCount();
    r.rejectedCount            = s.rejectedCount();
    r.crashCount               = s.crashCount();
    r.timeoutCount             = s.timeoutCount();
    r.interestingCount         = s.interestingCount();
    r.uniqueCoverage           = engine.coverage().uniqueCount();
    r.firstCrashExecution      = s.firstCrashExecution();
    r.lastNewCoverageExecution = s.lastNewCoverageExecution();
    r.seeds                    = engine.seedCount();
    r.mutations                = engine.mutationsRequested();
    r.elapsedSeconds           = s.elapsedSeconds();
    r.execsPerSecond           = s.execsPerSecond();
    return r;
}

// ------------------------------------------------------------ averager

SummaryAverager::SummaryAverager(std::size_t fullCoverage)
    : fullCoverage_(fullCoverage),
      runs_(0),
      sumUnique_(0.0),
      sumCrashes_(0.0),
      sumInteresting_(0.0),
      runsWithCrash_(0),
      sumFirstCrash_(0.0),
      runsAtFull_(0) {}

void SummaryAverager::add(const RunSummary& run) {
    ++runs_;
    sumUnique_      += static_cast<double>(run.uniqueCoverage);
    sumCrashes_     += static_cast<double>(run.crashCount);
    sumInteresting_ += static_cast<double>(run.interestingCount);

    if (run.firstCrashExecution != 0) {
        ++runsWithCrash_;
        sumFirstCrash_ += static_cast<double>(run.firstCrashExecution);
    }
    if (fullCoverage_ != 0 && run.uniqueCoverage >= fullCoverage_) {
        ++runsAtFull_;
    }
}

std::size_t SummaryAverager::runs() const { return runs_; }

double SummaryAverager::avgUniqueCoverage() const {
    return runs_ == 0 ? 0.0 : sumUnique_ / static_cast<double>(runs_);
}

double SummaryAverager::avgCrashes() const {
    return runs_ == 0 ? 0.0 : sumCrashes_ / static_cast<double>(runs_);
}

double SummaryAverager::avgInteresting() const {
    return runs_ == 0 ? 0.0 : sumInteresting_ / static_cast<double>(runs_);
}

std::size_t SummaryAverager::runsWithCrash() const { return runsWithCrash_; }

double SummaryAverager::avgFirstCrashExecution() const {
    return runsWithCrash_ == 0 ? 0.0 : sumFirstCrash_ / static_cast<double>(runsWithCrash_);
}

std::size_t SummaryAverager::runsAtFullCoverage() const { return runsAtFull_; }
std::size_t SummaryAverager::fullCoverageTarget() const { return fullCoverage_; }

// ------------------------------------------------------------ printing

namespace {

std::string numberOrNone(std::uint64_t value) {
    return value == 0 ? std::string("none") : std::to_string(value);
}

std::string fixedNumber(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

// One table row: label (30 chars, left) and two values (10 chars, right).
void row(std::ostream& os, const std::string& label,
         const std::string& blindValue, const std::string& guidedValue) {
    os << std::left << std::setw(30) << label
       << std::right << std::setw(10) << blindValue
       << std::setw(10) << guidedValue << "\n";
}

std::string outOf(std::size_t part, std::size_t total) {
    return std::to_string(part) + " / " + std::to_string(total);
}

}  // namespace

void printComparison(std::ostream& os, const RunSummary& blind, const RunSummary& guided) {
    std::ios_base::fmtflags oldFlags = os.flags();

    os << "=============== BLIND vs GUIDED ===============\n";
    row(os, "Metric", toString(blind.mode), toString(guided.mode));
    row(os, "Executions", std::to_string(blind.executions), std::to_string(guided.executions));
    row(os, "Unique coverage points", std::to_string(blind.uniqueCoverage), std::to_string(guided.uniqueCoverage));
    row(os, "Interesting inputs", std::to_string(blind.interestingCount), std::to_string(guided.interestingCount));
    row(os, "Crashes (all)", std::to_string(blind.crashCount), std::to_string(guided.crashCount));
    row(os, "First crash at execution", numberOrNone(blind.firstCrashExecution), numberOrNone(guided.firstCrashExecution));
    row(os, "Last new coverage at", numberOrNone(blind.lastNewCoverageExecution), numberOrNone(guided.lastNewCoverageExecution));
    row(os, "Seeds in scheduler", std::to_string(blind.seeds), std::to_string(guided.seeds));
    row(os, "Mutations requested", std::to_string(blind.mutations), std::to_string(guided.mutations));
    row(os, "Elapsed time (s)", fixedNumber(blind.elapsedSeconds, 3), fixedNumber(guided.elapsedSeconds, 3));
    row(os, "Speed (exec/s)", fixedNumber(blind.execsPerSecond, 0), fixedNumber(guided.execsPerSecond, 0));
    os << "===============================================\n";

    os.flags(oldFlags);
}

void printAverages(std::ostream& os, const SummaryAverager& blind, const SummaryAverager& guided) {
    std::ios_base::fmtflags oldFlags = os.flags();

    os << "========= AVERAGES OVER " << blind.runs() << " RUNS =========\n";
    row(os, "Metric", "BLIND", "GUIDED");
    row(os, "Avg unique coverage points", fixedNumber(blind.avgUniqueCoverage(), 2), fixedNumber(guided.avgUniqueCoverage(), 2));
    row(os, "Avg interesting inputs", fixedNumber(blind.avgInteresting(), 1), fixedNumber(guided.avgInteresting(), 1));
    row(os, "Avg crashes found", fixedNumber(blind.avgCrashes(), 1), fixedNumber(guided.avgCrashes(), 1));
    row(os, "Runs that found a crash", outOf(blind.runsWithCrash(), blind.runs()), outOf(guided.runsWithCrash(), guided.runs()));
    row(os, "Avg first crash (execution)", fixedNumber(blind.avgFirstCrashExecution(), 1), fixedNumber(guided.avgFirstCrashExecution(), 1));
    if (blind.fullCoverageTarget() != 0) {
        row(os, "Runs with all " + std::to_string(blind.fullCoverageTarget()) + " points",
            outOf(blind.runsAtFullCoverage(), blind.runs()),
            outOf(guided.runsAtFullCoverage(), guided.runs()));
    }
    os << "=======================================\n";

    os.flags(oldFlags);
}

}  // namespace fuzzguard