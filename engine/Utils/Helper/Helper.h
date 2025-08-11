#pragma once
#include <string>
#include <nlohmann/json.hpp>

#include "../using.h"
#include "../../Trade/Trade.h"

using json = nlohmann::json;

class Helper {
public:
    static std::string toUpper(const std::string& input);
    static std::string toLower(const std::string& input);
    static json orderbookToJson(const std::map<Price, Quantity, std::greater<>>& bids_,
        const std::map<Price, Quantity, std::less<>>& asks_);
    static json tradeToJson(const std::vector<Trade>& trades);

    // Unique per process might need to use boost for global
    static uint32_t uniqueId();
};