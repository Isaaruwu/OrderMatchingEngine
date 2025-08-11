
#include <spdlog/spdlog.h>
#include <cpr/cpr.h>

#include "Orderbook.h"
#include "../Config/Config.h"
#include "../Utils/JSONParser/JsonParser.h"
#include "../Utils/EventDispatcher/EventDispatcher.h"
#include "../Utils/Helper/Helper.h"


std::map<Price, Quantity, std::greater<>>& Orderbook::getBids() {
    return bids_;
}


std::map<Price, Quantity, std::less<>>& Orderbook::getAsks() {
    return asks_;
}


void Orderbook::bufferEvent(const OrderbookEvent& event) {
    std::lock_guard<std::mutex> lock(bufferMutex_);
    eventBuffer_.push_back(event);
}


void Orderbook::flushEvents() {
    std::lock_guard<std::mutex> lock(bufferMutex_);

    while (!eventBuffer_.empty()) {
        const OrderbookEvent& event = eventBuffer_.front();
        applyUpdate(event);
        eventBuffer_.pop_front();
    }
}


void Orderbook::applyUpdate(const OrderbookEvent& event) {
    if (event.finalUpdate < lastUpdateId_) return;

    if (event.firstUpdate > lastUpdateId_ + 1) {
        throw std::runtime_error("OrderBook Initialization failed");
    }

    for (auto const& [price, qty] : event.bidsUpdate) {
        if (qty == 0) {
            bids_.erase(price);
            continue;
        }
        bids_[price] = qty;
    }

    for (auto const& [price, qty] : event.asksUpdate) {
        if (qty == 0) {
            asks_.erase(price);
            continue;
        }
        asks_[price] = qty;
    }

    lastUpdateId_ = event.finalUpdate;
}


void Orderbook::applySnapshot() {
    std::string queryUrl = provider_->depthSnapshot(SNAPSHOT_LIMIT_QUERY);
    cpr::Response response = cpr::Get(cpr::Url{queryUrl});

    if (response.status_code != 200) {
        throw std::runtime_error("Failed to fetch snapshot");
    }

    json snapshot = JsonParser::jsonParse(response.text);

    bids_.clear();
    asks_.clear();

    populateBids(snapshot);
    populateAsks(snapshot);

    lastUpdateId_ = snapshot["lastUpdateId"];

}


void Orderbook::populateBids(json snapshot) {
    for (const auto& bid : snapshot["bids"]) {
        double price = std::stod(bid[0].get<std::string>());
        double quantity = std::stod(bid[1].get<std::string>());

        bids_[price] = quantity;
        spdlog::info("[Orderbook] Adding BID order price: {} quantity: {}", price, quantity);
    }
}


void Orderbook::populateAsks(json snapshot) {
    for (const auto& ask : snapshot["asks"]) {
        double price = std::stod(ask[0].get<std::string>());
        double quantity = std::stod(ask[1].get<std::string>());

        asks_[price] = quantity;
        spdlog::info("[Orderbook] Adding ASK order price: {} quantity: {}", price, quantity);
    }
}


void Orderbook::fillOrder(const OrderSide& orderside, const Price& price, const Quantity& quantity) {
    if (orderside == OrderSide::Buy) {
        auto it = asks_.find(price);
        if (it != asks_.end()) {
            it->second -= quantity;
            if (it->second == 0) {
                asks_.erase(it);
                spdlog::warn("Filled Orderbook outstanding bid");
            }
        }
        else {
            spdlog::error("Mismatch in orderbook and trade");
        }
    }
    else {
        auto it = bids_.find(price);
        if (it != bids_.end()) {
            it->second -= quantity;
            if (it->second == 0) {
                bids_.erase(it);
                spdlog::warn("Filled Orderbook outstanding ask");
            }
        }
        else {
            spdlog::error("Mismatch in orderbook and trade");
        }
    }
}


