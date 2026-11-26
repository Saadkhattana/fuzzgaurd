#ifndef FUZZGUARD_MEMBER3_FUZZ_ENGINE_H
#define FUZZGUARD_MEMBER3_FUZZ_ENGINE_H

#include <cstddef>
#include <cstdint>
#include <ostream>
#include "common/interfaces.h"
#include "common/types.h"
#include "member3/circular_queue.h"
#include "member3/coverage_monitor.h"
#include "member3/executor.h"
#include "member3/fuzz_stats.h"
#include "member3/max_heap.h"

namespace fuzzguard {

// Settings of one fuzzing run.
struct EngineConfig {
    std::size_t queueCapacity;     // size of the pending-input circular queue
    std::size_t maxExecutions;     // stop after this many runs (0 = until the source is empty;
                                   // NOT allowed in guided mode)
    std::size_t mutationsPerSeed;  // how many mutants are made each time a seed is chosen

    explicit EngineConfig(std::size_t queueCap = 16,
                          std::size_t maxExec = 0,
                          std::size_t mutationsCount = 4)
        : queueCapacity(queueCap),
          maxExecutions(maxExec),
          mutationsPerSeed(mutationsCount == 0 ? 1 : mutationsCount) {}
};

// The fuzzing engine of Member 3.
// It owns the queue, the seed scheduler (heap), the coverage monitor, the
// statistics and the executor. The source (Member 2), parser (Member 1) and
// sink (Member 4) are received through their interfaces and are NOT owned.
class FuzzEngine {
public:
    // A seed's score = (new coverage points it found) * kScoreScale.
    static constexpr std::uint32_t kScoreScale = 1024;

    FuzzEngine(IInputSource& source, ITargetParser& parser,
               IResultSink& sink, const EngineConfig& config);

    FuzzEngine(const FuzzEngine&) = delete;
    FuzzEngine& operator=(const FuzzEngine&) = delete;

    // BLIND mode (baseline): inputs run in the order they arrive; coverage is
    // measured but never used for decisions.
    void runBlind();

    // GUIDED mode: interesting inputs become seeds in a max-heap; the best seed
    // is mutated (via source.mutate) and the mutants are queued for execution.
    // Returns false (and does nothing) if config.maxExecutions == 0.
    // Use one engine object for ONE run.
    bool runGuided();

    // ---- results ----
    const FuzzStats&       stats() const;
    const CoverageMonitor& coverage() const;
    const MaxHeap&         scheduler() const;
    std::size_t            pendingCount() const;        // inputs waiting in the queue
    std::size_t            seedCount() const;           // seeds in the scheduler
    std::uint64_t          mutationsRequested() const;  // calls made to source.mutate()

    // Statistics block, then coverage / seeds / mutations.
    void printReport(std::ostream& os) const;

private:
    bool reachedLimit() const;
    void refillQueue();         // blind: pull fresh inputs from the source
    void refillQueueGuided();   // guided: fresh inputs first, then mutants of the best seeds

    IInputSource&   source_;
    EngineConfig    config_;
    CircularQueue   queue_;
    MaxHeap         heap_;
    CoverageMonitor monitor_;
    FuzzStats       stats_;
    Executor        executor_;   // must come AFTER monitor_ and stats_ (it uses them)
    std::uint64_t   mutationsRequested_;
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_MEMBER3_FUZZ_ENGINE_H