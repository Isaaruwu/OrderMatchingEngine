#include <ixwebsocket/IXNetSystem.h>
#include <spdlog/spdlog.h>
#include <iostream>
#include <memory>
#include <thread>
#include <chrono>

#include "Config/Config.h"
#include "WebSocket/WebSocketClient.h"
#include "Utils/IEndpointProvider/BinanceEndpointProvider.h"
#include "Orderbook/Orderbook.h"

#include "Order/Order.h"
#include "Trade/Trade.h"
#include "MatchingStrategy/PriceTime/PriceTimeMatching.h"
#include "Api/Server.h"

int main() {
	ix::initNetSystem();

	Server server;
	server.run();

	return 0;
}