#ifndef VRGAZEBO_USER_CONFIG_HH
#define VRGAZEBO_USER_CONFIG_HH

#include <string>
#include <ixwebsocket/IXWebSocket.h>
#include <ixwebsocket/IXWebSocketServer.h>
#include "Crisp/Websocket/Subscription.hpp"
#include "Router.pb.h"


enum InteractionType {
	SPECTATOR = 0,
	PARTICIPANT = 1
};
enum EncodingType {
    PROTOBUF,
    JSON,
};

struct UserConfig {
    UserConfig (
        const int ID,
        // ix::WebSocket& socket,
        std::shared_ptr<ix::ConnectionState> connectionState)
        : ID(ID), connectionState(connectionState) {};
    
    int ID;
    std::string userName;
    // ix::WebSocket& socket;
    std::shared_ptr<ix::ConnectionState> connectionState;
    // SubscriberList subscriptions;
    std::vector<std::string> subscribedTopics;


    // string of 3d dae or obj model files, seperated with :, all models will be spawned
    // under an actor with this userName as the name
    // TODO rework to include multiple models
    InteractionType interactionType = InteractionType::PARTICIPANT;

    bool connected = true;
    bool inVR = false;
    Throttle throttle;
    EncodingType messageType = EncodingType::JSON;
};

typedef std::shared_ptr<UserConfig> UserConfigPtr;

#endif