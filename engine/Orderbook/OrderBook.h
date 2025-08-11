#pragma once

#include <string>
#include <map>
#include <deque>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>

#include "OrderbookEvent.h"
#include "../Order/Order.h"
#include "../Utils/IObserver/IObserver.h"
#include "../Utils/IEndpointProvider/IEndpointProvider.h"
#include "../Utils/using.h"

using json = nlohmann::json;

class Orderbook : public IObserver {
public:
    Orderbook(std::shared_ptr<IEndpointProvider> provider) : provider_(std::move(provider)) {};

    void bufferEvent(const OrderbookEvent& event);
    void flushEvents();

    void applySnapshot();
    void applyUpdate(const OrderbookEvent& event);

    void fillOrder(const OrderSide& side, const Price& price, const Quantity& quantity);
    void addOrder(const Order& order);

    void writeSnapshotToCSV();
    void notifyUpdate();

    std::map<Price, Quantity, std::greater<>>& getBids();
    std::map<Price, Quantity, std::less<>>& getAsks();

    void onMessage(const std::string& message) override;

private:
    void validateEvent(const OrderbookEvent& event);
    void populateBids(json snapshot);
    void populateAsks(json snapshot);
    void syncOrderBook();

    std::vector< std::shared_ptr<IObserver>> observers_;

    std::map<Price, Quantity, std::greater<>> bids_;
    std::map<Price, Quantity, std::less<>> asks_;

    std::shared_ptr<IEndpointProvider> provider_;

    std::deque<OrderbookEvent> eventBuffer_;
    std::mutex bufferMutex_;

    uint64_t lastUpdateId_ = 0;
    bool initialized_ = false;
    const int SNAPSHOT_LIMIT_QUERY = 5000;
};