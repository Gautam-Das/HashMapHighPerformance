#include "hashmap.cpp"
#include "workload.cpp"
#include <cassert>
#include <chrono>
#include <string>
#include <unordered_map>

struct Agg {
    uint64_t volume = 0;
    uint64_t px_volume = 0; // sum(price * shares)
};

struct CustomHash2 {
    uint16_t operator()(uint32_t x) const noexcept {
        switch (x) {
        case 4278101:
            return 0;
        case 17480:
            return 1;
        case 5789782:
            return 2;
        case 5789251:
            return 3;
        case 5067585:
            return 4;
        case 5329236:
            return 5;
        case 4936269:
            return 6;
        case 4411983:
            return 7;
        case 4476485:
            return 8;
        case 4543060:
            return 9;
        case 4409419:
            return 10;
        case 5326657:
            return 11;
        case 5784641:
            return 12;
        case 4806221:
            return 13;
        case 5723219:
            return 14;
        case 4541528:
            return 15;
        case 21584:
            return 16;
        case 4342082:
            return 17;
        case 5853267:
            return 18;
        case 5194837:
            return 19;
        case 5196110:
            return 20;
        case 4412489:
            return 21;
        case 4669776:
            return 22;
        case 4737358:
            return 23;
        case 4674128:
            return 24;
        case 5458244:
            return 25;
        case 4869706:
            return 26;
        case 4543044:
            return 27;
        case 4937027:
            return 28;
        case 5393989:
            return 29;
        case 4475975:
            return 30;
        case 4544087:
            return 31;
        case 5195859:
            return 32;
        case 4473170:
            return 33;
        case 5521731:
            return 34;
        case 20299:
            return 35;
        case 5067604:
            return 36;
        case 4805698:
            return 37;
        case 86:
            return 38;
        case 20301:
            return 39;
        case 5789269:
            return 40;
        case 5852238:
            return 41;
        case 5920346:
            return 42;
        case 4673109:
            return 43;
        case 4540241:
            return 44;
        case 5918017:
            return 45;
        case 4998734:
            return 46;
        case 4476225:
            return 47;
        case 4276823:
            return 48;
        case 4473936:
            return 49;
        case 5197385:
            return 50;
        case 19276:
            return 51;
        case 4736852:
            return 52;
        case 5652819:
            return 53;
        case 5128532:
            return 54;
        case 4672595:
            return 55;
        case 4278084:
            return 56;
        case 5394263:
            return 57;
        case 5259585:
            return 58;
        case 4539206:
            return 59;
        case 5002068:
            return 60;
        case 5131342:
            return 61;
        case 19528:
            return 62;
        case 5129538:
            return 63;
        case 5525071:
            return 64;
        case 4806228:
            return 65;
        case 5002052:
            return 66;
        case 4478542:
            return 67;
        case 5655640:
            return 68;
        case 4608845:
            return 69;
        case 5788757:
            return 70;
        case 5066584:
            return 71;
        case 84:
            return 72;
        case 16706:
            return 73;
        case 5199700:
            return 74;
        case 5197639:
            return 75;
        case 4342337:
            return 76;
        case 5527380:
            return 77;
        case 5265744:
            return 78;
        case 4347203:
            return 79;
        case 5522241:
            return 80;
        case 16966:
            return 81;
        case 4673348:
            return 82;
        case 5067860:
            return 83;
        case 4607316:
            return 84;
        case 4412227:
            return 85;
        case 4738387:
            return 86;
        case 21837:
            return 87;
        case 5527381:
            return 88;
        case 5462081:
            return 89;
        case 4343619:
            return 90;
        case 4933965:
            return 91;
        case 5524564:
            return 92;
        case 5002069:
            return 93;
        default:
            return 94;
        }
    }
};

struct CustomHash1 {
    auto operator()(uint32_t x) const noexcept {
        return std::hash<uint32_t>{}(x) % 4028;
    }
};

struct CustomHash3 {
    auto operator()(uint32_t x) const noexcept {
        return x % 4028;
    }
};

void run_benchmark() {
    auto trades = load_trades_csv("data.csv");

    using gonomap_t1 = HashMap<symbol_t, Agg, CollisionPolicy::Probing, CustomHash1>;

    gonomap_t1 gono_map1;

    for (const auto &t : trades) {
        auto &a = gono_map1[t.symbol];
        a.volume += t.shares;
        a.px_volume += uint64_t(t.shares) * t.price;
    }

    using gonomap_t2 = HashMap<symbol_t, Agg, CollisionPolicy::Probing, CustomHash2>;

    gonomap_t2 gono_map2;

    for (const auto &t : trades) {
        auto &a = gono_map2[t.symbol];
        a.volume += t.shares;
        a.px_volume += uint64_t(t.shares) * t.price;
    }

    using gonomap_t3 = HashMap<symbol_t, Agg, CollisionPolicy::Probing, CustomHash3>;

    gonomap_t3 gono_map3;

    for (const auto &t : trades) {
        auto &a = gono_map3[t.symbol];
        a.volume += t.shares;
        a.px_volume += uint64_t(t.shares) * t.price;
    }

    // std::cout << gono_map1.max_collisions() << std::endl;
    // std::cout << gono_map2.max_collisions() << std::endl;
    // std::cout << gono_map3.max_collisions() << std::endl;
}

int main(void) {
    for (int i = 0; i < 100'000; i++) {
        run_benchmark();
    }
}