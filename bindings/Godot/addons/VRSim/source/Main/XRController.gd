extends XROrigin3D

var ControllerScene := preload("res://addons/VRSim/source/Controller/Controller.tscn").instantiate()
var HandScene := preload("res://addons/VRSim/source/Controller/Hands.tscn").instantiate()

@export var leftC := $XRLeftController
@export var rightC := $XRRightController
@export var fp_left :Node3D= $XRLeftController/FunctionPointer
@export var fp_right :Node3D= $XRRightController/FunctionPointer

var _handTracker = []

var _handsOn = false

func _ready():
	_handTracker.append(XRServer.get_tracker("/user/hand_tracker/left"))
	_handTracker.append(XRServer.get_tracker("/user/hand_tracker/right"))
	
	print(_handTracker)

	ControllerScene.find_child("LeftController").controller = leftC
	ControllerScene.find_child("RightController").controller = rightC

	fp_left.transform = Transform3D.IDENTITY
	fp_right.transform = Transform3D.IDENTITY
	
	add_child(ControllerScene)

func _physics_process(delta):
	var tmp := false
	var tmpHandsOn = false
	for t : XRHandTracker in _handTracker:
		if not t is XRHandTracker:
			break
		if tmp and t.has_tracking_data:
			tmpHandsOn = true 
		elif t.has_tracking_data:
			tmp = true
	
	if tmpHandsOn != _handsOn:
		_handsOn = tmpHandsOn
		if _handsOn:
			if ControllerScene.is_inside_tree():
				remove_child(ControllerScene)
			HandScene.find_child("LeftHand").controller = leftC
			HandScene.find_child("RightHand").controller = rightC
			
			fp_left.position = Vector3(-0.01,0.03,0)
			fp_left.rotate_x(1.57)
			fp_right.position = Vector3(0.01,0.03,0)
			fp_right.rotate_x(1.57)
			
			add_child(HandScene)

		else:
			if HandScene.is_inside_tree():
				remove_child(HandScene)
			
			ControllerScene.find_child("LeftController").controller = leftC
			ControllerScene.find_child("RightController").controller = rightC

			fp_left.transform = Transform3D.IDENTITY
			fp_right.transform = Transform3D.IDENTITY
			
			add_child(ControllerScene)
