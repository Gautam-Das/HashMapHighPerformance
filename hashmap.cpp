#include <algorithm>
#include <iostream>
#include <list>
#include <optional>
#include <string>
#include <vector>

enum class CollisionPolicy {
    Chaining,
    Probing
};

template <typename Key, typename Val>
struct Slot {
    std::optional<std::pair<Key, Val>> item; // null = empty or tombstone
    bool isTombstone = false;
};

struct LinearProbing {
    constexpr size_t operator()(size_t hash,
                                size_t step,
                                size_t capacity) const noexcept {
        return (hash + step) & (capacity - 1);
    }
};

template <typename Container, typename Key, typename Value>
concept EmplaceBackAble = requires(Container container, Key key, Value value) {
    { container.emplace_back(key, value) };
};

struct NoTombstones {};

struct TombstoneCounter {
    size_t tombstones = 0;
};

template <typename Key, typename Value, CollisionPolicy Policy, typename Hash = std::hash<Key>, typename BucketContainer = std::list<std::pair<Key, Value>>, typename ProbingStrategy = LinearProbing>
    requires(
        Policy != CollisionPolicy::Chaining ||
        EmplaceBackAble<BucketContainer, Key, Value>)
class HashMap {
private:
    size_t size_{0};
    size_t capacity_{4028};
    constexpr static double max_load{0.8};
    size_t max_collisions_{0};

    using slot_type = Slot<Key, Value>;
    using storage_type = typename std::conditional<Policy == CollisionPolicy::Chaining, std::vector<BucketContainer>, std::vector<slot_type>>::type;

    storage_type storage;

    using tombstone_storage = typename std::conditional<Policy == CollisionPolicy::Probing, TombstoneCounter, NoTombstones>::type;

    tombstone_storage tombstones_;

    constexpr auto load_factor() const noexcept -> double {
        if constexpr (Policy == CollisionPolicy::Probing) {
            return static_cast<double>(size_ + tombstones_.tombstones) / capacity_;
        } else {
            return static_cast<double>(size_) / capacity_;
        }
    }

    constexpr size_t probe(size_t hash,
                           size_t step,
                           size_t capacity) const noexcept {
        std::cout << "probing..." << "\n";
        return ProbingStrategy{}(hash, step, capacity);
    }

public:
    HashMap() { storage.resize(capacity_); }
    ~HashMap() = default;

    auto size() { return size_; }
    auto get_load_factor() { return load_factor(); }
    auto max_collisions() { return max_collisions_; }

    void insert(const Key &key, const Value &val) {
        auto hash = Hash{}(key) % capacity_;

        if constexpr (Policy == CollisionPolicy::Chaining) {
            auto it = std::find_if(storage[hash].begin(), storage[hash].end(), [&](const auto &x) { return x.first == key; });
            if (it != storage[hash].end()) {
                it->second = val;
                return;
            }
            storage[hash]
                .emplace_back(key, val);
            size_++;
        }

        if constexpr (Policy == CollisionPolicy::Probing) {
            // keep looping till you find empty space
            // insert at first tombstone or empty space
            size_t first_tombstone = capacity_;
            auto idx = hash;
            for (size_t step{0}; step < capacity_; step++) {
                idx = probe(hash, step, capacity_);
                first_tombstone = (first_tombstone == capacity_ && storage[idx].isTombstone) ? idx : first_tombstone;
                if (storage[idx].item.has_value() && storage[idx].item->first == key) {
                    storage[idx].item->second = val;
                    return;
                }
                if (!storage[idx].item && !storage[idx].isTombstone) // empty
                    break;
            }
            auto insert_index = first_tombstone != capacity_ ? first_tombstone : idx;
            tombstones_.tombstones -= first_tombstone != capacity_ ? 1 : 0;
            storage[insert_index].item.emplace(key, val);
            storage[insert_index].isTombstone = false;
            size_++;
        }

        if (load_factor() >= max_load)
            rehash();
    }

