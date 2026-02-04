
#define CATCH_CONFIG_MAIN
#include "catch_amalgamated.hpp"
#include "hashmap.cpp"

TEST_CASE("basic setup check") {
    REQUIRE(1 + 1 == 2);
}

template <CollisionPolicy P>
using IntMap = HashMap<int, int, P>;

TEST_CASE("insert and find basic", "[smoke]") {
    SECTION("Chaining") {
        IntMap<CollisionPolicy::Chaining> map;

        map.insert(1, 10);
        map.insert(2, 20);

        REQUIRE(map.find(1).has_value());
        REQUIRE(map.find(2).has_value());
        REQUIRE(*map.find(1) == 10);
        REQUIRE(*map.find(2) == 20);
        REQUIRE_FALSE(map.find(3).has_value());
    }

    SECTION("Probing") {
        IntMap<CollisionPolicy::Probing> map;

        map.insert(1, 10);
        map.insert(2, 20);

        REQUIRE(map.find(1).has_value());
        REQUIRE(map.find(2).has_value());
        REQUIRE(*map.find(1) == 10);
        REQUIRE(*map.find(2) == 20);
        REQUIRE_FALSE(map.find(3).has_value());
    }
}

TEST_CASE("insert overwrites existing key", "[smoke]") {
    SECTION("Chaining") {
        IntMap<CollisionPolicy::Chaining> map;

        map.insert(1, 10);
        map.insert(1, 99);

        REQUIRE(map.find(1).has_value());
        REQUIRE(*map.find(1) == 99);
    }

    SECTION("Probing") {
        IntMap<CollisionPolicy::Probing> map;

        map.insert(1, 10);
        map.insert(1, 99);

        REQUIRE(map.find(1).has_value());
        REQUIRE(*map.find(1) == 99);
    }
}

TEST_CASE("remove existing key", "[smoke]") {
    SECTION("Chaining") {
        IntMap<CollisionPolicy::Chaining> map;

        map.insert(1, 10);
        REQUIRE(map.find(1).has_value());

        map.remove(1);
        REQUIRE_FALSE(map.find(1).has_value());
    }

    SECTION("Probing") {
        IntMap<CollisionPolicy::Probing> map;

        map.insert(1, 10);
        REQUIRE(map.find(1).has_value());

        map.remove(1);
        REQUIRE_FALSE(map.find(1).has_value());
    }
}

TEST_CASE("remove non-existent key does nothing", "[smoke]") {
    SECTION("Chaining") {
        IntMap<CollisionPolicy::Chaining> map;

        map.insert(1, 10);
        map.remove(42);

        REQUIRE(map.find(1).has_value());
        REQUIRE(*map.find(1) == 10);
    }

    SECTION("Probing") {
        IntMap<CollisionPolicy::Probing> map;

        map.insert(1, 10);
        map.remove(42);

        REQUIRE(map.find(1).has_value());
        REQUIRE(*map.find(1) == 10);
    }
}

TEST_CASE("tombstone is reused on insert", "[smoke][probing]") {
    IntMap<CollisionPolicy::Probing> map;

    map.insert(1, 10);
    map.remove(1);

    REQUIRE_FALSE(map.find(1).has_value());

    map.insert(1, 99);
    REQUIRE(map.find(1).has_value());
    REQUIRE(*map.find(1) == 99);
}

struct ConstantHash {
    size_t operator()(int) const noexcept {
        return 0; // everything collides
    }
};

using ChainingMap = HashMap<
    int,
    int,
    CollisionPolicy::Chaining,
    ConstantHash>;

TEST_CASE("chaining handles multiple keys in same bucket", "[chaining][collision]") {
    ChainingMap map;

    map.insert(1, 10);
    map.insert(2, 20);
    map.insert(3, 30);

    REQUIRE(map.find(1) == 10);
    REQUIRE(map.find(2) == 20);
    REQUIRE(map.find(3) == 30);
}

TEST_CASE("chaining bucket grows correctly", "[chaining][growth]") {
    ChainingMap map;

    constexpr int N = 50;
    for (int i = 0; i < N; ++i) {
        map.insert(i, i * 10);
    }

    for (int i = 0; i < N; ++i) {
        REQUIRE(map.find(i).has_value());
        REQUIRE(*map.find(i) == i * 10);
    }
}

TEST_CASE("chaining erase works inside bucket", "[chaining][erase]") {
    ChainingMap map;

    map.insert(1, 10);
    map.insert(2, 20);
    map.insert(3, 30);

    map.remove(2);

    REQUIRE_FALSE(map.find(2).has_value());
    REQUIRE(map.find(1) == 10);
    REQUIRE(map.find(3) == 30);
}

TEST_CASE("chaining does not leave tombstone-like behavior", "[chaining][safety]") {
    ChainingMap map;

    map.insert(1, 10);
    map.remove(1);

    REQUIRE_FALSE(map.find(1).has_value());

    map.insert(1, 99);
    REQUIRE(map.find(1) == 99);
}

using ProbingMap = HashMap<
    int,
    int,
    CollisionPolicy::Probing,
    ConstantHash>;

