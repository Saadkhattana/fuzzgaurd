#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include "member3/comparison.h"
#include "mocks/mock_input_generator.h"
#include "mocks/mock_parser.h"
#include "mocks/mock_result_sink.h"

using namespace fuzzguard;

namespace {

const std::size_t kBudget    = 2000;   // executions per run
const int         kTrials    = 20;     // number of different random seeds
const std::size_t kAllPoints = 15;     // branches of the mock parser (deep stages on)

// The ONLY place that knows about the mock components.
// In Step 11 replace the three objects below with the real modules.
RunSummary runOne(FuzzMode mode, std::size_t budget, std::uint32_t seed) {
    MockInputGenerator source(budget, seed);
    MockParser         parser(true);      // deep stages ON
    MockResultSink     sink;
    return runExperiment(mode, source, parser, sink, EngineConfig(16, budget, 4));
}

std::uint32_t trialSeed(int trial) {
    return static_cast<std::uint32_t>(1000 + trial * 7919);
}

}  // namespace

int main() {
    // ---- 1. One run each (same seed, same budget) ----
    std::cout << "\n1) ONE RUN EACH (budget " << kBudget << " executions, seed 12345)\n\n";
    RunSummary blind  = runOne(FuzzMode::BLIND,  kBudget, 12345);
    RunSummary guided = runOne(FuzzMode::GUIDED, kBudget, 12345);
    printComparison(std::cout, blind, guided);

    // ---- 2. How fast does coverage grow? (average over all trials) ----
    std::cout << "\n2) UNIQUE COVERAGE AFTER N EXECUTIONS (average of "
              << kTrials << " runs)\n\n";
    const std::size_t checkpoints[] = {10, 25, 50, 100, 250, 500, 1000, 2000};
    std::cout << std::left << std::setw(14) << "Executions"
              << std::right << std::setw(10) << "BLIND" << std::setw(10) << "GUIDED" << "\n";
    for (std::size_t cp : checkpoints) {
        SummaryAverager b;
        SummaryAverager g;
        for (int t = 0; t < kTrials; ++t) {
            b.add(runOne(FuzzMode::BLIND,  cp, trialSeed(t)));
            g.add(runOne(FuzzMode::GUIDED, cp, trialSeed(t)));
        }
        std::cout << std::left << std::setw(14) << cp
                  << std::right << std::fixed << std::setprecision(2)
                  << std::setw(10) << b.avgUniqueCoverage()
                  << std::setw(10) << g.avgUniqueCoverage() << "\n";
    }

    // ---- 3. Averages over many different random seeds ----
    std::cout << "\n3) FULL RESULTS (" << kBudget << " executions per run, "
              << kTrials << " different seeds)\n\n";
    SummaryAverager blindAvg(kAllPoints);
    SummaryAverager guidedAvg(kAllPoints);
    for (int t = 0; t < kTrials; ++t) {
        blindAvg.add(runOne(FuzzMode::BLIND,  kBudget, trialSeed(t)));
        guidedAvg.add(runOne(FuzzMode::GUIDED, kBudget, trialSeed(t)));
    }
    printAverages(std::cout, blindAvg, guidedAvg);
    std::cout << "\n";
    return 0;
}