
#include <spdlog/spdlog.h>

#include "Order.h"


OrderId Order::getId() const { return id_; }


OrderSide Order::getSide() const { return side_; }


Price Order::getPrice() const { return price_; }


Quantity Order::getQuantity() const { return quantity_; }


OrderType Order::getType() const { return type_; }


Quantity Order::getRemainingQuantity() const { return remaining_; }


TimeInForce Order::getTif() const { return tif_; }


OrderStatus Order::getStatus() const { return status_; }


bool Order::isFilled() const { return getRemainingQuantity() == 0; }



void Order::setStatus(const OrderStatus& status) { status_ = status; }


void Order::fill(Quantity quantity) {
	if (quantity > getRemainingQuantity()) {
		spdlog::error("[{}] Order cannot be filled for more than remaining quantity", getId());
		throw std::logic_error("Failed to fill order");
	}

	remaining_ -= quantity;
}
