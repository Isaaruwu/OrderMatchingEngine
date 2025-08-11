#pragma once

#include <vector>

#include "../IMatchingStrategy.h"
#include "../../Orderbook/OrderBook.h"


class PriceTimeMatching : public IMatchingStrategy {
public:
	std::vector<Trade> match(std::shared_ptr<Orderbook>& orderbook, Order& order) override;

	template<typename T>
	static std::vector<Trade> matchPerSide(T bookSide, Order order);
};