#ifndef FUZZGUARD_MOCKS_MOCK_PARSER_H
#define FUZZGUARD_MOCKS_MOCK_PARSER_H

#include <cstddef>
#include <vector>
#include "common/interfaces.h"
#include "common/types.h"

// TEMPORARY stand-in for Member 1's target parser.
// It is NOT part of Member 3's deliverable. Replace it in Step 11.
namespace fuzzguard {

// Coverage IDs reported by the mock parser.
namespace mock_branch {
constexpr CoverageId ENTRY         = 1;   // parser entered
constexpr CoverageId TOO_SHORT     = 2;   // fewer than 3 bytes
constexpr CoverageId MAGIC_OK      = 3;
constexpr CoverageId BAD_MAGIC     = 4;
constexpr CoverageId TYPE1         = 5;
constexpr CoverageId TYPE2         = 6;
constexpr CoverageId TYPE3         = 7;
constexpr CoverageId UNKNOWN_TYPE  = 8;
constexpr CoverageId LEN_MATCH     = 9;   // declared length == real payload
constexpr CoverageId LEN_TOO_BIG   = 10;  // declared length > real payload
constexpr CoverageId BUG_OOB_READ  = 11;  // simulated bug 1 (type 2)
constexpr CoverageId LEN_TOO_SMALL = 12;  // declared length < real payload
constexpr CoverageId BUG_OVERFLOW  = 13;  // simulated bug 2 (type 3, length 0)
// Only reachable when the "deep stages" option is on:
constexpr CoverageId DEEP_MARKER   = 14;  // type 1, payload of 2 bytes, first byte 0x7F
constexpr CoverageId BUG_DEEP      = 15;  // ... and second byte 0x80: simulated bug 3
}  // namespace mock_branch

// Packet format:  [0xA5] [type 1..3] [length] [payload ...]
//
// deepStages = false (default): the 13 shallow branches only.
// deepStages = true : adds a hidden handler behind two specific payload
//   bytes. Real firmware parsers have such nested checks, and random inputs
//   almost never get through them.
class MockParser : public ITargetParser {
public:
    explicit MockParser(bool deepStages = false)
        : deepStages_(deepStages), executions_(0) {}

    ExecutionResult execute(const TestInput& input) override {
        using namespace mock_branch;
        ++executions_;

        ExecutionResult r;
        r.inputId   = input.id;
        r.status    = ExecStatus::OK;
        r.crashType = CrashType::NONE;
        const std::vector<Byte>& d = input.data;

        r.coverage.push_back(ENTRY);

        if (d.size() < 3) {
            r.coverage.push_back(TOO_SHORT);
            r.status = ExecStatus::REJECTED;
            return r;
        }
        if (d[0] != 0xA5) {
            r.coverage.push_back(BAD_MAGIC);
            r.status = ExecStatus::REJECTED;
            return r;
        }
        r.coverage.push_back(MAGIC_OK);

        const unsigned    type     = d[1];
        const std::size_t declared = d[2];
        const std::size_t actual   = d.size() - 3;

        if (type == 1)      r.coverage.push_back(TYPE1);
        else if (type == 2) r.coverage.push_back(TYPE2);
        else if (type == 3) r.coverage.push_back(TYPE3);
        else {
            r.coverage.push_back(UNKNOWN_TYPE);
            r.status = ExecStatus::REJECTED;
            return r;
        }

        if (declared == actual) {
            r.coverage.push_back(LEN_MATCH);

            // Hidden handler: type 1, exactly 2 payload bytes, 0x7F then 0x80.
            if (deepStages_ && type == 1 && actual == 2 && d[3] == 0x7F) {
                r.coverage.push_back(DEEP_MARKER);
                if (d[4] == 0x80) {
                    r.coverage.push_back(BUG_DEEP);
                    r.status    = ExecStatus::CRASH;
                    r.crashType = CrashType::OUT_OF_BOUNDS_WRITE;
                }
            }
            return r;                                   // OK (unless the deep bug fired)
        }

        if (declared > actual) {
            r.coverage.push_back(LEN_TOO_BIG);
            if (type == 2) {                            // bug: missing length check
                r.coverage.push_back(BUG_OOB_READ);
                r.status    = ExecStatus::CRASH;
                r.crashType = CrashType::OUT_OF_BOUNDS_READ;
            } else {
                r.status = ExecStatus::REJECTED;        // properly checked
            }
            return r;
        }

        // declared < actual
        r.coverage.push_back(LEN_TOO_SMALL);
        if (type == 3 && declared == 0) {               // bug: length 0 underflow
            r.coverage.push_back(BUG_OVERFLOW);
            r.status    = ExecStatus::CRASH;
            r.crashType = CrashType::INTEGER_OVERFLOW;
        }
        return r;                                       // OK (extra bytes ignored)
    }

    std::size_t executionCount() const { return executions_; }

private:
    bool        deepStages_;
    std::size_t executions_;
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_MOCKS_MOCK_PARSER_H