TEST_CASE("probing maintains probe chain continuity", "[probing][chain]") {
    ProbingMap map;

    map.insert(1, 10);
    map.insert(2, 20);
    map.insert(3, 30);

    REQUIRE(map.find(1) == 10);
    REQUIRE(map.find(2) == 20);
    REQUIRE(map.find(3) == 30);
}

TEST_CASE("probing creates tombstones without breaking chain", "[probing][tombstone]") {
    ProbingMap map;

    map.insert(1, 10);
    map.insert(2, 20);
    map.insert(3, 30);

    map.remove(2);

    REQUIRE_FALSE(map.find(2).has_value());
    REQUIRE(map.find(1) == 10);
    REQUIRE(map.find(3) == 30);
}

TEST_CASE("probing reuses tombstone on insert", "[probing][tombstone][reuse]") {
    ProbingMap map;

    map.insert(1, 10);
    map.insert(2, 20);

    map.remove(1);
    REQUIRE_FALSE(map.find(1).has_value());

    map.insert(3, 30);

    REQUIRE(map.find(3) == 30);
    REQUIRE(map.find(2) == 20);
}

TEST_CASE("probing stops on empty slot", "[probing][stop]") {
    ProbingMap map;

    map.insert(1, 10);
    map.insert(2, 20);

    map.remove(2); // creates tombstone
    map.remove(1); // creates tombstone

    // Now probe chain is tombstones → empty

    REQUIRE_FALSE(map.find(99).has_value());
}

TEST_CASE("probing is bounded even under heavy collisions", "[probing][bounded]") {
    ProbingMap map;

    // Fill close to capacity
    for (int i = 0; i < 12; ++i) {
        map.insert(i, i);
    }

    // Should not hang
    REQUIRE_FALSE(map.find(999).has_value());
}

TEST_CASE("rehash clears tombstones in probing", "[probing][rehash]") {
    ProbingMap map;

    for (int i = 0; i < 10; ++i) {
        map.insert(i, i * 10);
    }

    for (int i = 0; i < 5; ++i) {
        map.remove(i);
    }

    // Force rehash
    for (int i = 100; i < 120; ++i) {
        map.insert(i, i);
    }

    for (int i = 5; i < 10; ++i) {
        REQUIRE(map.find(i) == i * 10);
    }
}

TEST_CASE("probing load factor includes tombstones", "[probing][load]") {
    ProbingMap map;

    for (int i = 0; i < 10; ++i) {
        map.insert(i, i);
    }

    for (int i = 0; i < 8; ++i) {
        map.remove(i);
    }

    // If tombstones were ignored, this might not rehash
    map.insert(100, 100);

    REQUIRE(map.find(100).has_value());
}

using LinearProbingMap = HashMap<
    int,
    int,
    CollisionPolicy::Probing,
    ConstantHash,
    std::list<std::pair<int, int>>,
    LinearProbing>;

TEST_CASE("linear probing strategy behavior", "[probing][linear]") {

    SECTION("primary clustering behavior") {
        LinearProbingMap map;

        map.insert(1, 10);
        map.insert(2, 20);
        map.insert(3, 30);
        map.insert(4, 40);

        REQUIRE(map.find(1) == 10);
        REQUIRE(map.find(2) == 20);
        REQUIRE(map.find(3) == 30);
        REQUIRE(map.find(4) == 40);
    }

    SECTION("tombstone reuse correctness") {
        LinearProbingMap map;

        map.insert(1, 10);
        map.insert(2, 20);
        map.insert(3, 30);

        map.remove(2);
        REQUIRE_FALSE(map.find(2).has_value());

        map.insert(4, 40); // should reuse tombstone slot

        REQUIRE(map.find(4) == 40);
        REQUIRE(map.find(1) == 10);
        REQUIRE(map.find(3) == 30);
    }

    SECTION("sequential wraparound probing") {
        LinearProbingMap map;

        // Fill near capacity boundary
        for (int i = 0; i < 14; ++i) {
            map.insert(i, i * 10);
        }

        // Must wrap around without failing
        REQUIRE(map.find(0) == 0);
        REQUIRE(map.find(13) == 130);
    }

    SECTION("full-table probe path is bounded") {
        LinearProbingMap map;

        // Fill table heavily
        for (int i = 0; i < 14; ++i) {
            map.insert(i, i);
        }

        // Remove everything → tombstones everywhere
        for (int i = 0; i < 14; ++i) {
            map.remove(i);
        }

        // Must terminate (no infinite loop)
        REQUIRE_FALSE(map.find(999).has_value());

        // Insert after full tombstone sweep
        map.insert(100, 1000);
        REQUIRE(map.find(100) == 1000);
    }
}

struct QuadraticProbing {
    constexpr size_t operator()(size_t hash,
                                size_t step,
                                size_t capacity) const noexcept {
        return (hash + (step * step)) & (capacity - 1);
    }
};

