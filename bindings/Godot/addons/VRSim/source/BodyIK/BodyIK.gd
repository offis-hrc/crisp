extends Node3D

class_name BodyIK

# =================================
#		Body Inverse Kinematics
# =================================
# This script performce simple upperbody IK.
# The Ik information is used to position Body Colliders in Gazebo


@onready var BoneHand_Right = $HandTarget_R
@onready var BoneHand_Left = $HandTarget_L
@onready var BodyRoot = $HeadTarget
@onready var HeadTarget = $HeadRotationTarget

@onready var HandLeftIK : SkeletonIK3D = $HeadTarget/Armature/Skeleton3D/HandLeftIK 
@onready var HandRightIK : SkeletonIK3D = $HeadTarget/Armature/Skeleton3D/HandRightIK 
@onready var HeadIK : SkeletonIK3D = $HeadTarget/Armature/Skeleton3D/HeadIK

@export var hmd_name = ""
@export var camera : Camera3D

@export var LeftHandTargetOverride : Node3D
@export var RightHandTargetOverride : Node3D

var _offset_rotation := Transform3D.IDENTITY

var bones : Array[BoneAttachment3D]

var last_activation :=Time.get_ticks_msec()
var wait_period = 1000.0/12.0

# FIXME TEMP
#var poses = [{}]

#func make_poses() -> Dictionary:
	#for bone in bones:

func _set_invisible(parent,value):
	for child in parent.get_children():
		if child is MeshInstance3D:
			child.visible = value
		_set_invisible(child,value)

@export var show_body : bool = false

func _ready():

	_set_invisible(self,show_body)
	
	_offset_rotation = _offset_rotation.rotated(Vector3.RIGHT,deg_to_rad(-90))
	
	for child in find_child("Skeleton3D").get_children():
		if child is BoneAttachment3D:
			bones.append(child)


	if LeftHandTargetOverride == null and RightHandTargetOverride == null:
		VRSimSocket.subscribe("Hand/Get", _onHandMsg)
	#socket.subscribe("PoseArray/Get", _onPoseArrayMsg)
	
	HandLeftIK.interpolation = 1
	HandLeftIK.start()
	HandRightIK.interpolation = 1
	HandRightIK.start()
	HeadIK.interpolation = 1
	HeadIK.stop()


var poses = {"rest":{},"poses":[]}

func _physics_process(delta: float) -> void:
	if Time.get_ticks_msec() - last_activation <= wait_period:
		return
	last_activation = Time.get_ticks_msec() 
	
	global_position = Vector3.ZERO
	
	var ts :Array[Transform3D] = []
	var names :Array[String] = []
	for bone in bones:
		#var t = bone.global_transform.rotated(Vector3.RIGHT ,1.5709).rotated(Vector3.UP ,PI)
		var gt = _offset_rotation.inverse() *global_transform * bone.global_transform
		ts.append(gt)
		#ts.append(_offset_rotation.inverse() * gt)
		names.append("mocap_" + bone.name)
	ts.append(_offset_rotation.inverse() * camera.global_transform)
	names.append("mocap_head")
	
	var msg = {"model" : "vrsim"}
	msg = VRSimMessages.TransformArrayToMsg(ts,names,msg,"bones")
	VRSimSocket.send("Skeleton/Set", msg)
	
	if LeftHandTargetOverride:
		BoneHand_Left.set_global_transform(LeftHandTargetOverride.global_transform)
	if RightHandTargetOverride:
		BoneHand_Right.set_global_transform(RightHandTargetOverride.global_transform)
	
	set_from_camera()


func set_from_camera():
	if not camera:
		return
	var p :Vector3 = camera.global_position
	var r :Vector3 = camera.global_rotation
	#if (abs(p.x) < 0.05 and abs(p.y) < 0.05):
		#HeadTarget.position = Vector3(p.x,0,p.y)
		#p = Vector3.ZERO
	#else:
		#HeadTarget.position = Vector3.ZERO
	if BodyRoot:
		BodyRoot.set_position(p)
		var br = BodyRoot.rotation
		BodyRoot.set_rotation(Vector3(br.x,r.y,br.z))
		
		
	#if HeadTarget:
		#HeadTarget.transform = camera.transform
	
func _onHandMsg(msg : VRSimMessages.HandState):
	#print(msg["userID"])
	if msg.id != VRSimSocket.clientID:
		return
		 
	if msg.right:
		BoneHand_Right.set_global_transform(msg.pose)
	else:
		BoneHand_Left.set_global_transform(msg.pose)
