#include "member3/hash_map.h"

namespace fuzzguard {

HashMap::HashMap(std::size_t initialBuckets)
    : buckets_(nullptr),
      bucketCount_(initialBuckets == 0 ? 16 : initialBuckets),
      count_(0) {
    buckets_ = new Node*[bucketCount_];
    for (std::size_t i = 0; i < bucketCount_; ++i) {
        buckets_[i] = nullptr;
    }
}

HashMap::~HashMap() {
    clear();
    delete[] buckets_;
}

// Turn a key into a bucket number.
std::size_t HashMap::indexFor(CoverageId key, std::size_t buckets) {
    std::uint32_t h = key * 2654435761u;  // multiplicative hash (wraps around)
    h ^= (h >> 16);                       // mix high bits into low bits
    return h % buckets;
}

// Walk the chain of the key's bucket and return the matching node (or nullptr).
HashMap::Node* HashMap::findNode(CoverageId key) const {
    Node* cur = buckets_[indexFor(key, bucketCount_)];
    while (cur != nullptr) {
        if (cur->key == key) return cur;
        cur = cur->next;
    }
    return nullptr;
}

bool HashMap::insert(CoverageId key, std::uint32_t value) {
    Node* existing = findNode(key);
    if (existing != nullptr) {
        existing->value = value;   // update, key is not new
        return false;
    }
    growIfNeeded();                // make room BEFORE adding
    std::size_t idx = indexFor(key, bucketCount_);
    buckets_[idx] = new Node(key, value, buckets_[idx]);  // add at chain head
    ++count_;
    return true;
}

bool HashMap::get(CoverageId key, std::uint32_t& out) const {
    Node* n = findNode(key);
    if (n == nullptr) return false;
    out = n->value;
    return true;
}

bool HashMap::contains(CoverageId key) const {
    return findNode(key) != nullptr;
}

bool HashMap::increment(CoverageId key) {
    Node* existing = findNode(key);
    if (existing != nullptr) {
        ++existing->value;
        return false;              // already known
    }
    insert(key, 1);
    return true;                   // brand new key
}

bool HashMap::remove(CoverageId key) {
    std::size_t idx = indexFor(key, bucketCount_);
    Node* prev = nullptr;
    Node* cur  = buckets_[idx];
    while (cur != nullptr) {
        if (cur->key == key) {
            if (prev != nullptr) prev->next = cur->next;  // unlink from middle/end
            else                 buckets_[idx] = cur->next;  // unlink the head
            delete cur;
            --count_;
            return true;
        }
        prev = cur;
        cur  = cur->next;
    }
    return false;
}

void HashMap::clear() {
    for (std::size_t i = 0; i < bucketCount_; ++i) {
        Node* cur = buckets_[i];
        while (cur != nullptr) {
            Node* next = cur->next;
            delete cur;
            cur = next;
        }
        buckets_[i] = nullptr;
    }
    count_ = 0;
}

std::size_t HashMap::size() const { return count_; }
bool HashMap::isEmpty() const { return count_ == 0; }
std::size_t HashMap::bucketCount() const { return bucketCount_; }

double HashMap::loadFactor() const {
    return static_cast<double>(count_) / static_cast<double>(bucketCount_);
}

// Grow (double the buckets) if adding one more key would push the
// load factor above 0.75.   Condition: (count+1)/buckets > 3/4
void HashMap::growIfNeeded() {
    if ((count_ + 1) * 4 > bucketCount_ * 3) {
        rehash(bucketCount_ * 2);
    }
}

// Move every node into a new, bigger bucket array. No node is copied or
// re-allocated: we only change its 'next' pointer.
void HashMap::rehash(std::size_t newBucketCount) {
    Node** newBuckets = new Node*[newBucketCount];
    for (std::size_t i = 0; i < newBucketCount; ++i) {
        newBuckets[i] = nullptr;
    }

    for (std::size_t i = 0; i < bucketCount_; ++i) {
        Node* cur = buckets_[i];
        while (cur != nullptr) {
            Node* next = cur->next;                       // remember the rest
            std::size_t idx = indexFor(cur->key, newBucketCount);
            cur->next = newBuckets[idx];                  // push on new chain
            newBuckets[idx] = cur;
            cur = next;
        }
    }

    delete[] buckets_;
    buckets_ = newBuckets;
    bucketCount_ = newBucketCount;
}

}  // namespace fuzzguard