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