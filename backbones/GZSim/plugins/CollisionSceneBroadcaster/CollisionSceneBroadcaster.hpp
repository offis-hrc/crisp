#pragma once

#include <gz/sim/System.hh>
#include <ignition/msgs.hh>
#include <gz/transport.hh>
#include <gz/math.hh>
#include <gz/sim.hh>

#include "SceneBroadcasterPrivate.hpp"

namespace VRSimPlugin
{

class CollisionSceneBroadcaster :
    public gz::sim::System,
    public gz::sim::ISystemConfigure,
    public gz::sim::ISystemPostUpdate
    // public gz::sim::ISystemReset,
{
public:

    CollisionSceneBroadcaster() : System(), dataPtr(std::make_unique<SceneBroadcasterPrivate>()){}

    /// Documentation inherited
    void Configure(const gz::sim::Entity &_entity,
                            const std::shared_ptr<const sdf::Element> &_sdf,
                            gz::sim::EntityComponentManager &_ecm,
                            gz::sim::EventManager &_eventMgr);

    // Documentation inherited
    void PostUpdate(const gz::sim::UpdateInfo &_info,
                const gz::sim::EntityComponentManager &_ecm);

//     // Documentation inherited
//     void Reset(const gz::sim::UpdateInfo &_info,
//                         gz::sim::EntityComponentManager &_ecm);

private: std::unique_ptr<SceneBroadcasterPrivate> dataPtr;

};
}