extends Node3D

@export var is_right : bool = false
var side = "Left"
@export var handPoseController : HandPoseController
@export var controller : XRController3D

func _ready():
	
	if is_right:
		side = "Right"
	
	#controller.button_pressed.connect(_on_button_pressed)
	#handPoseController.pose_ended.connect(_on_pose_ended)
	#handPoseController.pose_started.connect(_on_pose_started)

#func _on_button_pressed(p_button : String, controller : XRController3D):
	#print(p_button , " pressed")
	#
#func _on_pose_ended(name : String):
	#Debugger.log(side + " Pose ended '"+ name + "'")
#
#func _on_pose_started(name : String):
	#Debugger.log(side + " Pose started '"+ name + "'")
	#if controller.is_button_pressed("fist"):
		#Debugger.log("\t>index_pinch")
	#if controller.is_button_pressed("trigger_click"):
		#Debugger.log("The button was fist or index_pinch")
	#if controller.is_button_pressed("trigger_click"):
		#Debugger.log("The button was fist or index_pinch")
	#if controller.is_button_pressed("point"):
		#Debugger.log("The button was point")
