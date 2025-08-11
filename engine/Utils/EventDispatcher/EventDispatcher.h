#pragma once

#include <unordered_map>
#include <vector>
#include <string>
#include <functional>
#include <mutex>
#include <spdlog/spdlog.h>

class EventDispatcher {
public:
    using Callback = std::function<void(const std::string& symbol, const std::string& jsonUpdate)>;

    void subscribe(const std::string& symbol, Callback cb) {
        spdlog::info("Subscibed to symbol: {}", symbol);
        std::lock_guard<std::mutex> lock(mutex_);
        subscribers[symbol].push_back(std::move(cb));
    }

    void publish(const std::string& symbol, const std::string& jsonUpdate) {
        spdlog::info("Received publish req for {}", symbol);
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = subscribers.find(symbol);
        if (it != subscribers.end()) {
            for (const auto& cb : it->second) {
                cb(symbol, jsonUpdate);
            }
        }
    }

    static EventDispatcher& instance() {
        static EventDispatcher dispatcher;
        return dispatcher;
    }

private:
    std::unordered_map<std::string, std::vector<Callback>> subscribers;
    std::mutex mutex_;
};
