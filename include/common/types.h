#ifndef FUZZGUARD_COMMON_TYPES_H
#define FUZZGUARD_COMMON_TYPES_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace fuzzguard {

// ---- Basic type aliases (easy to change later in one place) ----
using Byte       = std::uint8_t;   // one byte of packet data
using InputId    = std::uint32_t;  // unique ID of a test input
using CoverageId = std::uint32_t;  // ID of one code branch in the parser

// ---- A single test input (bytes sent to the parser) ----
struct TestInput {
    InputId           id;
    std::vector<Byte> data;

    TestInput() : id(0) {}
    TestInput(InputId inputId, const std::vector<Byte>& bytes)
        : id(inputId), data(bytes) {}

    std::size_t size() const { return data.size(); }
};

// ---- What happened when the parser processed an input ----
enum class ExecStatus {
    OK,        // parsed successfully
    REJECTED,  // parser safely rejected invalid input
    CRASH,     // a bug was triggered (simulated crash)
    TIMEOUT    // parser took too long (simulated hang)
};

// ---- Kind of bug that caused a crash ----
enum class CrashType {
    NONE,
    OUT_OF_BOUNDS_READ,
    OUT_OF_BOUNDS_WRITE,
    INTEGER_OVERFLOW,
    NULL_DEREFERENCE,
    OTHER
};

// ---- Result of one execution (Member 1 -> Member 3) ----
struct ExecutionResult {
    InputId                 inputId;
    ExecStatus              status;
    CrashType               crashType;  // NONE unless status == CRASH
    std::vector<CoverageId> coverage;   // branch IDs reached during this run

    ExecutionResult()
        : inputId(0), status(ExecStatus::OK), crashType(CrashType::NONE) {}
};

// ---- Crash details (Member 3 -> Member 4) ----
struct CrashRecord {
    TestInput               input;      // the input that caused the crash
    CrashType               crashType;
    std::vector<CoverageId> coverage;   // path taken before crashing

    CrashRecord() : crashType(CrashType::NONE) {}
};

// ---- Helpers to print enums readably ----
inline const char* toString(ExecStatus s) {
    switch (s) {
        case ExecStatus::OK:       return "OK";
        case ExecStatus::REJECTED: return "REJECTED";
        case ExecStatus::CRASH:    return "CRASH";
        case ExecStatus::TIMEOUT:  return "TIMEOUT";
    }
    return "UNKNOWN";
}

inline const char* toString(CrashType t) {
    switch (t) {
        case CrashType::NONE:                return "NONE";
        case CrashType::OUT_OF_BOUNDS_READ:  return "OUT_OF_BOUNDS_READ";
        case CrashType::OUT_OF_BOUNDS_WRITE: return "OUT_OF_BOUNDS_WRITE";
        case CrashType::INTEGER_OVERFLOW:    return "INTEGER_OVERFLOW";
        case CrashType::NULL_DEREFERENCE:    return "NULL_DEREFERENCE";
        case CrashType::OTHER:               return "OTHER";
    }
    return "UNKNOWN";
}

}  // namespace fuzzguard

#endif  // FUZZGUARD_COMMON_TYPES_H