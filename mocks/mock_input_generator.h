#ifndef FUZZGUARD_MOCKS_MOCK_INPUT_GENERATOR_H
#define FUZZGUARD_MOCKS_MOCK_INPUT_GENERATOR_H

#include <cstddef>
#include <cstdint>
#include <vector>
#include "common/interfaces.h"
#include "common/types.h"

// TEMPORARY stand-in for Member 2's input generator.
// It is NOT part of Member 3's deliverable. Replace it in Step 11.
namespace fuzzguard {

class MockInputGenerator : public IInputSource {
public:
    // totalInputs: how many inputs getNext() will produce. seed: for the random numbers.
    explicit MockInputGenerator(std::size_t totalInputs, std::uint32_t seed = 12345)
        : total_(totalInputs), produced_(0), idCounter_(0), mutations_(0),
          state_(seed), interesting_() {}

    bool hasNext() const override { return produced_ < total_; }

    TestInput getNext() override {
        if (!hasNext()) return TestInput();   // caller should check hasNext()

        ++produced_;
        const InputId id = static_cast<InputId>(++idCounter_);

        // The first three inputs are fixed, valid packets (types 1, 2, 3).
        if (produced_ == 1) return TestInput(id, std::vector<Byte>{0xA5, 1, 2, 0x10, 0x20});
        if (produced_ == 2) return TestInput(id, std::vector<Byte>{0xA5, 2, 1, 0x30});
        if (produced_ == 3) return TestInput(id, std::vector<Byte>{0xA5, 3, 1, 0x40});

        // After that: pseudo-random packets (1 to 12 bytes). Sometimes the
        // magic, type and length bytes are set to "meaningful" values.
        const std::size_t len = 1 + next() % 12;
        std::vector<Byte> data(len);
        for (std::size_t i = 0; i < len; ++i) {
            data[i] = static_cast<Byte>(next() % 256);
        }
        if (len >= 1 && next() % 2 == 0) data[0] = 0xA5;
        if (len >= 2 && next() % 2 == 0) data[1] = static_cast<Byte>(1 + next() % 3);
        if (len >= 3 && next() % 2 == 0) data[2] = static_cast<Byte>(next() % 8);
        return TestInput(id, data);
    }

    // Member 3 says: "this input found new coverage".
    void reportInteresting(const TestInput& input) override {
        interesting_.push_back(input);
    }

    // Make a new input by changing the seed a little.
    TestInput mutate(const TestInput& seed) override {
        static const Byte kInteresting[8] = {0x00, 0x01, 0x02, 0x03, 0x7F, 0x80, 0xFF, 0xA5};

        ++mutations_;
        const InputId id = static_cast<InputId>(++idCounter_);
        std::vector<Byte> data = seed.data;

        // 0 = flip a bit, 1 = replace a byte with an "interesting" value,
        // 2 = insert a random byte, 3 = delete a byte
        std::uint32_t op = next() % 4;
        if (data.empty()) {
            op = 2;                               // nothing to flip, replace or delete
        } else if (op == 2 && data.size() >= 16) {
            op = 0;                               // keep inputs small
        }

        if (op == 0) {
            const std::size_t pos = next() % data.size();
            const unsigned    bit = next() % 8;
            data[pos] = static_cast<Byte>(data[pos] ^ (1u << bit));
        } else if (op == 1) {
            const std::size_t pos = next() % data.size();
            data[pos] = kInteresting[next() % 8];
        } else if (op == 2) {
            const std::size_t pos = next() % (data.size() + 1);
            data.insert(data.begin() + static_cast<std::ptrdiff_t>(pos),
                        static_cast<Byte>(next() % 256));
        } else {
            const std::size_t pos = next() % data.size();
            data.erase(data.begin() + static_cast<std::ptrdiff_t>(pos));
        }
        return TestInput(id, data);
    }

    std::size_t producedCount() const { return produced_; }
    std::size_t mutationCount() const { return mutations_; }
    std::size_t interestingCount() const { return interesting_.size(); }

private:
    // Simple linear congruential generator (same numbers on every run).
    std::uint32_t next() {
        state_ = state_ * 1103515245u + 12345u;
        return (state_ >> 16) & 0x7FFFu;
    }

    std::size_t            total_;
    std::size_t            produced_;
    std::size_t            idCounter_;    // shared by getNext() and mutate()
    std::size_t            mutations_;
    std::uint32_t          state_;
    std::vector<TestInput> interesting_;
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_MOCKS_MOCK_INPUT_GENERATOR_H