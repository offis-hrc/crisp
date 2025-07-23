#ifndef VRGAZEBO_SUBSCRIBER_HH
#define VRGAZEBO_SUBSCRIBER_HH
// ----------------------------------------------
//          Subscription Struct
// the datastructure describes the subscription of a user to
// a topic, it holds information on:
//      - if the connection is throttled
//      - when the last send message was
//      - stores the message when it can not be send yet
//      - type of receiver
//          - Protobuf
//          - Json 
// ----------------------------------------------

#include <string>
#include <vector>
#include <memory>
#include <chrono>

#include <ixwebsocket/IXWebSocket.h>
#include "Crisp/Websocket/UserConfig.hpp"
#include "Router.pb.h"

typedef std::shared_ptr<vrsim::msgs::Router> RouterMessagePtr;

struct Throttle {
	RouterMessagePtr lastMsg = nullptr;
	bool isThrottled = true;
	std::chrono::milliseconds waitPeriodMilli;
	std::chrono::high_resolution_clock::time_point lastSend;
};

enum MessageType {
    Protobuf,
    Json
};

struct Subscriber {
    int ClientID;
    std::string endpoint;
    Throttle throttle;
    MessageType type = Protobuf;
    bool paused = false;
};

typedef std::vector<std::shared_ptr<Subscriber>> SubscriberList; 
typedef std::shared_ptr<SubscriberList> SubscriberListPtr; 

#endif