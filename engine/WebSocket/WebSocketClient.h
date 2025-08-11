#pragma once
#include <memory>
#include <string>
#include <functional>
#include <ixwebsocket/IXWebSocket.h>
#include <future>
#include <vector>

#include "../Utils/IObserver/IObserver.h"
#include "../Utils/IEndpointProvider/IEndpointProvider.h"


class WebSocketClient {
public:
    explicit WebSocketClient(std::shared_ptr<IEndpointProvider> provider);
   
    void registerObserver(std::shared_ptr<IObserver> observer);
    void notifyObservers(const std::string& msg);

    void connect();
    void subscribe();
    void setCallBack();
    bool isConnected();

    ~WebSocketClient();

private:
    std::promise<bool> connectedPromise_;
    std::future<bool> connectedFuture_;

    std::unique_ptr<ix::WebSocket> webSocket_;
    std::vector< std::shared_ptr<IObserver>> observers_;

    std::shared_ptr<IEndpointProvider> provider_;
};