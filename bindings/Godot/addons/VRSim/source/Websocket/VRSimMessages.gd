extends Node

class_name VRSimMessages

class Pose:
	static func create(msg) -> Pose:
		var p : Vector3 = VRSimMessages.fromGazeboV3(VRSimMessages.MsgToV3(msg["position"]))
		#orientation.normalized()
		var orientation : Quaternion = VRSimMessages.fromGazeboQ(
			VRSimMessages.MsgToQ(msg["orientation"])
			).normalized()
		#var orientation := Quaternion.IDENTITY
		#orientation = orientation.normalized()
		#p = orientation * p * orientation.inverse()
		var t : Transform3D = Transform3D(Basis(orientation),p)
		#t = t.scaled(Vector3.ONE)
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
		#var quat : Quaternion
		#quat.x = msg["pose"]["orientation"]["x"]
		#quat.y = msg["pose"]["orientation"]["y"]
		#quat.z = msg["pose"]["orientation"]["z"]
		#quat.w = msg["pose"]["orientation"]["w"]
		#quat = Quaternion(Vector3.RIGHT, 1.5708) * quat
		#var pos : Vector3
		#pos.x = msg["pose"]["position"]["x"]
		#pos.y = msg["pose"]["position"]["y"]
		#pos.z = msg["pose"]["position"]["z"]
		#pos = pos.rotated(Vector3.RIGHT, -1.5708)
		#if msg["right"]:
			#print("Right ", msg["pose"]["orientation"])
		#else:
			#print("Left ", msg["pose"]["orientation"])
		var quat : Quaternion = VRSimMessages.MsgToQ(msg["pose"]["orientation"])
		var pos : Vector3 = VRSimMessages.MsgToV3(msg["pose"]["position"])
		handState.pose = Transform3D(Basis(quat),pos).orthonormalized()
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
	return obj

static func toGazeboQ(obj : Quaternion) -> Quaternion:
	return obj.normalized()

static func toGazeboT(obj : Transform3D):
	return obj.orthonormalized()

static func MsgToV3(msg, default : Vector3 = Vector3.ZERO) -> Vector3:
	if msg == null:
		return default
	var x = float(msg["x"])
	var y = float(msg["y"])
	var z = float(msg["z"])
	if is_inf(x) or is_inf(y) or is_inf(z):
		return default
	return Vector3(x,y,z)

static func MsgToV2(msg, default : Vector2 = Vector2.ZERO) -> Vector2:
	if msg == null:
		return default
	return Vector2(msg["x"],msg["y"])

static func MsgToQ(msg, default : Quaternion = Quaternion.IDENTITY) -> Quaternion:
	if msg == null:
		return default
	return Quaternion(msg["x"],msg["y"],msg["z"],msg["w"])

static func fromGazeboV3(obj : Vector3) -> Vector3:
	return obj

#var _offset2 = Quaternion(Vector3.RIGHT, -1.5708)
static func fromGazeboQ(obj : Quaternion) -> Quaternion:
	return obj.normalized()

static func fromGazeboT(obj : Transform3D):
	return obj.orthonormalized()


#static func toGazeboV3(obj: Vector3) -> Vector3:
	#return obj.rotated(Vector3.RIGHT, 1.5708)
#
##var _offset1 = Quaternion(Vector3.RIGHT, 1.5708)
#static func toGazeboQ(obj : Quaternion) -> Quaternion:
	#return Quaternion(Vector3.RIGHT, 1.5708) * obj
#
#static func toGazeboT(obj : Transform3D):
	#return obj.rotated(Vector3.RIGHT, 1.5708)
#
#static func MsgToV3(msg, default : Vector3 = Vector3.ZERO) -> Vector3:
	#if msg == null:
		#return default
	#return Vector3(msg["x"],msg["y"],msg["z"])
#
#static func MsgToV2(msg, default : Vector2 = Vector2.ZERO) -> Vector2:
	#if msg == null:
		#return default
	#return Vector2(msg["x"],msg["y"])
#
#static func MsgToQ(msg, default : Quaternion = Quaternion.IDENTITY) -> Quaternion:
	#if msg == null:
		#return default
	#return Quaternion(msg["x"],msg["y"],msg["z"],msg["w"])
#
#static func fromGazeboV3(obj : Vector3) -> Vector3:
	#return obj.rotated(Vector3.RIGHT, -1.5708)
#
##var _offset2 = Quaternion(Vector3.RIGHT, -1.5708)
#static func fromGazeboQ(obj : Quaternion) -> Quaternion:
	#return Quaternion(Vector3.RIGHT, -1.5708) * obj
#
#static func fromGazeboT(obj : Transform3D):
	#return obj.rotated(Vector3.RIGHT, -1.5708)

static func TransformToMsg(obj : Transform3D, _name : String):
	var msg : Dictionary
	#var msg := PoseMsg.Pose.new()
	var _v := VRSimMessages.toGazeboV3(obj.origin)
	var _q := VRSimMessages.toGazeboQ(obj.basis.get_rotation_quaternion())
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

static func TransformArrayToMsg(arr : Array[Transform3D], names : Array[String],msg:Dictionary = {}, container:String ="poses"):
	msg[container] = []
	for i in range(len(arr)):
		var t : Transform3D = arr[i]
		var _name :String= names[i]
		t = t.orthonormalized()
		msg[container].append(VRSimMessages.TransformToMsg(t,_name))
	return msg
