# Backbone

A Backbone is implemented as a child class of `Backbone`. The parent class provides the receiving endpoints as virtual functions:

```c++
...
// Endpoint [Pose/Set]
virtual void setPose(UserConfigPtr user, std::shared_ptr<Pose> msg){};
// Endpoint [PoseArray/Set]
virtual void setPoseArray(UserConfigPtr user, std::shared_ptr<PoseArray> msg){};
...
```

and provides helper functions for the sending functions:

```c++
...
void publishPoseUpdate(std::shared_ptr<Pose> msg) {
	RouterMessagePtr outMsg = std::make_shared<Router>();
	std::string data;
	msg->SerializeToString(&data);
	outMsg->set_data(data);
	outMsg->set_endpoint("Pose/Get");
	m_manager->send(outMsg);
}
// Enpoint [PoseArray/Get]
void publishPoseArrayUpdate(std::shared_ptr<PoseArray> msg) {
	RouterMessagePtr outMsg = std::make_shared<Router>();
	std::string data;
	msg->SerializeToString(&data);
	outMsg->set_data(data);
	outMsg->set_endpoint("PoseArray/Get");
	m_manager->send(outMsg);
}
...
```

## MuJoCo Backbones

> [!IMPORTANT]
> Requires MuJoCo 3.2.5.

To use the MujoCo Backbone the plugin (backbones/MuJoCo/plugin) needs to be build and the shared library (libMJVRSimPlugin.so/MJVRSimPlugin.dll) needs to be moved to the mujoco_plugin library for the distribution used.
The Plugin needs to be included as an extension in the world xml
```xml
<mujoco model="example">
  <default>
    <geom rgba=".8 .6 .4 1"/>
  </default>

  <extension>
    <plugin plugin="mujoco.vrsim.websocket">
      <instance name="websocket">
        <config key="url" value="0.0.0.0"/>
        <config key="port" value="3003"/>
      </instance>
    </plugin>
  </extension>
  ...
```

The hand and body models are located under models/MuJoCo. The models provided are the (left/right)Hand/interaction.xml which are used for the button based interaction scheme and the (left/right)Hand/model_0.xml which are used for the visualizing the finger tracking. Furthermore the humanoid/humanoid_0.xml model is the mody representation.
For the model_0.xml and humanoid_0.xml have 3 versions with different IDs to allow up to 3 simultanious users, due to limitations we made seperate models for those, the only difference is the naming scheme "vrsim_0_..." -> vrsim_1_..." and models for further users can be made relatively easy.

To include the different models use:
**interaction.xml**  

For each user change the prefix and weld name from "vrsim_0_" to "vrsim_$n$_"

```xml

  <asset>
    <model name="LeftHand" file="vrsimmodels/MuJoCo/LeftHand/interaction.xml"/>
    <model name="RightHand" file="vrsimmodels/MuJoCo/RightHand/interaction.xml"/>
  </asset>

...

  <worldbody>
    <attach model="LeftHand" body="controller_left_mocap" prefix="vrsim_0_"/>
    <attach model="LeftHand" body="controller_left_collision" prefix="vrsim_0_"/>

    <attach model="RightHand" body="controller_right_mocap" prefix="vrsim_0_"/>
    <attach model="RightHand" body="controller_right_collision" prefix="vrsim_0_"/>
  </worldbody>

  <equality>
    <weld name="vrsim_0_hand_left"   body1="vrsim_0_controller_left_mocap" body2= "vrsim_0_controller_left_collision" torquescale="500"/>
    <weld name="vrsim_0_hand_right"   body1="vrsim_0_controller_right_mocap" body2= "vrsim_0_controller_right_collision" torquescale="500"/>
  </equality>

```

**Hand / Body representation**

The hand and body representation use the include feature respectivly

Include on or more body representations:  
```xml
  <include file="vrsimmodels/MuJoCo/humanoid/assets.xml"/>
  <include file="vrsimmodels/MuJoCo/humanoid/humanoid_0.xml"/>
  <include file="vrsimmodels/MuJoCo/humanoid/humanoid_1.xml"/>
```

Include the hand representations:  
```xml
  <include file="vrsimmodels/MuJoCo/RightHand/model_0.xml"/>
  <include file="vrsimmodels/MuJoCo/LeftHand/model_0.xml"/>
```