#pragma once
#include <string>

class IEndpointProvider {
public:
    virtual std::string depth() const = 0;
    virtual std::string trades() const = 0;
    virtual std::string depthSnapshot(const int& limit) const = 0;

    virtual std::string streamAll() const = 0;
    virtual std::string streamDepth() const = 0;

    virtual std::string subscribeAll() const = 0;
    virtual std::string subscribeOne(const std::string& streamSuffix) const = 0;

    virtual std::string symbol() const = 0;

    virtual ~IEndpointProvider() = default;

protected:
    virtual std::string subscribeRequest(const std::string& streams) const = 0;
};