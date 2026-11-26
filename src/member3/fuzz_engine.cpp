#include "member3/fuzz_engine.h"

namespace fuzzguard {

FuzzEngine::FuzzEngine(IInputSource& source, ITargetParser& parser,
                       IResultSink& sink, const EngineConfig& config)
    : source_(source),
      config_(config),
      queue_(config.queueCapacity),
      heap_(),
      monitor_(),
      stats_(),
      executor_(parser, monitor_, stats_, sink),
      mutationsRequested_(0) {}

bool FuzzEngine::reachedLimit() const {
    return config_.maxExecutions != 0 &&
           stats_.totalExecutions() >= config_.maxExecutions;
}

// ---------------------------------------------------------------- blind

void FuzzEngine::refillQueue() {
    while (!queue_.isFull() && source_.hasNext()) {
        queue_.enqueue(source_.getNext());
    }
}

void FuzzEngine::runBlind() {
    stats_.start();

    while (!reachedLimit()) {
        refillQueue();
        if (queue_.isEmpty()) {
            break;                  // source is exhausted and nothing is pending
        }

        TestInput input;
        queue_.dequeue(input);
        executor_.run(input);       // the report is NOT used: no feedback in blind mode
    }

    stats_.stop();
}

// --------------------------------------------------------------- guided

void FuzzEngine::refillQueueGuided() {
    while (!queue_.isFull()) {
        if (!heap_.isEmpty()) {
            // Take the most promising seed and make mutants from it.
            Seed seed;
            heap_.extractMax(seed);

            for (std::size_t i = 0; i < config_.mutationsPerSeed && !queue_.isFull(); ++i) {
                queue_.enqueue(source_.mutate(seed.input));
                ++mutationsRequested_;
            }

            // Lower its priority so other seeds get a turn, then put it back.
            seed.timesChosen += 1;
            seed.priority = seed.baseScore / (seed.timesChosen + 1);
            if (seed.priority == 0) seed.priority = 1;
            heap_.insert(seed);
        } else if (source_.hasNext()) {
            // No seeds yet: use fresh inputs from the source.
            queue_.enqueue(source_.getNext());
        } else {
            break;                  // no seeds and the source is exhausted
        }
    }
}

bool FuzzEngine::runGuided() {
    if (config_.maxExecutions == 0) {
        return false;               // mutants never run out, so a budget is required
    }

    stats_.start();

    while (!reachedLimit()) {
        refillQueueGuided();
        if (queue_.isEmpty()) {
            break;                  // nothing to run
        }

        TestInput input;
        queue_.dequeue(input);
        ExecutionReport report = executor_.run(input);

        if (report.isInteresting()) {
            // Crashing inputs are not used as seeds (their mutants mostly
            // crash the same way), but the source is told about every
            // interesting input.
            if (!report.isCrash()) {
                const std::uint32_t score =
                    static_cast<std::uint32_t>(report.coverage.newPoints) * kScoreScale;
                heap_.insert(Seed(input, score));
            }
            source_.reportInteresting(input);
        }
    }

    stats_.stop();
    return true;
}

// -------------------------------------------------------------- results

const FuzzStats& FuzzEngine::stats() const { return stats_; }
const CoverageMonitor& FuzzEngine::coverage() const { return monitor_; }
const MaxHeap& FuzzEngine::scheduler() const { return heap_; }
std::size_t FuzzEngine::pendingCount() const { return queue_.size(); }
std::size_t FuzzEngine::seedCount() const { return heap_.size(); }
std::uint64_t FuzzEngine::mutationsRequested() const { return mutationsRequested_; }

void FuzzEngine::printReport(std::ostream& os) const {
    stats_.print(os);
    os << "Unique coverage points: " << monitor_.uniqueCount() << "\n";
    os << "Seeds in scheduler    : " << heap_.size() << "\n";
    os << "Mutations requested   : " << mutationsRequested_ << "\n";
}

}  // namespace fuzzguard