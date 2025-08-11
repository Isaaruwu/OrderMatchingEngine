#include <chrono>

#include "Trade.h"


TradeId Trade::getId() const { return id_; }


Price Trade::getPrice() const { return price_; }


Quantity Trade::getQuantity() const { return quantity_; }


std::string Trade::getTimestamp() const {
    std::time_t time = std::chrono::system_clock::to_time_t(timestamp_);
    char buffer[26];
    ctime_s(buffer, sizeof(buffer), &time);
    return std::string(buffer);
}