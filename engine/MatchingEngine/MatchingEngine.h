#pragma once

#include <memory>

#include "../Orderbook/OrderBook.h"
#include "../MatchingStrategy/IMatchingStrategy.h"
#include "../Order/Order.h"
#include "../Trade/Trade.h"


class MatchingEngine {
public:
	static void setStrategy(std::unique_ptr<IMatchingStrategy>& strategy);

	static std::vector<Trade> submitOrder(std::shared_ptr<Orderbook>& orderbookSnapshot, Order& order);

private:
	static void cancelOrder(Order& order);
	static void executeTrades(std::shared_ptr<Orderbook>& orderbook, const std::vector<Trade>& trades, Order& order);
	static void processTrades(std::shared_ptr<Orderbook>& orderbookSnapshot, const std::vector<Trade>& trades, Order& order);

	static void logTrades(std::vector<Trade>& trades);

	static std::unique_ptr<IMatchingStrategy> strategy_;
	static std::vector<Order> orderLog_;
};