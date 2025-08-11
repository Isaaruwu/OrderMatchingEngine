#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <numeric>
#include <spdlog/spdlog.h>

#include "ProRataMatching.h"
#include "../../Utils/Helper/Helper.h"
#include "../../Trade/Trade.h"

struct VirtualOrder {
    Quantity size;
    Quantity remaining;

    VirtualOrder(Quantity size_)
        : size(size_), remaining(size_) {}
};

std::vector<Trade> ProRataMatching::match(std::shared_ptr<Orderbook>& orderbook, Order& order) {
    std::vector<Trade> resultingTrades;


    if (order.getSide() == OrderSide::Buy) {
        auto asks = orderbook->getAsks();
        resultingTrades = matchPerSide(asks, order);
    }
    else {
        auto bids = orderbook->getBids();
        resultingTrades = matchPerSide(bids, order);
    }

    return resultingTrades;
}

std::vector<Quantity> splitQuantityRandomly(Quantity& totalQty, int& parts) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dist(0.0, totalQty);

    std::vector<Quantity> cuts;

    for (int i = 0; i < parts - 1; ++i) {
        cuts.push_back(dist(gen));
    }

    cuts.push_back(0);
    cuts.push_back(totalQty);

    std::sort(cuts.begin(), cuts.end());

    std::vector<Quantity> partitions;
    for (size_t i = 1; i < cuts.size(); ++i) {
        partitions.push_back(cuts[i] - cuts[i - 1]);
    }

    return partitions;
}


std::vector<VirtualOrder> generateVirtualOrders(Price& price, Quantity& totalQty) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dist(1, 5); // 1 to 5 order for same price level

    int numOrders = dist(gen);

    auto sizes = splitQuantityRandomly(totalQty, numOrders);

    std::vector<VirtualOrder> virtualOrders;
    for (int i = 0; i < numOrders; ++i) {
        virtualOrders.emplace_back(sizes[i]);
    }

    return virtualOrders;
}


template<typename T>
std::vector<Trade> ProRataMatching::matchPerSide(T side, Order order) {
    std::vector<Trade> trades;

    auto isMatch = [&](Price price) -> bool {
        if (order.getSide() == OrderSide::Buy)
            return price <= order.getPrice();
        else
            return price >= order.getPrice();
    };

    for (auto it = side.begin(); it != side.end() && !order.isFilled();) {
        Price bookPrice = it->first;
        Quantity& bookQty = it->second;

        Quantity qtyToFill = std::min(order.getRemainingQuantity(), bookQty);
        Quantity qtyRemainingAtLevel = qtyToFill;

        if (order.getType() != OrderType::Market && !isMatch(bookPrice))
            break;

        // Simulate virtual orders at the same price level
        std::vector<VirtualOrder> virtualOrders = generateVirtualOrders(bookPrice, bookQty);

        for (auto vit = virtualOrders.begin(); vit != virtualOrders.end() && qtyRemainingAtLevel > 0 && !order.isFilled(); ++vit) {
            double proportion = vit->remaining / bookQty;
            Quantity filledQty = proportion * qtyRemainingAtLevel;

            filledQty = std::min({ filledQty, qtyRemainingAtLevel, order.getRemainingQuantity() });

            if (filledQty <= 0.0)
                continue;

            order.fill(filledQty);
            vit->remaining -= filledQty;
            qtyRemainingAtLevel -= filledQty;

            Trade trade(Helper::uniqueId(), bookPrice, filledQty);
            trades.push_back(trade);
        }


        bookQty -= (qtyToFill - qtyRemainingAtLevel);

        if (bookQty == 0) {
            it = side.erase(it);
        }
        else {
            ++it;
        }
    }

    return trades;
}

