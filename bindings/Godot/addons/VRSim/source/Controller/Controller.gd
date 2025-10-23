#@tool
extends Node3D

class_name Controller

# =================================
#		Controller
# =================================
# This is the base class for the VR controllers
# It sets the Animation state based on the input, starts the 
# setup for both the Hand Model and Ghost model and it sends the
# HandState Msg to Gazebo with a frequency of 24Hz 

# The Ghost Model is the hand following the VR Controller and handeling interactions

# The Hand Model represents the simulated Hand in Gazebo, its position is synchronized with 
# Gazebo and thus incorporates collision with Models

@export var controller : XRController3D
var trackerHand : XRPositionalTracker.TrackerHand
@export var is_right : bool = false
var side = "left"

@onready var ghostModelRoot : Node3D = $GhostModel
@onready var ghostModelMesh : MeshInstance3D

@onready var handModelRoot : Node3D = $HandModel

@onready var interaction : Node3D = $GhostModel/Interaction

@export var grip_action : String = "grip"
@export var trigger_action : String = "trigger"
@export var joystick_action : String = "primary"
var trigger : float = 0
var grip : float = 0
var joystick : Vector2 = Vector2.ZERO
var trigger_pressed : bool = false
var grip_pressed : bool = false

var _offset_rotation := Transform3D.IDENTITY

var bones : Array[BoneAttachment3D]

@export var id : int = -1

#@export var debug_do : bool: 
	#set(value): debug_spawn()
#
#func debug_spawn():
	#var skel :Skeleton3D= $HandModel/Armature/Skeleton3D
	#for child in skel.get_children():
		#if child is not MeshInstance3D:
			#skel.remove_child(child)
	#for idx in range(1,skel.get_bone_count()):
		#var b = BoneAttachment3D.new()
		#var n = skel.get_bone_name(idx)
		#b.bone_idx = idx
		#b.bone_name = skel.get_bone_name(idx)
		#skel.add_child(b)
		#b.set_owner(self)
		#b.name = skel.get_bone_name(idx)

func _ready():
	trackerHand = controller.get_tracker_hand()
	ghostModelMesh = ghostModelRoot.find_children("*", "MeshInstance3D",true,false)[0]
	ghostModelMesh.visible = true

	if is_right:
		side = "right" 

	_offset_rotation = _offset_rotation.rotated(Vector3.RIGHT,deg_to_rad(-90))
	for child in $GhostModel/Armature/Skeleton3D.get_children():
		if child is BoneAttachment3D:
			bones.append(child)
	
	#print("Offset rot-> ", _offset_rotation.basis.get_euler())

	#var ts :Array[Transform3D] = []
	#var names :Array[String] = []
	#var side = "left"
	#if is_right:
		#side = "right"
	#for b in skel.get_bone_count():
		#var t = skel.get_bone_global_pose(b)
		#var n = skel.get_bone_name(b)
		#ts.append(_offset_rotation.inverse() * t)
		#names.append("vrsim_0_mocap_"+side+"_" + n)
#
	#var msg = {"model" : "vrsim_0_mocap_" + side}
	#msg = VRSimMessages.TransformArrayToMsg(ts,names,msg,"bones")
	#poses["rest"] = msg
	#var s = JSON.stringify(poses)
	#var file : FileAccess
	#file = FileAccess.open("hand_"+side+".json", FileAccess.WRITE)
	#file.store_string(s)

var last_activation :=Time.get_ticks_msec()
var wait_period = 1000.0/12.0

#@onready var skel = $GhostModel/Armature/Skeleton3D
#var poses = {"rest"  :{}, "poses":[]}
#func _debug_save():
	#var ts :Array[Transform3D] = []
	#var names :Array[String] = []
	#var side = "left"
	#if is_right:
		#side = "right"
	#for b in skel.get_bone_count():
		#var t = skel.get_bone_global_pose(b)
		#var n = skel.get_bone_name(b)
		#ts.append(_offset_rotation.inverse() * t)
		#names.append("vrsim_0_mocap_"+side+"_" + n)
#
	#var msg = {"model" : "vrsim_0_mocap_" + side}
	#msg = VRSimMessages.TransformArrayToMsg(ts,names,msg,"bones")
	#
	#msg["time"] = Time.get_ticks_msec()
	#poses["poses"].append(msg)
	#var s = JSON.stringify(poses)
	#var file : FileAccess
	#file = FileAccess.open("hand_"+side+".json", FileAccess.WRITE)
	#file.store_string(s)

#var strength = 0
#func _input(event):
	#if event is InputEventKey:
		#if event.keycode == KEY_UP:
			#strength += 0.05
		#elif event.keycode == KEY_DOWN:
			#strength -= 0.1
	#strength = clampf(strength,-0.11,1)
	#if strength > 0:
		#trigger = strength

func _send_skeleton():
	#print("Send skeleton")
	var ts :Array[Transform3D] = []
	var names :Array[String] = []
	for bone in bones:
		#var t = bone.global_transform.rotated(Vector3.RIGHT ,1.5709).rotated(Vector3.UP ,PI)
		ts.append(_offset_rotation.inverse() * bone.global_transform)
		names.append("mocap_" + bone.name)
	
	var msg = {"model" : "vrsim"}
	msg = VRSimMessages.TransformArrayToMsg(ts,names,msg,"bones")
	VRSimSocket.send("Skeleton/Set", msg)
	#
	#if not is_right:
		#print(msg)
	#
