#pragma once

#include "../Utils/using.h"

#include <chrono>


class Trade {
public:
    Trade(TradeId id, Price price, Quantity quantity)
        : id_(id),
        price_(price),
        quantity_(quantity),
        timestamp_(std::chrono::system_clock::now()) {}

    TradeId getId() const;
    Price getPrice() const;
    Quantity getQuantity() const;
    std::string getTimestamp() const;


private:
    TradeId id_;
    Price price_;
    Quantity quantity_;
    std::chrono::system_clock::time_point timestamp_;
};