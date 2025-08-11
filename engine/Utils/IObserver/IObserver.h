#pragma once
#include <string>

class IObserver {
public:
    virtual void onMessage(const std::string& message) = 0;
    virtual ~IObserver() = default;
};