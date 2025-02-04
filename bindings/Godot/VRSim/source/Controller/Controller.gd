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


func _ready():
	trackerHand = controller.get_tracker_hand()
	ghostModelMesh = ghostModelRoot.find_children("*", "MeshInstance3D",true,false)[0]
	ghostModelMesh.visible = true

var last_activation :=Time.get_ticks_msec()
var wait_period = 1000.0/12.0

func _physics_process(delta):
	_get_input()
	
	# With this the GhostModel cant move where the Hand Model cant move
	# This prevents interaction with objects out of reach for the simulated hand
	ghostModelRoot.global_transform = controller.global_transform
		
	_set_animation()

	if Time.get_ticks_msec() - last_activation >= wait_period:
		last_activation = Time.get_ticks_msec() 
		call_deferred("_send_hand_state")#_send_hand_state()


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

func _send_hand_state():
	# Fields to set:
	#bool right = 2;
	#Pose pose = 3;
	#bool grabbing = 4;
	#string grabedObject = 5;
	#Pose anchor = 6;
	
	var msg = {
		"userID" : VRSimSocket.clientID,
		"right" : is_right,
		"pose" : VRSimMessages.TransformToMsg(controller.global_transform, "hand"),
		"anchor" : VRSimMessages.TransformToMsg(interaction.grabPoint.global_transform,"grabPoint")
	}
	msg["grabbing"] = interaction.is_grabbing
	if interaction.is_grabbing:
		msg["grabedObject"] = interaction.grabed_object.name
	else:
		msg["grabedObject"] = ""
	
	#print(msg["right"])
	
	VRSimSocket.send("Hand/Set", msg)
