#pragma once

#include <vector>

#include "../IMatchingStrategy.h"
#include "../../Orderbook/OrderBook.h"


class ProRataMatching : public IMatchingStrategy {
public:
	std::vector<Trade> match(std::shared_ptr<Orderbook>& orderbook, Order& order) override;
	
	template<typename T>
	std::vector<Trade> matchPerSide(T bookSide, Order order);
};