    void rehash() {
        storage_type new_storage;
        auto new_capacity = capacity_ * 2; // don't modify state until successful
        new_storage.resize(new_capacity);

        if constexpr (Policy == CollisionPolicy::Chaining) {
            for (const auto &bucket : storage) {
                for (const auto &[key, val] : bucket) {
                    auto hash = Hash{}(key) & (new_capacity - 1);

                    new_storage[hash]
                        .emplace_back(key, val);
                }
            }
        }

        if constexpr (Policy == CollisionPolicy::Probing) {
            // keep looping till you find empty space
            // match where possible
            for (const auto &slot : storage) {
                if (!slot.item.has_value()) // if empty
                    continue;

                const auto &key = slot.item->first;
                const auto &val = slot.item->second;

                auto hash = Hash{}(key) & (new_capacity - 1);

                for (size_t step{0}; step < new_capacity; ++step) {
                    auto idx = probe(hash, step, new_capacity);
                    if (!new_storage[idx].item.has_value()) {
                        new_storage[idx].item.emplace(key, val);
                        break;
                    }
                }
            }
        }

        storage.swap(new_storage);
        if constexpr (Policy == CollisionPolicy::Probing)
            tombstones_.tombstones = 0;

        capacity_ = new_capacity;
    };

    auto find(const Key &key) const {
        auto hash = Hash{}(key) % capacity_;
        std::optional<Value> res = std::nullopt;
        if constexpr (Policy == CollisionPolicy::Chaining) {
            auto it = std::find_if(storage[hash].begin(), storage[hash].end(), [&](const auto &x) { return x.first == key; });
            if (it != storage[hash].end()) {
                res.emplace(it->second);
                return res;
            }
        }

        if constexpr (Policy == CollisionPolicy::Probing) {
            // keep looping till you find empty space
            // match where possible
            for (size_t step{0}; step < capacity_; ++step) {
                auto idx = probe(hash, step, capacity_);
                // if empty, so no value and not tombstone
                if (!(storage[idx].item.has_value() || storage[idx].isTombstone))
                    return res;
                if (storage[idx].item.has_value() && storage[idx].item->first == key) {
                    res.emplace(storage[idx].item->second);
                    return res;
                }
            }
        }
        return res;
    };

    void remove(const Key &key) {
        auto hash = Hash{}(key) % capacity_;

        if constexpr (Policy == CollisionPolicy::Chaining) {
            auto it = std::find_if(storage[hash].begin(), storage[hash].end(), [&](const auto &x) { return x.first == key; });
            if (it != storage[hash].end()) {
                storage[hash].erase(it);
                size_--;
            }
        }

        if constexpr (Policy == CollisionPolicy::Probing) {
            // keep looping till you find empty space
            // match where possible
            for (size_t step{0}; step < capacity_; ++step) {
                auto idx = probe(hash, step, capacity_);
                // if empty, so no value and not tombstone
                if (!(storage[idx].item.has_value() || storage[idx].isTombstone))
                    return;
                if (storage[idx].item.has_value() && storage[idx].item->first == key) {
                    storage[idx].item = std::nullopt;
                    storage[idx].isTombstone = true;
                    tombstones_.tombstones++;
                    size_--;
                    return;
                }
            }
        }
    };

    Value &operator[](const Key &key) {
        auto hash = Hash{}(key);
        // std::cout << "key: " << key << " hash: " << hash << "\n";

        if constexpr (Policy == CollisionPolicy::Chaining) {
            auto &bucket = storage[hash];
            for (auto &[k, v] : bucket) {
                if (k == key)
                    return v;
            }

            // not found → insert default
            bucket.emplace_back(key, Value{});
            ++size_;
            return bucket.back().second;
        }

        if constexpr (Policy == CollisionPolicy::Probing) {

            if (storage[hash].item.has_value()) {
                if (storage[hash].item->first == key) {
                    // std::cout << "collisions for: " << key << " = " << step << std::endl;
                    return storage[hash].item->second;
                }
            }

            storage[hash].item.emplace(key, Value{});
            return storage[hash].item->second;
        }

        __builtin_unreachable();
    }
};
