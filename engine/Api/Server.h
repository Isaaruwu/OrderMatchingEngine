#pragma once
#include <drogon/HttpAppFramework.h>

#include <ixwebsocket/IXNetSystem.h>
#include <spdlog/spdlog.h>
#include <iostream>
#include <memory>
#include <thread>
#include <chrono>

#include "../Config/Config.h"
#include "../WebSocket/WebSocketClient.h"
#include "../Utils/IEndpointProvider/BinanceEndpointProvider.h"
#include "../Orderbook/Orderbook.h"

#include "../Order/Order.h"
#include "../Trade/Trade.h"
#include "../MatchingStrategy/PriceTime/PriceTimeMatching.h"

class Server {
public:
    void run();
};