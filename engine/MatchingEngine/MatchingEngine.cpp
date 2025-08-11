
#include <vector>
#include <memory>
#include <numeric>
#include <spdlog/spdlog.h>

#include "MatchingEngine.h"
#include "../Trade/Trade.h"
#include "../Utils/Helper/Helper.h"
#include "../Utils/EventDispatcher/EventDispatcher.h"


std::unique_ptr<IMatchingStrategy> MatchingEngine::strategy_;
std::vector<Order> MatchingEngine::orderLog_;


void MatchingEngine::setStrategy(std::unique_ptr<IMatchingStrategy>& strategy) {
    strategy_ = std::move(strategy);
}


std::vector<Trade> MatchingEngine::submitOrder(std::shared_ptr<Orderbook>& orderbook, Order& order) {
	std::vector<Trade> resultingTrades = strategy_->match(orderbook, order);

    processTrades(orderbook, resultingTrades, order);

    logTrades(resultingTrades);
    return resultingTrades;
}


void MatchingEngine::executeTrades(std::shared_ptr<Orderbook>& orderbook, const std::vector<Trade>& trades, Order& order) {
    for (const Trade& trade : trades) {
        Price tradePrice = trade.getPrice();
        Quantity tradeQuantity = trade.getQuantity();

        orderbook->fillOrder(order.getSide(), tradePrice, tradeQuantity);
        order.fill(tradeQuantity);
    }
}


void MatchingEngine::processTrades(std::shared_ptr<Orderbook>& orderbook, const std::vector<Trade>& trades, Order& order) {
    Quantity filled = std::accumulate(
        trades.begin(),
        trades.end(),
        0.0,
        [](Quantity sum, const Trade& trade) {
            return sum + trade.getQuantity();
        }
    );

    if (filled == order.getQuantity()) {
        executeTrades(orderbook, trades, order);
        order.setStatus(OrderStatus::FullyFilled);
        orderLog_.push_back(order);
        return;
    }

    switch (order.getTif()) {
        case TimeInForce::FOK:
            cancelOrder(order);
            break;

        case TimeInForce::IOC:
            executeTrades(orderbook, trades, order);

            spdlog::warn("Order is IOC, canceling remaining");
            order.setStatus(OrderStatus::PartiallyFilled);
            orderLog_.push_back(order);
            break;

        case TimeInForce::GTC:
            executeTrades(orderbook, trades, order);

            orderbook->addOrder(order);

            spdlog::warn("Order is GTC, Adding remaining to orderbook");
            order.setStatus(OrderStatus::PartiallyFilled);
            orderLog_.push_back(order);
            break;

        default:
            break;
    }
}


void MatchingEngine::cancelOrder(Order& order) {
    spdlog::warn("Order [{}] was cancelled, due to Time In Force.", order.getId());

    order.setStatus(OrderStatus::Canceled);
    orderLog_.push_back(order);
}


void MatchingEngine::logTrades(std::vector<Trade>& trades) {
	for (Trade& trade : trades) {
		spdlog::info("\n[{}] Trade Info\n\tPrice: {}\n\tQuantity: {}", 
			trade.getId(), trade.getPrice(), trade.getQuantity());
	}
}
