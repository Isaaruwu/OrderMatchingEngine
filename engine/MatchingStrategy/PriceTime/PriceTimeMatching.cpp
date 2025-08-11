
#include <vector>

#include "PriceTimeMatching.h"
#include "../../Utils/Helper/Helper.h"
#include "../../Trade/Trade.h"


std::vector<Trade> PriceTimeMatching::match(std::shared_ptr<Orderbook>& orderbook, Order& order) {
    std::vector<Trade> resultingTrades;

    auto bids = orderbook->getBids();
    auto asks = orderbook->getAsks();

    if (order.getSide() == OrderSide::Buy) {
        resultingTrades = matchPerSide(asks, order);
    }
    else {
        resultingTrades = matchPerSide(bids, order);
    }

    return resultingTrades;
}


template<typename T>
std::vector<Trade> PriceTimeMatching::matchPerSide(T side, Order order) {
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

        if (order.getType() != OrderType::Market && !isMatch(bookPrice))
            break;

        Quantity qty = std::min(order.getRemainingQuantity(), it->second);

        order.fill(qty);
        bookQty -= qty;

        Trade trade(Helper::uniqueId(), bookPrice, qty);
        trades.push_back(trade);

        if (bookQty == 0) {
            it = side.erase(it);
        }
        else {
            ++it;
        }

    }

    return trades;
}
