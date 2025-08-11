#include <string>
#include <algorithm>
#include <cctype>
#include <atomic>

#include "Helper.h"

std::string Helper::toUpper(const std::string& input) {
    std::string result = input;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return std::toupper(c); });

    return result;
}


std::string Helper::toLower(const std::string& input) {
    std::string result = input;
    std::transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c) { return std::tolower(c); });

    return result;
}


json Helper::orderbookToJson(const std::map<Price, Quantity, std::greater<>>& bids_,
    const std::map<Price, Quantity, std::less<>>& asks_) {
    json j;

    for (const auto& [price, quantity] : bids_) {
        j["bids"].push_back({ {"price", price}, {"quantity", quantity} });
    }

    for (const auto& [price, quantity] : asks_) {
        j["asks"].push_back({ {"price", price}, {"quantity", quantity} });
    }

    return j;
}

json Helper::tradeToJson(const std::vector<Trade>& trades) {
    json j;

    for (const Trade& trade : trades) {
        j["trades"].push_back({
            {"id", trade.getId()},
            {"price", trade.getPrice()},
            {"quantity", trade.getQuantity()},
            {"timestamp", trade.getTimestamp()}
        });
    }

    return j;
}


uint32_t Helper::uniqueId() {
    static std::atomic<uint32_t> uniqueIdCounter{0};
    return ++uniqueIdCounter;
}
