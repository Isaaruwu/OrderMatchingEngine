#pragma once
#include <string>

#include "IEndpointProvider.h"
#include "../../Config/Config.h"


class BinanceEndpointProvider : public IEndpointProvider {
public:
    explicit BinanceEndpointProvider(std::string symbol)
        : symbol_(std::move(symbol)) {}

    std::string shortDepth() const;
    std::string shortTrades() const;

    std::string depth() const override;
    std::string trades() const override;
    std::string depthSnapshot(const int& limit) const override;
    
    std::string streamAll() const override;
    std::string streamDepth() const override;

    std::string symbol() const override;

    std::string subscribeAll() const override;
    std::string subscribeOne(const std::string& streamSuffix) const override;

    ~BinanceEndpointProvider();

protected:
    std::string subscribeRequest(const std::string& streams) const override;

private:
    std::string symbol_;

    const std::string WS_BASE_URL = Config::BinanceWSBaseURL();
    const std::string API_BASE_URL = Config::BinanceAPIBaseURL();

    const std::string RAW = "/ws/";
    const std::string DEPTH_SUFFIX = "@depth";
    const std::string TRADE_SUFFIX = "@trade";
};