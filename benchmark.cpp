#include "hashmap.cpp"
#include "workload.cpp"
#include <cassert>
#include <chrono>
#include <unordered_map>
struct Agg {
    uint64_t volume = 0;
    uint64_t px_volume = 0; // sum(price * shares)
};

struct Result {
    std::chrono::_V2::system_clock::rep total_time;
    size_t operations;
};

struct CustomHash {
    auto operator()(uint32_t x) const noexcept {
        return x % 4028;
    }
};

void run_benchmark(Result &defaultResult, Result &gonoResult) {
    auto trades = load_trades_csv("data.csv");

    using defaultmap_t = std::unordered_map<symbol_t, Agg>;

    defaultmap_t default_map;

    using gonomap_t = HashMap<symbol_t, Agg, CollisionPolicy::Probing, CustomHash>;

    gonomap_t gono_map;

    using clock = std::chrono::steady_clock;

    auto t0 = clock::now();

    for (const auto &t : trades) {
        auto &a = default_map[t.symbol];
        a.volume += t.shares;
        a.px_volume += uint64_t(t.shares) * t.price;
    }

    auto t1 = clock::now();

    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();

    // std::cout << "unordered_map size: " << ns << " ns\n";
    // std::cout << "ops: " << trades.size() << "\n";
    // std::cout << "ns/op: " << double(ns) / trades.size() << "\n";

    defaultResult.operations += trades.size();
    defaultResult.total_time += ns;

    auto t2 = clock::now();

    for (const auto &t : trades) {
        auto &a = gono_map[t.symbol];
        a.volume += t.shares;
        a.px_volume += uint64_t(t.shares) * t.price;
    }

    auto t3 = clock::now();

    auto ns2 = std::chrono::duration_cast<std::chrono::nanoseconds>(t3 - t2).count();

    // std::cout << "HftHashMap time: " << ns2 << " ns\n";
    // std::cout << "ops: " << trades.size() << "\n";
    // std::cout << "ns/op: " << double(ns2) / trades.size() << "\n";

    gonoResult.operations += trades.size();
    gonoResult.total_time += ns2;

    // check equality
    for (const auto &x : default_map) {
        auto &y = gono_map[x.first];
        assert(x.second.px_volume == y.px_volume && x.second.volume == y.volume);
    }

    // std::cout << "max_collisions: " << gono_map.max_collisions() << std::endl;
}

// constexpr int N_tests = 10'000;
constexpr int N_tests = 10'000;

int main(void) {
    auto defaultResult = Result{};
    auto gonoResult = Result{};
    for (int i = 0; i < N_tests; i++) {
        run_benchmark(defaultResult, gonoResult);
    }

    std::cout << "-----------Final Result-------------" << "\n";

    std::cout << "unordered_map time: " << defaultResult.total_time << " ns\n";
    std::cout << "ops: " << defaultResult.operations << "\n";
    std::cout << "ns/op: " << double(defaultResult.total_time) / defaultResult.operations << "\n";

    std::cout << "HftHashMap time: " << gonoResult.total_time << " ns\n";
    std::cout << "ops: " << gonoResult.operations << "\n";
    std::cout << "ns/op: " << double(gonoResult.total_time) / gonoResult.operations << "\n";
}