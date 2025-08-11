#include <string>

#include "BinanceEndpointProvider.h"
#include "../Helper/Helper.h"
#include <spdlog/spdlog.h>

std::string BinanceEndpointProvider::shortDepth() const {
    return symbol_ + DEPTH_SUFFIX;
}


std::string BinanceEndpointProvider::shortTrades() const {
    return symbol_ + TRADE_SUFFIX;
}


std::string BinanceEndpointProvider::depth() const {
	return WS_BASE_URL + RAW + symbol_ + DEPTH_SUFFIX;
}


std::string BinanceEndpointProvider::trades() const {
    return WS_BASE_URL + RAW + symbol_ + TRADE_SUFFIX;
}


std::string BinanceEndpointProvider::depthSnapshot(const int& limit) const {
    return API_BASE_URL + R"(depth?symbol=)" + Helper::toUpper(symbol_) + R"(&limit=)" + std::to_string(limit);
}


std::string BinanceEndpointProvider::streamAll() const {
    return WS_BASE_URL + R"(stream?streams=)" + shortDepth() + R"(/)" + shortTrades();
}

std::string BinanceEndpointProvider::streamDepth() const {
    return WS_BASE_URL + R"(stream?streams=)" + shortDepth();
}


std::string BinanceEndpointProvider::symbol() const {
    return symbol_;
}


std::string BinanceEndpointProvider::subscribeAll() const {
    return subscribeRequest(shortDepth() + R"(,)" + shortTrades());
}


std::string BinanceEndpointProvider::subscribeOne(const std::string& suffix) const {
    return subscribeRequest(symbol_ + suffix);
}


std::string BinanceEndpointProvider::subscribeRequest(const std::string& stream) const {
    std::string method = R"("method":"SUBSCRIBE")";
    std::string params = R"("params": [")" + stream + R"("])";
    std::string id = R"("id": 1)";

    std::string separator = R"(,)";

    return R"({)" + method + separator + params + separator + id + R"(})";
}

BinanceEndpointProvider::~BinanceEndpointProvider() {
    spdlog::warn("DELETED");
}