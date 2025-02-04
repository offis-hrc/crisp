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
var grabed_object :  PhysicsBody3D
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

	_set_interaction_visibility(trigger)

# ==========================
# Interaction Logic
# ==========================

func _process(delta):
	_get_input()
	
	var hover_possible : bool = trigger_pressed and interactionArea.has_overlapping_bodies()
	var grab_possible : bool= trigger >= threshold and interactionArea.has_overlapping_bodies()
	
	if is_grabbing:
		_process_grabing(grab_possible, hover_possible)
	else:
		_process_not_grabbing(grab_possible, hover_possible)


func _process_grabing(grab_possible, hover_possible):
	# Sanity check, if the distance between the object and the 
	# hand is very far in comparision to the start of the grab it will be 
	# forcefully released
	var dist = global_position.distance_to(grabed_object.global_position)
	if (not trigger_pressed or dist >= start_dist * 4):
		_handle_stop()
		return

	_handle_move()


func _process_not_grabbing(grab_possible, hover_possible):
	# no we only consider scenaros where we are not grabbing
	if grab_possible:
		_handle_start()
	elif hover_possible:
		last_closest = _get_closest()
		SignalBus.grab_hover.emit(trackerHand, last_closest, true)
	elif last_closest != null:
		SignalBus.grab_hover.emit(trackerHand, last_closest, false)
		last_closest = null

func _get_closest() ->  PhysicsBody3D:
	var min_distance : float = 10000.0 
	var closest_body : Node3D = null
	for body : PhysicsBody3D in interactionArea.get_overlapping_bodies():
		var dist = interactionArea.global_position.distance_to(body.global_position)
		if dist < min_distance:
			min_distance = dist
			closest_body = body
	return closest_body
	
func _handle_start():
	grabed_object = _get_closest()
	is_grabbing = true
	
	positionNode.global_transform = grabed_object.global_transform
	start_dist = global_position.distance_to(grabed_object.global_position)
	
	SignalBus.grab_start.emit(trackerHand, grabed_object)
	
func _handle_stop():
	is_grabbing = false
	
	positionNode.transform = Transform3D.IDENTITY
	rotationNode.transform = Transform3D.IDENTITY
	
	SignalBus.grab_stop.emit(trackerHand, grabed_object)
	grabed_object = null

# FIXME This is currently not implemented in Gazebo
func _handle_move():
	return
	
	if joystick.is_zero_approx():
		return
	
	rotationNode.rotate_z(joystick.y/dampening)
	rotationNode.rotate_y(-joystick.x/dampening)
	SignalBus.grab_move.emit(trackerHand, grabPoint)


func _set_interaction_visibility(val :float= 0):
	val = clampf(val,0.0,1.0)
	var alpha = maxAlpha * val
	interactionVisual.get_active_material(0).albedo_color.a = alpha
