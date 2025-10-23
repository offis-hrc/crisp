#pragma once
#include <string>
#include <ixwebsocket/IXWebSocket.h>
#include <ixwebsocket/IXWebSocketServer.h>
#include "Crisp/Websocket/Subscription.hpp"
#include "Router.pb.h"

/**
 * @enum InteractionType
 * @brief Defines the type of user interaction in the VR system.
 *
 * - `SPECTATOR`: User is observing only, no interaction in the simulation.
 * - `PARTICIPANT`: User actively participates and can affect the simulation.
 */
enum InteractionType {
	SPECTATOR = 0,
	PARTICIPANT = 1
};

/**
 * @struct UserConfig
 * @brief Stores configuration and connection state for a VR or websocket user.
 *
 * Represents a connected user and tracks their connection, subscriptions,
 * interaction type, and messaging behavior.
 *
 * @note Each user can subscribe to multiple topics and optionally receive
 * messages in Protobuf or JSON format.
 */
struct UserConfig {

    /**
     * @brief Constructs a UserConfig for a connected user.
     * @param ID Unique identifier for the user.
     * @param connectionState Shared pointer to the websocket connection state.
     */
    UserConfig (
        const int ID,
        std::shared_ptr<ix::ConnectionState> connectionState)
        : ID(ID), connectionState(connectionState) {};
    
    int ID; ///< Unique user identifier.

    /// Current websocket connection state.
    std::shared_ptr<ix::ConnectionState> connectionState;

    /// List of topics the user is subscribed to.
    std::vector<std::string> subscribedTopics;

    /**
     * @brief Type of interaction for this user.
     *
     * Defaults to PARTICIPANT. Determines whether the user actively
     * participates in the simulation or is just observing.
     */
    InteractionType interactionType = InteractionType::PARTICIPANT;

    /// Whether the user is currently connected.
    bool connected = true;

    /// Whether the user is currently in VR mode.
    bool inVR = false;

    /// Message throttling settings for this user.
    Throttle throttle;

    /// Preferred message encoding type for this user.
    MessageType messageType = MessageType::JSON;
};

/**
 * @typedef UserConfigPtr
 * @brief Shared pointer to a UserConfig instance.
 */
typedef std::shared_ptr<UserConfig> UserConfigPtr;