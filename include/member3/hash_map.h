#ifndef FUZZGUARD_MEMBER3_HASH_MAP_H
#define FUZZGUARD_MEMBER3_HASH_MAP_H

#include <cstddef>
#include <cstdint>
#include "common/types.h"

namespace fuzzguard {

// Hash map from CoverageId (key) to a hit counter (value).
// Implemented manually with separate chaining and automatic resizing.
class HashMap {
public:
    explicit HashMap(std::size_t initialBuckets = 16);
    ~HashMap();

    // Copying is disabled: two maps must never own the same nodes.
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    // Insert a new key, or overwrite the value of an existing key.
    // Returns true if the key was NEW.                  O(1) average
    bool insert(CoverageId key, std::uint32_t value);

    // Read the value of a key into 'out'. False if missing.   O(1) average
    bool get(CoverageId key, std::uint32_t& out) const;

    // Is the key present?                                      O(1) average
    bool contains(CoverageId key) const;

    // If the key exists, value++ and return false.
    // If it does not exist, create it with value 1 and return true.
    // (Returning true means "this coverage point is new".)     O(1) average
    bool increment(CoverageId key);

    // Remove a key. Returns false if it was not present.       O(1) average
    bool remove(CoverageId key);

    // Remove everything (bucket count stays the same).         O(n + buckets)
    void clear();

    std::size_t size() const;          // O(1)
    bool        isEmpty() const;       // O(1)
    std::size_t bucketCount() const;   // O(1)
    double      loadFactor() const;    // O(1)

private:
    struct Node {
        CoverageId    key;
        std::uint32_t value;
        Node*         next;
        Node(CoverageId k, std::uint32_t v, Node* n)
            : key(k), value(v), next(n) {}
    };

    Node**      buckets_;      // array of chain heads
    std::size_t bucketCount_;  // number of buckets
    std::size_t count_;        // number of stored keys

    static std::size_t indexFor(CoverageId key, std::size_t buckets);
    Node* findNode(CoverageId key) const;
    void  growIfNeeded();
    void  rehash(std::size_t newBucketCount);
};

}  // namespace fuzzguard

#endif  // FUZZGUARD_MEMBER3_HASH_MAP_H