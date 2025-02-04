extends Node

class_name VRSimMessages

class Pose:
	static func create(msg) -> Pose:
		var p : Vector3 = VRSimMessages.fromGazeboV3(VRSimMessages.MsgToV3(msg["position"]))
		var orientation : Quaternion = VRSimMessages.fromGazeboQ(VRSimMessages.MsgToQ(msg["orientation"]))
		var t : Transform3D = Transform3D(Basis(orientation),p)
		var pose : Pose = Pose.new()
		pose.name = msg["name"]
		pose.transform = t
		return pose
		
	static func create_array(msg) -> Array[Pose]:
		var arr : Array[Pose] = []
		for pose in msg["poses"]:
			arr.append(Pose.create(pose))
		return arr
	
	var name : String
	var transform : Transform3D

class HandState:
	static func create(msg) -> HandState:
		var handState : HandState = HandState.new()
		handState.pose = Transform3D(
			Basis(
				VRSimMessages.fromGazeboQ(VRSimMessages.MsgToQ(msg["pose"]["orientation"]))),
				VRSimMessages.fromGazeboV3(VRSimMessages.MsgToV3(msg["pose"]["position"]))
			)
		handState.id = msg["userID"]
		handState.right = msg["right"]
		return handState
	
	var id : int
	var right : bool
	var pose : Transform3D
	var grabbing : bool
	var grabedObject : String
	var anchor : Transform3D

# -----------------------------------------
# Messages
# -----------------------------------------

static func toGazeboV3(obj: Vector3) -> Vector3:
	return obj.rotated(Vector3.RIGHT, 1.5708)

#var _offset1 = Quaternion(Vector3.RIGHT, 1.5708)
static func toGazeboQ(obj : Quaternion) -> Quaternion:
	return Quaternion(Vector3.RIGHT, 1.5708) * obj

static func toGazeboT(obj : Transform3D):
	return obj.rotated(Vector3.RIGHT, 1.5708)

static func MsgToV3(msg, default : Vector3 = Vector3.ZERO) -> Vector3:
	if msg == null:
		return default
	return Vector3(msg["x"],msg["y"],msg["z"])

static func MsgToV2(msg, default : Vector2 = Vector2.ZERO) -> Vector2:
	if msg == null:
		return default
	return Vector2(msg["x"],msg["y"])

static func MsgToQ(msg, default : Quaternion = Quaternion.IDENTITY) -> Quaternion:
	if msg == null:
		return default
	return Quaternion(msg["x"],msg["y"],msg["z"],msg["w"])

static func fromGazeboV3(obj : Vector3) -> Vector3:
	return obj.rotated(Vector3.RIGHT, -1.5708)

#var _offset2 = Quaternion(Vector3.RIGHT, -1.5708)
static func fromGazeboQ(obj : Quaternion) -> Quaternion:
	return Quaternion(Vector3.RIGHT, -1.5708) * obj

static func fromGazeboT(obj : Transform3D):
	return obj.rotated(Vector3.RIGHT, -1.5708)

static func TransformToMsg(obj : Transform3D, _name : String):
	var msg : Dictionary
	#var msg := PoseMsg.Pose.new()
	var _v := VRSimMessages.toGazeboV3(obj.origin)
	var _q := VRSimMessages.toGazeboQ(Quaternion(obj.basis))
	msg["name"] = _name
	msg["position"] = {}
	msg["position"]["x"] = _v.x
	msg["position"]["y"] = _v.y
	msg["position"]["z"] = _v.z
	msg["orientation"] = {}
	msg["orientation"]["x"] = _q.x
	msg["orientation"]["y"] = _q.y
	msg["orientation"]["z"] = _q.z
	msg["orientation"]["w"] = _q.w
	return msg

static func TransformArrayToMsg(arr : Array[Transform3D], names : Array[String]):
	var msg : Dictionary = {}
	msg["poses"] = []
	for i in range(len(arr)):
		var t : Transform3D = arr[i]
		var _name :String= names[i]
		t = t.orthonormalized()
		msg["poses"].append(VRSimMessages.TransformToMsg(t,_name))
	return msg
