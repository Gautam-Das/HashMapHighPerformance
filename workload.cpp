#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using symbol_t = uint32_t;

struct Trade {
    symbol_t symbol;
    uint32_t shares;
    uint32_t price;
};

inline symbol_t pack_symbol(const char *s) {

    symbol_t x = 0;
    std::memcpy(&x, s, std::min(std::strlen(s), static_cast<size_t>(3)));
    // std::cout << s << " " << x << "\n";
    return x;
}

std::vector<Trade> load_trades_csv(const std::string &path) {
    std::vector<Trade> trades;
    trades.resize(1000);
    std::ifstream file(path);
    std::string line;

    // skip header
    std::getline(file, line);

    size_t i = 0;

    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string symbol;
        uint32_t shares, price;

        std::getline(ss, symbol, ',');
        ss >> shares;
        ss.ignore(1);
        ss >> price;

        trades[i] = Trade(pack_symbol(symbol.c_str()),
                          shares,
                          price);

        i++;
    }
    return trades;
}
