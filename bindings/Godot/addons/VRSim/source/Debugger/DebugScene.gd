extends Node3D

@export var leftController : XRController3D
@export var rightController : XRController3D
var UI

var active = false

var leftLaser : XRToolsFunctionPointer
var rightLaser : XRToolsFunctionPointer

var interface = preload("res://addons/VRSim/source/Debugger/DebugScene.tscn").instantiate()

func _ready():

	leftLaser = leftController.find_child("FunctionPointer")
	rightLaser = rightController.find_child("FunctionPointer")
	if leftLaser == null or rightLaser == null:
		print("Error finding Lasers")
	leftController.button_pressed.connect(_onBtn.bind(leftLaser))
	#rightController.button_pressed.connect(_onBtn.bind(rightLaser))
	
	interface.process_mode = Node.PROCESS_MODE_ALWAYS
	add_child(interface)
	active = true
	#remove_child(interface)

func _onBtn(btn, laser):
	if btn == "ax_button":
		active = not active
		if active:
			add_child(interface)
			_setPos(laser)
		else:
			if interface.is_inside_tree():
				remove_child(interface)


func _setPos(laser : Node3D):
	var origin = laser.global_transform
	var offset = Vector3(0,0,-1)
	var newPose :Transform3D=  origin.translated_local(offset)

	var rot := newPose.basis.get_euler()
	rot.z = 0
	rot.x = 0
	newPose.basis = Basis.from_euler(rot)

	interface.set_global_transform(newPose)
