#pragma once

#include <vector>

#include "../Orderbook/OrderBook.h"
#include "../Trade/Trade.h"
#include "../Order/Order.h"

class IMatchingStrategy {
public:
	virtual std::vector<Trade> match(std::shared_ptr<Orderbook>& orderbook, Order& order) = 0;
	virtual ~IMatchingStrategy() = default;
};