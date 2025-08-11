#pragma once
#include <memory>
#include <drogon/WebSocketController.h>
#include <spdlog/spdlog.h>

#include "../Order/Order.h"
#include "../Orderbook/OrderBook.h"
#include "../MatchingEngine/MatchingEngine.h"
#include "../WebSocket/WebSocketClient.h"

using namespace drogon;

class EngineController : public drogon::WebSocketController<EngineController> {
public:
    virtual void handleNewMessage(const WebSocketConnectionPtr&,
        std::string&&,
        const WebSocketMessageType&) override;

    virtual void handleNewConnection(const HttpRequestPtr&,

        const WebSocketConnectionPtr&) override;
    virtual void handleConnectionClosed(const WebSocketConnectionPtr&) override;

    void subscribe(const WebSocketConnectionPtr& conn, const std::string& symbol);
    void unsubscribe(const WebSocketConnectionPtr& conn, const std::string& symbol);
    void placeOrder(const WebSocketConnectionPtr& conn, const json& symbol);

    OrderType parseOrderType(const std::string& typeStr) const;
    OrderSide parseOrderSide(const std::string& sideStr) const;
    TimeInForce parseTimeInForce(const std::string& tifStr) const;
    std::unique_ptr<IMatchingStrategy> createMatchingStrategy(const std::string& strategyStr) const;
    
    WS_PATH_LIST_BEGIN
        WS_PATH_ADD("/orderbook");
    WS_PATH_LIST_END

private:
    static std::set<WebSocketConnectionPtr> clients_;
    static std::mutex clients_mutex_;

    static std::unordered_map<std::string, std::shared_ptr<Orderbook>> symbolToOrderbooks;
    static std::unordered_map<std::string, std::shared_ptr<WebSocketClient>> symbolToClients;
};