void Orderbook::addOrder(const Order& order) {
    if (order.getSide() == OrderSide::Buy) {
        auto [it, _] = bids_.try_emplace(order.getPrice(), 0);
        it->second += order.getRemainingQuantity();
    }
    else {
        auto [it, _] = asks_.try_emplace(order.getPrice(), 0);
        it->second += order.getRemainingQuantity();
    }
}


void Orderbook::syncOrderBook() {
    std::lock_guard<std::mutex> lock(bufferMutex_);

    if (eventBuffer_.empty()) {
        spdlog::warn("[Orderbook] No events to sync");
        return;
    }

    const OrderbookEvent& firstEvent = eventBuffer_.front();

    do {
        applySnapshot();
    } while (lastUpdateId_ < firstEvent.firstUpdate);


    auto it = eventBuffer_.begin();
    while (it != eventBuffer_.end()) {
        if (it->finalUpdate <= lastUpdateId_) {
            spdlog::debug("[Orderbook] Discarding buffered event: u={}", it->finalUpdate);
            it = eventBuffer_.erase(it);
        }
        else {
            break;
        }
    }

    if (!eventBuffer_.empty()) {
        const OrderbookEvent& firstValidEvent = eventBuffer_.front();
        if (lastUpdateId_ < firstValidEvent.firstUpdate || lastUpdateId_ > firstValidEvent.finalUpdate) {
            throw std::runtime_error("OrderBook sync validation failed");
        }
    }

    initialized_ = true;
}


void Orderbook::validateEvent(const OrderbookEvent& event) {
    if (event.finalUpdate < lastUpdateId_) {
        spdlog::warn("[Orderbook] Received stale event: u={}, local={}", event.finalUpdate, lastUpdateId_);
        return;
    }

    if (event.firstUpdate > lastUpdateId_ + 1) {
        spdlog::error("[Orderbook] Gap detected in incoming event: U={}, local={}, gap size={}",
            event.firstUpdate, lastUpdateId_, event.firstUpdate - lastUpdateId_ - 1);
        
        initialized_ = false;

        std::lock_guard<std::mutex> lock(bufferMutex_);
        eventBuffer_.clear();

        throw std::runtime_error("OrderBook gap detected - will restart synchronization");
    }

    if (event.firstUpdate > event.finalUpdate) {
        spdlog::error("[Orderbook] Invalid event: U={} > u={}", event.firstUpdate, event.finalUpdate);
        throw std::runtime_error("Invalid event received - U > u");
    }

    spdlog::debug("[Orderbook] Event validation passed: U={}, u={}, local={}",
        event.firstUpdate, event.finalUpdate, lastUpdateId_);
    
}

void Orderbook::notifyUpdate() {
    std::string jsonStr = Helper::orderbookToJson(bids_, asks_).dump();
    EventDispatcher::instance().publish(provider_->symbol(), jsonStr);
}

void Orderbook::onMessage(const std::string& message) {
    spdlog::warn("Updating Orderbook");
    OrderbookEvent event = OrderbookEvent(message);

    if (initialized_) { validateEvent(event); }

    bufferEvent(event);

    if (!initialized_) { syncOrderBook(); }

    flushEvents();
    notifyUpdate();
}


void Orderbook::writeSnapshotToCSV() {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    std::tm utc_tm;
    gmtime_s(&utc_tm, &time_t_now);

    std::stringstream timestamp;
    timestamp << std::put_time(&utc_tm, "%Y-%m-%dT%H_%M_%SZ");

    std::string filename = Config::OrderbookSnapshotDir() + timestamp.str() + ".csv";

    std::ofstream file(filename);

    if (!file.is_open()) {
        spdlog::error("[Orderbook] Failed to open file: [{}]", filename);
        return;
    }

    file << "side,price,quantity\n";

    for (const auto& [price, quantity] : bids_) {
        file << "bid," << price << "," << quantity << "\n";
        spdlog::warn("quantity: {}", quantity);
    }

    for (const auto& [price, quantity] : asks_) {
        file << "ask," << price << "," << quantity << "\n";
    }

    file.close();
}