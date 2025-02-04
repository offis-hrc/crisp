extends Node3D
 
var openxr_interface : XRInterface

var free_camera_script = preload("res://addons/VRSim/editor/free_look_camera.gd")

var vr_supported = false

func _ready():
	print("STARTING")
	
	openxr_interface = XRServer.find_interface("OpenXR")
	if openxr_interface and openxr_interface.is_initialized():
		get_viewport().use_xr = true
	else:
		print("Here")
		var camera : Camera3D = Camera3D.new()
		print(free_camera_script)
		camera.set_script(free_camera_script)
		add_child(camera)
		camera.make_current()

	if not Engine.is_editor_hint():
		print("here ")
		var msg = {"id" : 77}
		VRSimSocket.send("VR/Enter", msg)
