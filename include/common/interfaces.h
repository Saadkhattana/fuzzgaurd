#ifndef FUZZGUARD_COMMON_INTERFACES_H
#define FUZZGUARD_COMMON_INTERFACES_H

#include "common/types.h"

namespace fuzzguard {

// Implemented by Member 2 (Input Generator / Mutation Engine).
// Member 3 PULLS inputs from it.
class IInputSource {
public:
    virtual ~IInputSource() {}

    // True if another input can be produced.
    virtual bool hasNext() const = 0;

    // Produce the next test input.
    virtual TestInput getNext() = 0;

    // Member 3 tells the generator that this input found new coverage,
    // so it can be added to the corpus and mutated further.
    virtual void reportInteresting(const TestInput& input) = 0;

    // Create a NEW input by mutating 'seed' (bit flip, byte insert / delete /
    // replace, boundary values, ...). The returned input MUST get a new,
    // unique id. Member 3 uses this in coverage-guided mode.
    // Default: returns a copy of the seed. Member 2 should override it.
    virtual TestInput mutate(const TestInput& seed) { return seed; }
};

// Implemented by Member 1 (Target Parser).
// Member 3 CALLS it to run one input.
class ITargetParser {
public:
    virtual ~ITargetParser() {}

    // Run the parser on one input. The returned result contains the
    // status, crash type (if any) and the coverage IDs that were hit.
    virtual ExecutionResult execute(const TestInput& input) = 0;
};

// Implemented by Member 4 (Crash Analyzer).
// Member 3 SENDS records to it.
class IResultSink {
public:
    virtual ~IResultSink() {}

    // Called after every execution (for statistics).
    virtual void receiveExecution(const ExecutionResult& result) = 0;

    // Called only when an execution crashed.
    virtual void receiveCrash(const CrashRecord& record) = 0;
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_COMMON_INTERFACES_H