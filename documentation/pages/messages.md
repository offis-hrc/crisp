# Messages

## Router

```protobuf
message Router {
  string endpoint = 1;
  bytes data = 2;
  int32 clientID =3;
}
```

## Config

```protobuf
message Config {
    map<string,string> configuration = 1;
}
```

## Request/Response

```protobuf
message Request {
    int32 id = 1;
    string type = 2;
    string ask = 3;
}

message Response {
    int32 id = 1;
    string type = 2;
    string answer = 3;
}
```

## Pose

```protobuf
message vector2 {
    float x = 1;
    float y = 2;
}

message vector3 {
    float x = 1;
    float y = 2;
    float z = 3;
}

message quaternion {
    float x = 1;
    float y = 2;
    float z = 3;
    float w = 4;
}

message Pose {
	string name = 1;
	vector3 position = 2;
    quaternion orientation = 3;
}

message PoseArray {
	repeated Pose poses = 1;
}
```

## Model

```protobuf
message Model {

  string name = 1;

  
  vector3 scale= 2;
  vector3 position = 3;
  quaternion orientation = 4;

  oneof geometry {
      BoxGeometry box = 5;
      CylinderGeometry cylinder = 6;
      CapsuleGeometry capsule = 15;
      SphereGeometry sphere = 7;
      PlaneGeometry plane = 8;
      MeshGeometry mesh = 9;
      EllipsoidGeometry elipsoid = 16;
  }
  bool empty = 10;
  
  // nested model structure is mirrored from simulation to vr
  repeated Model models = 11;
  
  // is_static denotes that a model should not move
  bool is_static = 12;
  
  // denotes that this model should be treated as a collision model only
  bool is_collision = 13;
  Material material = 14;
}

message ColorMsg {
  float r = 2;
  float g = 3;
  float b = 4;
  float a = 5;
}

message Material {
  ColorMsg ambient  = 1;
  ColorMsg diffuse  = 2;
  ColorMsg specular = 3;
  ColorMsg emissive = 4;
  bool lighting  = 5;
}

message Light {
  string name = 1;
  enum LightType
  {
    POINT       = 0;
    SPOT        = 1;
    DIRECTIONAL = 2;
  }
  LightType type = 2;

  vector3 position = 3;
  quaternion orientation = 4;
  ColorMsg diffuse  = 5;
  ColorMsg specular  = 6;
  vector3 direction  = 7;
  float range    = 8;
  bool cast_shadows   = 9;
}

message BoxGeometry {
    vector3 size = 1;
}

message CylinderGeometry {
  double radius  = 1;
  double length  = 2;
}

message CapsuleGeometry {
  double radius  = 1;
  double length  = 2;
}

message EllipsoidGeometry {
  double x = 1;
  double y = 2;
  double z = 3;
}

message SphereGeometry {
  double radius  = 1;
}

message PlaneGeometry {
  vector3 normal  = 1;
  vector2 size    = 2;
  float d         = 3;
}

message MeshGeometry {
  string filename = 1;
  vector3 scale  = 2;
}
```

## HandState

The `HandState` is intended to work as a uniform interface for multiple types of interaction styles. I.e. grabbing with a button press would set `grabbing` & `grabedObject` and a hand tracked interaction can set `skeleton` to send Bone poses to the backend. This bloats the message a bit but does not show any performance problems at the moment.

```protobuf
message HandState {
    int32 userID = 1;
    bool right = 2;
    Pose pose = 3;
    bool grabbing = 4;
    string grabedObject = 5;
    Pose anchor = 6;
    oneof skeleton {
        bool skeleton_null = 7;
        SkeletonPose skeleton_value = 8;
    }
}
```

## Scene

```protobuf
message Scene {
    repeated Model models = 1;
    repeated Light lights = 2;
}
```

## Skeleton

```protobuf
message BonePose {
    string bone = 1;
	vector3 position = 2;
    quaternion orientation = 3;
    bool global = 4;
}

message SkeletonPose {
    string model = 1;
    repeated BonePose bones = 2; 
}
```
