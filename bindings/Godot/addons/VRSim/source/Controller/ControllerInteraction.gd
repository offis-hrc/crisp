extends Node3D

class_name ControllerInteraction

# =================================
#	Controller Interaction
# =================================
# This script handles the Grabbing Logic for the 
# Controller Scene

@export var grip_action : String = "grip"
@export var trigger_action : String = "trigger"
@export var joystick_action : String = "primary"

@onready var interactionArea :Area3D = $CloseInteraction
var maxAlpha : int = 80
@onready var interactionVisual :MeshInstance3D = $CloseInteractionVisual

@onready var positionNode : Node3D = $Position
@onready var rotationNode : Node3D = $Position/Rotation
@onready var grabPoint : Node3D = $Position/Rotation/RefferencPose
var grabed_object :  Node3D
var closest_object : Node3D
var grabed_obj_last_position : Vector3 = Vector3.ZERO
var controller :XRController3D 
var trackerHand : XRPositionalTracker.TrackerHand

var trigger : float = 0
var grip : float = 0
var joystick : Vector2 = Vector2.ZERO
var trigger_pressed : bool = false
var grip_pressed : bool = false

var is_grabbing : bool = false

var start_dist :float = 0

@export var threshold : float = 0.9

@export var dampening : float = 60

var last_closest : Node3D = null

@export var is_right := false


# ==========================
# Setup for this Node
# ==========================

func _ready():		
	set_physics_process(false)
	controller = get_parent().get_parent().controller
	trackerHand = get_parent().get_parent().trackerHand
	set_physics_process(true)

# ==========================
# Input Handeling
# ==========================


func _get_input():
	if controller:
		trigger = controller.get_float(trigger_action)
		grip = controller.get_float(grip_action)
		joystick = controller.get_vector2(joystick_action)
		
	trigger_pressed = trigger >= 0.05
	grip_pressed = grip >= 0.05
	
	trigger = clampf(trigger, 0, 1)
	grip = clampf(grip, 0, 1)

	#_set_interaction_visibility(trigger)

# ==========================
# Interaction Logic
# ==========================

var temp_toggle = false

func _physics_process(delta):
	_get_input()
	
	closest_object = _get_closest()
	#if trackerHand == 2:
		#Debugger.log("[Right Hand] closes " + str(closest_object))
		#
	#if Input.is_key_pressed(KEY_SPACE):
		#trigger = 1.0
	#else:
		#trigger = 0.
	
	#var hover_possible : bool = trigger_pressed and closest_object != null
	var hover_possible = true
	var grab_possible : bool= trigger >= threshold and closest_object != null
	#print(grab_possible)
	#grabed_object = _get_closest()
	#if t:
		#t.get_parent_node_3d()
		#print(t.get_parent_node_3d().name)
	#if Input.is_action_just_pressed("ui_accept"):
		#temp_toggle = not temp_toggle
	#
	#if temp_toggle and closest_object != null:
		#grab_possible = true
	
	#print(is_grabbing)
	
	# FIXME Temp disabled
	if is_grabbing:
		_process_grabing(grab_possible, hover_possible)
	else:
		_process_not_grabbing(grab_possible, hover_possible)


func _process_grabing(grab_possible, hover_possible):
	# Sanity check, if the distance between the object and the 
	# hand is very far in comparision to the start of the grab it will be 
	# forcefully released
	var dist = global_position.distance_to(grabed_object.global_position)
	if (not trigger_pressed or dist >= start_dist * 20):
		_handle_stop()
		return

	_handle_move()


func _process_not_grabbing(grab_possible, hover_possible):

	if not interactionArea.has_overlapping_bodies():
		last_closest = null
		SignalBus.cnt_hover_stop.emit(is_right)

	# no we only consider scenaros where we are not grabbing
	if grab_possible:
		_handle_start()
	elif hover_possible:
		last_closest = closest_object
		if last_closest == null:
			return
		# FIXME hover
		SignalBus.cnt_hover_stop.emit(is_right)
		SignalBus.cnt_hover_start.emit(is_right,last_closest)

func _get_closest() ->  Node3D:
	var body : Node3D = interactionArea.getClosest()
	if body == null:
		return null
	return body
	
func _handle_start():
	Debugger.log("Starting Grab: "+ closest_object.name)
	if closest_object == null:
		return
	grabed_object = closest_object
	is_grabbing = true
	
	positionNode.global_transform = grabed_object.global_transform
	start_dist = global_position.distance_to(grabed_object.global_position)
	
	SignalBus.cnt_hover_stop.emit(is_right)
	SignalBus.cnt_grab_stop.emit(is_right)
	SignalBus.cnt_grab_start.emit(is_right,grabed_object)
	#SignalBus.grab_start.emit(trackerHand, grabed_object)
	
func _handle_stop():
	is_grabbing = false
	
	positionNode.transform = Transform3D.IDENTITY
	rotationNode.transform = Transform3D.IDENTITY
	
	SignalBus.cnt_grab_stop.emit(is_right)
	#SignalBus.grab_stop.emit(trackerHand, grabed_object)
	grabed_object = null

# FIXME This is currently not implemented in Gazebo
func _handle_move():
	return
	if joystick.is_zero_approx():
		return
	
	rotationNode.rotate_z(joystick.y/dampening)
	rotationNode.rotate_y(-joystick.x/dampening)
	#SignalBus.grab_move.emit(trackerHand, grabPoint)


func _set_interaction_visibility(val :float= 0):
	val = clampf(val,0.0,1.0)
	var alpha = maxAlpha * val
	interactionVisual.get_active_material(0).albedo_color.a = alpha
