#include "member3/executor.h"

namespace fuzzguard {

Executor::Executor(ITargetParser& parser, CoverageMonitor& monitor,
                   FuzzStats& stats, IResultSink& sink)
    : parser_(parser), monitor_(monitor), stats_(stats), sink_(sink) {}

ExecutionReport Executor::run(const TestInput& input) {
    ExecutionReport report;

    // 1. Run the target parser.
    report.result = parser_.execute(input);
    report.result.inputId = input.id;   // be safe: always tie the result to this input

    // 2. Did it reach anything new?
    report.coverage = monitor_.recordResult(report.result);

    // 3. Update the statistics.
    stats_.recordExecution(report.result.status, report.coverage.newPoints);

    // 4. Tell Member 4 about this execution.
    sink_.receiveExecution(report.result);

    // 5. If it crashed, send a full crash record as well.
    if (report.result.status == ExecStatus::CRASH) {
        CrashRecord record;
        record.input     = input;
        record.crashType = report.result.crashType;
        record.coverage  = report.result.coverage;
        sink_.receiveCrash(record);
    }

    return report;
}

}  // namespace fuzzguard