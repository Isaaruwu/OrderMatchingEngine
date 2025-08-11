#include <ixwebsocket/IXNetSystem.h>
#include <ixwebsocket/IXWebSocket.h>
#include <ixwebsocket/IXUserAgent.h>
#include <spdlog/spdlog.h>
#include <spdlog/fmt/ostr.h>
#include <utility>

#include "WebSocketClient.h"
#include "../Config/Config.h"
#include "../Utils/JSONParser/JsonParser.h"


WebSocketClient::WebSocketClient(std::shared_ptr<IEndpointProvider> provider) : provider_(std::move(provider)) {
    connectedFuture_ = connectedPromise_.get_future();
    setCallBack();
}


void WebSocketClient::registerObserver(std::shared_ptr<IObserver> observer) {
    observers_.push_back(observer);
}


void WebSocketClient::notifyObservers(const std::string& msg) {
    for (std::shared_ptr<IObserver> obs : observers_) {
        obs->onMessage(msg);
    }
}


bool WebSocketClient::isConnected() {
    if (webSocket_) {
        return webSocket_->getReadyState() == ix::ReadyState::Open;
    }

    spdlog::error("[WebSocket] cannot get status of uninitialized socket");
    return false;
}


void WebSocketClient::setCallBack() {
	webSocket_ = std::make_unique<ix::WebSocket>();
    webSocket_->setUrl(provider_->streamDepth());

    webSocket_->setOnMessageCallback([this](const ix::WebSocketMessagePtr& msg) {
        if (msg->type == ix::WebSocketMessageType::Message) {
            spdlog::debug("[WebSocket] Received message: {}", msg->str);
            notifyObservers(msg->str);
        }
        else if (msg->type == ix::WebSocketMessageType::Open) {
            spdlog::info("[WebSocket] Connection established to Binance WebSocket");
            connectedPromise_.set_value(true);
        }
        else if (msg->type == ix::WebSocketMessageType::Error) {
            spdlog::error("[WebSocket] Failed to connect to Binance WebSocket");
            connectedPromise_.set_value(false);  // Or handle retry logic
        }
    });
}


void WebSocketClient::connect() {
    webSocket_->start();

    if (connectedFuture_.wait_for(std::chrono::seconds(10)) != std::future_status::ready || !connectedFuture_.get()) {
        spdlog::error("[WebSocket] Failed to connect to Binance");
        throw std::runtime_error("WebSocket connection failed");
    }
}


void WebSocketClient::subscribe() {
    if (!isConnected()) {
        std::string error("[WebSocket] Cannot subscribe before connection is established");
        return;
    }

    webSocket_->send(provider_->subscribeAll());
}


WebSocketClient::~WebSocketClient() {
    if (isConnected())
        webSocket_->stop();
}