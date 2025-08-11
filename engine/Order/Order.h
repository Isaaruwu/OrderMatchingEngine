#pragma once

#include "../Utils/using.h"


enum class OrderSide {
    Buy,
    Sell
};


enum class OrderType {
    Limit,
    Market
};

enum class OrderStatus {
    FullyFilled,
    PartiallyFilled,
    Canceled,
    Waiting
};


enum class TimeInForce {
    GTC, // Good Till Cancelled
    IOC, // Immediate Or Cancel
    FOK  // Fill Or Kill
};


class Order {
public:
    Order(OrderId id, OrderType type, OrderSide side, Price price, Quantity quantity, TimeInForce tif)
        : id_(id),
          type_(type),
          side_(side),
          price_(price),
          quantity_(quantity),
          remaining_(quantity),
          tif_(tif) {}

    OrderId getId() const;
    OrderSide getSide() const;
    Price getPrice() const;
    Quantity getQuantity() const;
    OrderType getType() const;
    Quantity getRemainingQuantity() const;
    TimeInForce getTif() const;
    OrderStatus getStatus() const;

    bool isFilled() const;

    void fill(Quantity quantity);
    void setStatus(const OrderStatus& status);

private:
    OrderId id_;
    OrderType type_;
    OrderSide side_;
    TimeInForce tif_;
    Price price_;
    Quantity quantity_;
    Quantity remaining_;
    OrderStatus status_ = OrderStatus::Waiting;
};