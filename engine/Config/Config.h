#pragma once
#include <string>

class Config {
public:
    static std::string BinanceWSBaseURL();
    static std::string BinanceAPIBaseURL();
    static std::string OrderbookSnapshotDir();

private:
    static std::string getEnv_(const char* var);
};