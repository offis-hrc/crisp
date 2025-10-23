#pragma once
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

/// Shared pointer to a Router protobuf message.
typedef std::shared_ptr<vrsim::msgs::Router> RouterMessagePtr;

/**
 * @struct Throttle
 * @brief Tracks message throttling for a websocket subscriber.
 *
 * Contains information necessary to control message sending frequency:
 * - `lastMsg`: last message that was attempted to be sent but blocked due to throtteling
 * - `isThrottled`: whether throttling is currently active
 * - `waitPeriodMilli`: minimum delay between messages
 * - `lastSend`: timestamp of the last successfully sent message
 */
struct Throttle {
	RouterMessagePtr lastMsg = nullptr;
	bool isThrottled = true;
	std::chrono::milliseconds waitPeriodMilli;
	std::chrono::high_resolution_clock::time_point lastSend;
};

/**
 * @enum MessageType
 * @brief Specifies the message encoding format for a subscriber.
 *
 * - `Protobuf`: messages are sent as Protobuf
 * - `Json`: messages are sent as JSON
 */
enum MessageType {
    PROTOBUF,
    JSON,
};

/**
 * @struct Subscriber
 * @brief Represents a user subscribed to a websocket topic.
 *
 * Contains information about the client, throttling, message type, and paused state:
 * - `ClientID`: unique identifier of the websocket client
 * - `endpoint`: the subscribed topic or endpoint
 * - `throttle`: controls message sending frequency
 * - `type`: message encoding format (Protobuf or JSON)
 * - `paused`: whether sending messages to this subscriber is temporarily paused
 */
struct Subscriber {
    int ClientID;
    std::string endpoint;
    Throttle throttle;
    MessageType type = Protobuf;
    bool paused = false;
};
/**
 * @typedef SubscriberList
 * @brief Container for multiple subscribers.
 */
typedef std::vector<std::shared_ptr<Subscriber>> SubscriberList; 