struct RobinHoodLikeProbing {
    constexpr size_t operator()(size_t hash,
                                size_t step,
                                size_t capacity) const noexcept {
        // simulate increasing displacement
        return (hash + step) & (capacity - 1);
    }
};

struct CustomZigZagProbing {
    constexpr size_t operator()(size_t hash,
                                size_t step,
                                size_t capacity) const noexcept {
        if (step % 2 == 0)
            return (hash + step) & (capacity - 1);
        else
            return (hash + capacity - step) & (capacity - 1);
    }
};

template <typename ProbingStrategy>
using ProbingTestMap = HashMap<
    int,
    int,
    CollisionPolicy::Probing,
    ConstantHash,
    std::list<std::pair<int, int>>,
    ProbingStrategy>;

TEST_CASE("probing strategy flexibility and boundedness", "[probing][strategy]") {

    SECTION("quadratic probing works and is bounded") {
        ProbingTestMap<QuadraticProbing> map;

        for (int i = 0; i < 4; ++i) {
            map.insert(i, i * 10);
        }

        for (int i = 0; i < 4; ++i) {
            REQUIRE(map.find(i) == i * 10);
        }

        // Must terminate on missing key
        REQUIRE_FALSE(map.find(999).has_value());
    }

    SECTION("robin-hood-like probing integrates cleanly") {
        ProbingTestMap<RobinHoodLikeProbing> map;

        for (int i = 0; i < 10; ++i) {
            map.insert(i, i * 100);
        }

        for (int i = 0; i < 10; ++i) {
            REQUIRE(map.find(i) == i * 100);
        }

        map.remove(5);
        REQUIRE_FALSE(map.find(5).has_value());

        map.insert(15, 1500);
        REQUIRE(map.find(15) == 1500);
    }

    SECTION("custom user-defined probing strategy works") {
        ProbingTestMap<CustomZigZagProbing> map;

        for (int i = 0; i < 8; ++i) {
            map.insert(i, i + 1);
        }

        for (int i = 0; i < 8; ++i) {
            REQUIRE(map.find(i) == i + 1);
        }

        // Must not infinite loop
        REQUIRE_FALSE(map.find(12345).has_value());
    }
}

TEST_CASE("operator[] inserts default value and returns reference", "[operator]") {
    HashMap<int, int, CollisionPolicy::Probing> map;

    map[42] += 5;
    map[42] += 7;

    auto res = map.find(42);
    REQUIRE(res.has_value());
    REQUIRE(*res == 12);
}

TEST_CASE("operator[] handles many inserts and rehashes", "[operator][stress]") {
    HashMap<int, int, CollisionPolicy::Probing> map;

    constexpr int N = 10'000;

    for (int i = 0; i < N; ++i) {
        map[i] += 1;
    }

    for (int i = 0; i < N; ++i) {
        auto res = map.find(i);
        REQUIRE(res.has_value());
        REQUIRE(*res == 1);
    }
}

struct ZeroHash {
    size_t operator()(int) const noexcept { return 0; }
};

using CollidingMap = HashMap<
    int,
    int,
    CollisionPolicy::Probing,
    ZeroHash>;

TEST_CASE("operator[] works under extreme collisions", "[operator][collision][stress]") {
    CollidingMap map;

    constexpr int N = 500;

    for (int i = 0; i < N; ++i) {
        map[i] += i;
    }

    for (int i = 0; i < N; ++i) {
        auto res = map.find(i);
        REQUIRE(res.has_value());
        REQUIRE(*res == i);
    }
}

TEST_CASE("operator[] reuses tombstones correctly", "[operator][tombstone]") {
    HashMap<int, int, CollisionPolicy::Probing> map;

    map[1] += 10;
    map[2] += 20;
    map[3] += 30;

    map.remove(2);
    REQUIRE_FALSE(map.find(2).has_value());

    map[4] += 40; // should reuse tombstone

    REQUIRE(map.find(1) == 10);
    REQUIRE(map.find(3) == 30);
    REQUIRE(map.find(4) == 40);
}

TEST_CASE("operator[] works after mass deletion", "[operator][tombstone][stress]") {
    HashMap<int, int, CollisionPolicy::Probing> map;

    constexpr int N = 200;

    for (int i = 0; i < N; ++i) {
        map[i] = i;
    }

    for (int i = 0; i < N; ++i) {
        map.remove(i);
    }

    for (int i = 0; i < N; ++i) {
        map[i] += 1;
    }

    for (int i = 0; i < N; ++i) {
        REQUIRE(map.find(i) == 1);
    }
}

TEST_CASE("operator[] returns stable reference", "[operator][reference]") {
    HashMap<int, int, CollisionPolicy::Probing> map;

    int &ref = map[7];
    ref = 99;

    REQUIRE(map.find(7) == 99);
}

TEST_CASE("operator[] works with chaining policy", "[operator][chaining]") {
    HashMap<int, int, CollisionPolicy::Chaining> map;

    for (int i = 0; i < 1000; ++i) {
        map[i] += 2;
    }

    for (int i = 0; i < 1000; ++i) {
        REQUIRE(map.find(i) == 2);
    }
}
