#pragma once

#include <string>
#include <map>

#include "../Utils/JSONParser/JsonParser.h"

class OrderbookEvent {
public:
    explicit OrderbookEvent(const std::string& message);

    uint64_t firstUpdate;
    uint64_t finalUpdate;

    std::map<double, double, std::greater<>> bidsUpdate;
    std::map<double, double, std::less<>> asksUpdate;

private:
    void populateUpdateIds(const json& event);
    void populateUpdateBids(const json& event);
    void populateUpdateAsks(const json& event);
};