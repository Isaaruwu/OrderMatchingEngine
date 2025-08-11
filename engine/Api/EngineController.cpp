#include <thread>
#include <chrono>

#include "EngineController.h"

#include "../Utils/JSONParser/JsonParser.h"
#include "../WebSocket/WebSocketClient.h"
#include "../Utils/IEndpointProvider/BinanceEndpointProvider.h"
#include "../Utils/EventDispatcher/EventDispatcher.h"
#include "../MatchingEngine/MatchingEngine.h"
#include "../MatchingStrategy/IMatchingStrategy.h"
#include "../MatchingStrategy/PriceTime/PriceTimeMatching.h"
#include "../MatchingStrategy/ProRata/ProRataMatching.h"
#include "../Utils/Helper/Helper.h"


std::set<WebSocketConnectionPtr> EngineController::clients_;
std::mutex EngineController::clients_mutex_;

std::unordered_map<std::string, std::shared_ptr<Orderbook>> EngineController::symbolToOrderbooks;
std::unordered_map<std::string, std::shared_ptr<WebSocketClient>> EngineController::symbolToClients;


void EngineController::handleNewConnection(const HttpRequestPtr& req,
    const WebSocketConnectionPtr& conn) {
    spdlog::warn("New WebSocket connection established");

    {
        std::lock_guard<std::mutex> lock(clients_mutex_);
        clients_.insert(conn);
    }
}


void EngineController::handleNewMessage(const WebSocketConnectionPtr& conn, std::string&& message, const WebSocketMessageType& type) {
    if (type != WebSocketMessageType::Text) return;

    spdlog::warn("Received: {}", message);
    json jmsg = JsonParser::jsonParse(message);
    const std::string msgType = jmsg["type"];

    static const std::unordered_map<std::string, std::function<void(EngineController*, const WebSocketConnectionPtr&, const json&)>> handlers = {
        {"subscribe", [](EngineController* self, const WebSocketConnectionPtr& conn, const json& jmsg) {
            self->subscribe(conn, Helper::toLower(jmsg["symbol"]));
        }},
        {"unsubscribe", [](EngineController* self, const WebSocketConnectionPtr& conn, const json& jmsg) {
            self->unsubscribe(conn, Helper::toLower(jmsg["symbol"]));
        }},
        {"order", [](EngineController* self, const WebSocketConnectionPtr& conn, const json& jmsg) {
            self->placeOrder(conn, jmsg);
        }}
    };

    auto it = handlers.find(msgType);
    if (it != handlers.end()) {
        it->second(this, conn, jmsg);
    }
    else {
        spdlog::error("Unknown message type: {}", msgType);
    }
}

void EngineController::subscribe(const WebSocketConnectionPtr& conn, const std::string& symbol) {
    EventDispatcher::instance().subscribe(symbol, [conn](const std::string&, const std::string& jsonUpdate) {
        if (conn && conn->connected()) {
            conn->send(jsonUpdate);
        }
    });

    if (symbolToOrderbooks.find(symbol) != symbolToOrderbooks.end()) {
        spdlog::warn("Orderbook already exists for symbol {}, using cache", symbol);
        return;
    }

    std::shared_ptr<IEndpointProvider> provider = std::make_shared<BinanceEndpointProvider>(symbol);
    std::shared_ptr<WebSocketClient> client = std::make_shared<WebSocketClient>(provider);
    std::shared_ptr<Orderbook> orderbook = std::make_shared<Orderbook>(provider);
    
    symbolToOrderbooks[symbol] = orderbook;
    symbolToClients[symbol] = client;
    
    symbolToClients[symbol]->registerObserver(symbolToOrderbooks[symbol]);
    symbolToClients[symbol]->connect();

    spdlog::info("Added new orderbook for {}", symbol);
}

void EngineController::unsubscribe(const WebSocketConnectionPtr& conn, const std::string& symbol) {
    spdlog::info("Unsubscribing from {}", symbol);
}

void EngineController::placeOrder(const WebSocketConnectionPtr& conn, const json& order) {
    std::string symbol = order["symbol"];

    const OrderId id = order["id"];
    const OrderType type = parseOrderType(order["orderType"]);
    const OrderSide side = parseOrderSide(order["side"]);
    const Price price = order["price"];
    const Quantity quantity = order["quantity"];
    const TimeInForce tif = parseTimeInForce(order["tif"]);
    
    Order orderObj(id, type, side, price, quantity, tif);
    spdlog::warn(order["strategy"]);
    std::unique_ptr<IMatchingStrategy> strategy = createMatchingStrategy(order["strategy"]);
    MatchingEngine::setStrategy(strategy);
    std::vector<Trade> trades = MatchingEngine::submitOrder(symbolToOrderbooks[symbol], orderObj);
    std::string jsonStr = Helper::tradeToJson(trades).dump();
    EventDispatcher::instance().publish(symbol, jsonStr);
}


void EngineController::handleConnectionClosed(const WebSocketConnectionPtr& conn) {
    spdlog::warn("WebSocket connection closed.");
}



OrderType EngineController::parseOrderType(const std::string& typeStr) const {
    static const std::unordered_map<std::string, OrderType> map = {
        {"limit", OrderType::Limit},
        {"market", OrderType::Market}
    };
    auto it = map.find(Helper::toLower(typeStr));
    return (it != map.end()) ? it->second : OrderType::Market;
}


OrderSide EngineController::parseOrderSide(const std::string& sideStr) const {
    static const std::unordered_map<std::string, OrderSide> map = {
        {"buy", OrderSide::Buy},
        {"sell", OrderSide::Sell}
    };
    auto it = map.find(Helper::toLower(sideStr));
    return (it != map.end()) ? it->second : OrderSide::Buy;
}


TimeInForce EngineController::parseTimeInForce(const std::string& tifStr) const {
    static const std::unordered_map<std::string, TimeInForce> map = {
        {"fok", TimeInForce::FOK},
        {"ioc", TimeInForce::IOC},
        {"gtc", TimeInForce::GTC}
    };
    auto it = map.find(Helper::toLower(tifStr));
    return (it != map.end()) ? it->second : TimeInForce::GTC;
}


std::unique_ptr<IMatchingStrategy> EngineController::createMatchingStrategy(const std::string& strategyStr) const {
    static const std::unordered_map<std::string, std::function<std::unique_ptr<IMatchingStrategy>()>> map = {
        {"ptm", []() { return std::make_unique<PriceTimeMatching>(); }},
        {"prorata", []() { return std::make_unique<ProRataMatching>(); }}
    };
    auto it = map.find(Helper::toLower(strategyStr));
    return (it != map.end()) ? it->second() : std::make_unique<PriceTimeMatching>();
}
