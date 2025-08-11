#include "Config.h"

#include <spdlog/spdlog.h>
#include <cstdlib>
#include <stdexcept>


std::string Config::BinanceWSBaseURL() {
    std::string url = getEnv_("BINANCE_WS_BASE_URL");
    spdlog::info("Binance WebSocket Base URL: [{}]", url);
    return url;
}


std::string Config::BinanceAPIBaseURL() {
    std::string url = getEnv_("BINANCE_API_BASE_URL");
    spdlog::info("Binance API Base URL: [{}]", url);
    return url;
}


std::string Config::OrderbookSnapshotDir() {
    std::string dir = getEnv_("ORDERBOOK_SNAPSHOT_DIR");
    spdlog::info("Orderbook Snapshot Directory: [{}]", dir);
    return dir;
}


std::string Config::getEnv_(const char* var) {
    char* buffer = nullptr;
    size_t len = 0;

    errno_t err = _dupenv_s(&buffer, &len, var);
    if (err || buffer == nullptr) {
        throw std::runtime_error(std::string("Environment variable not found: ") + var);
    }

    std::string value(buffer);
    free(buffer);

    return value;


}