func _physics_process(delta):
	_get_input()
	
	# With this the GhostModel cant move where the Hand Model cant move
	# This prevents interaction with objects out of reach for the simulated hand
	ghostModelRoot.global_transform = controller.global_transform
		
	_set_animation()

	if Time.get_ticks_msec() - last_activation >= wait_period:
		last_activation = Time.get_ticks_msec() 
		call_deferred("_send_hand_state")#_send_hand_state()
		
		_send_skeleton()
		#_debug_save()


func _set_animation():
	if trigger_pressed:
		ghostModelRoot.find_child("AnimationTree").set("parameters/Base/blend_amount", trigger)
		ghostModelRoot.find_child("AnimationTree").set("parameters/Grip/blend_amount", trigger)
		handModelRoot.find_child("AnimationTree").set("parameters/Base/blend_amount", trigger)
		handModelRoot.find_child("AnimationTree").set("parameters/Grip/blend_amount", trigger)
	elif grip_pressed:
		ghostModelRoot.find_child("AnimationTree").set("parameters/Base/blend_amount", grip)
		ghostModelRoot.find_child("AnimationTree").set("parameters/Point/blend_amount", grip)
		handModelRoot.find_child("AnimationTree").set("parameters/Base/blend_amount", grip)
		handModelRoot.find_child("AnimationTree").set("parameters/Point/blend_amount", grip)
	else:
		ghostModelRoot.find_child("AnimationTree").set("parameters/Base/blend_amount", 0)
		ghostModelRoot.find_child("AnimationTree").set("parameters/Grip/blend_amount", 0)
		ghostModelRoot.find_child("AnimationTree").set("parameters/Point/blend_amount", 0)
		handModelRoot.find_child("AnimationTree").set("parameters/Base/blend_amount", 0)
		handModelRoot.find_child("AnimationTree").set("parameters/Grip/blend_amount", 0)
		handModelRoot.find_child("AnimationTree").set("parameters/Point/blend_amount", 0)
		trigger = 0
		grip = 0

func _get_input():
	if controller:
		trigger = controller.get_float(trigger_action)
		grip = controller.get_float(grip_action)
		joystick = controller.get_vector2(joystick_action)
	
	trigger_pressed = trigger >= 0.05
	grip_pressed = grip >= 0.05
	
	trigger = clampf(trigger, 0, 1)
	grip = clampf(grip, 0, 1)
	
	#Debugger.log("Trigger {0}, Gripper {1}".format([trigger,grip]))

func _get_full_path(node : Node3D):
	if node == null:
		return
		
		
	#if mujoco
	#var obj_name = node.name
	#Debugger.log("Getting Full path of "+ obj_name)
	if not node.name.ends_with("_shape"):
		Debugger.log("something wrong getting full path")
		return
		# should always be true
	
	var root = node.get_parent_node_3d()
	if not root is InteractableBody3D:
		Debugger.log("{0} is not Interactable Body 3D".format([root]),Debugger.LOG_LEVEL.ERROR)

	
	var geom = root._shape2collision[node.name]
	#Debugger.log("Geom found: {0}".format([geom]))
	var p :String = root.get_path_to(geom)
	var _name = root.name + "::" +  p.replace("/","::")
	#Debugger.log("Path: {0}".format([_name]))
	return _name
	
	#Debugger.log("0: "+ obj_name)
	#obj_name = obj_name.substr(0,obj_name.length()-6)
	#Debugger.log("1: " + obj_name)
	#
	#
	#var root = node.get_parent_node_3d()
	#Debugger.log("2: " + root.name)
	#var body_node = root.find_child(obj_name,true,false)
	#Debugger.log("3:  " + body_node.name)
	#
	##if mujoco
	#var p :String = root.get_path_to(body_node)
	##else
	#Debugger.log("4: "+ p)
	
	#var p :String = root.get_path_to(body_node.get_parent_node_3d())
	
	
	#Debugger.log("5:  " + _name)
	
	#return _name

func _send_hand_state():
	# Fields to set:
	#bool right = 2;
	#Pose pose = 3;
	#bool grabbing = 4;
	#string grabedObject = 5;
	#Pose anchor = 6;
	
	#var t = global_transform * msg.transform

	var pose_t = _offset_rotation.inverse() * controller.global_transform
	#if VROrigin != null:
	#pose_t = _offset_rotation.inverse() * pose_t
	
	#if (not is_right):
		#print(pose_t.origin)
	
	# TODO change interaction to signals, so that a interactable object could implement
	# custom middleware logic
	
	if self.id == -1 and VRSimSocket.clientID != -1 :
		self.id = VRSimSocket.clientID
	
	var msg = {
		"userID" : self.id,
		"right" : is_right,
		"pose" : VRSimMessages.TransformToMsg(pose_t, "hand"),
		"anchor" : VRSimMessages.TransformToMsg(interaction.grabPoint.global_transform,"grabPoint")
	}
	msg["grabbing"] = interaction.is_grabbing
	if interaction.is_grabbing:
		msg["grabedObject"] = _get_full_path(interaction.grabed_object)#.name
		#Debugger.log("Grabbing {0} -> {1}".format([interaction.grabed_object.name,msg["grabedObject"]]))
	else:
		msg["grabedObject"] = ""
	
	#print(msg)
	VRSimSocket.send("Hand/Set", msg)
