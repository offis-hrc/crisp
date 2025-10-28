extends Node3D

class_name MainScene

var openxr_interface : XRInterface

var free_camera_script = preload("res://addons/VRSim/editor/free_look_camera.gd")

var LobbyScene = preload("res://addons/VRSim/source/Lobby/Lobby.tscn").instantiate()
var SimScene : VRSimOrigin = preload("res://addons/VRSim/source/World/VRSimWorld.tscn").instantiate()
var spectatorScene = preload("res://addons/VRSim/source/Main/spectator.tscn").instantiate()
@onready var SceneRoot = $Scene
var activeScene = null

#@onready var SimHandModels = [$FullXR/RightController/HandModel,$FullXR/LeftController/HandModel]

var active_scene = ""

func _setSimHandsVisibility(vis = false):
	
	#var SimHandModels = [$FullXR/RightController/HandModel,$FullXR/LeftController/HandModel]
	var SimHandModels = [get_node_or_null("FullXR/Controller/RightController/HandModel"),get_node_or_null("FullXR/Controller/LeftController/HandModel")]
	
	if SimHandModels[0] == null or SimHandModels[1] == null:
		return 
	if vis:
		SimHandModels[0].visible = true
		SimHandModels[0].process_mode = Node.PROCESS_MODE_INHERIT
		SimHandModels[1].visible = true
		SimHandModels[1].process_mode = Node.PROCESS_MODE_INHERIT
	else:
		SimHandModels[0].visible = false
		SimHandModels[0].process_mode = Node.PROCESS_MODE_DISABLED
		SimHandModels[1].visible = false
		SimHandModels[1].process_mode = Node.PROCESS_MODE_DISABLED
	

func _ready():

	_setSimHandsVisibility(false)

	#SimHandModels[0].visible = false
	#SimHandModels[0].process_mode = Node.PROCESS_MODE_DISABLED
	#SimHandModels[1].visible = false
	#SimHandModels[1].process_mode = Node.PROCESS_MODE_DISABLED
	
	_change_to_lobby()
	
	#VRSimSocket.start()
	
	openxr_interface = XRServer.find_interface("OpenXR")
	if openxr_interface and openxr_interface.is_initialized():
		get_viewport().use_xr = true
	else:
		print("Starting free float camera")
		var camera : Camera3D = Camera3D.new()
		camera.set_script(free_camera_script)
		add_child(camera)
		camera.make_current()
	
	SignalBus.changeScene.connect(_request_scene_change)

	VRSimSocket.connected.connect(_on_socket_connect)
	VRSimSocket.disconnected.connect(_on_socket_disconnect)

	if not (openxr_interface and openxr_interface.is_initialized()):
		VRSimSocket.start()
		#var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
		#settings.participant = true
		#ResourceSaver.save(settings, "res://addons/VRSim/settings.tres")
		#_change_to_sim()
	else:
		var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
		settings.participant = true
		ResourceSaver.save(settings, "res://addons/VRSim/settings.tres")



	#if not Engine.is_editor_hint() and not (openxr_interface and openxr_interface.is_initialized()):
		#var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
		#var type = "spectator" 
		#if settings.participant:
			#type = "participant" 
		#var msg = {"id" : 77, "type" : "VR/Enter", "ask" : type}
		#VRSimSocket.send("VR/Enter", msg)
	#if OS.is_sandboxed()
	

func _request_scene_change(request_scene:String):
	Debugger.log("Changing Scene from  " + active_scene + " -> " + request_scene)
	request_scene = request_scene.to_lower()
	if request_scene == active_scene:
		Debugger.log("Scene Change")
		return
	if request_scene == "lobby":
		_change_to_lobby()
	elif request_scene == "sim":
		_change_to_sim()
	else:
		Debugger.log("Request for unknown scene")

func _change_to_lobby():
	if active_scene == "lobby":
		return
	active_scene = "lobby"
	if SimScene.is_inside_tree():
		SceneRoot.clear()
		SceneRoot.remove_child(SimScene)

	if spectatorScene.is_inside_tree():
		SceneRoot.remove_child(spectatorScene)

	SceneRoot.add_child(LobbyScene)

func _on_sim_start_loading():
	Debugger.log("Started synchronization")

func _recursive_set_owner(_owner, parent):
	for child in parent.get_children():
		child.set_owner(_owner)
		_recursive_set_owner(_owner, child)

func _on_sim_finish_loading():

	if LobbyScene.is_inside_tree():
		SceneRoot.remove_child(LobbyScene)

	SimScene.visible = true

	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	#if settings.participant:
	_setSimHandsVisibility(true)
	#SimHandModels[0].visible = true
	#SimHandModels[0].process_mode = Node.PROCESS_MODE_INHERIT
	#SimHandModels[1].visible = true
	#SimHandModels[1].process_mode = Node.PROCESS_MODE_INHERIT
#else:
		#SceneRoot.add_child(spectatorScene)
	
	
	Debugger.log("Finished synchronization")

func _change_to_sim():
	if active_scene == "sim":
		return
	print("changing to scene")
	if SimScene.is_initialized:
		SimScene.clear()
		
	SimScene.start_loading.connect(_on_sim_start_loading)
	SimScene.finished_loading.connect(_on_sim_finish_loading)
	

	SceneRoot.add_child(SimScene)
	SimScene.visible = false

	SimScene.initilize()
	active_scene = "sim"

func _on_socket_connect():
	# if we are not in VR but local, then force join to VR
	if not Engine.is_editor_hint() and not (openxr_interface and openxr_interface.is_initialized()):
		var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
		var type = "spectator" 
		if settings.participant:
			type = "participant" 
		var msg = {"id" : 77, "type" : "VR/Enter", "ask" : type}
		VRSimSocket.send("VR/Enter", msg)
		_change_to_sim()

func _on_socket_disconnect():
	_change_to_lobby()

# Debug move stuff
var base_offset = [randf() * 1 - 0.5,randf() * 1 - 0.5]
var rand_rotation = randf() * 360
var cam_target = Vector3(base_offset[0],1.6,base_offset[1])
var left_target = Vector3(-0.75 + base_offset[0],1.375,base_offset[1])
var right_target = Vector3(-0.75 + base_offset[0],1.375,base_offset[1])

#var t = Time.get_ticks_msec()
#
#func _physics_process(delta):
	#var cam := $FullXR/XRCamera3D
	#var left := $FullXR/XRLeftController
	#var right := $FullXR/XRRightController
	#
	#if (Time.get_ticks_msec() - t > 1000):
		#t = Time.get_ticks_msec()
		#rand_rotation += (randf() * 15) - 7.5
	#
	#cam.global_position = cam.global_position.lerp(cam_target,delta)
	#cam.global_rotation_degrees.y = lerpf(cam.global_rotation_degrees.y,rand_rotation,delta)	
	#left.global_position = left.global_position.lerp(left_target,delta)
	#left.global_rotation_degrees.y = lerpf(left.global_rotation_degrees.y,rand_rotation,delta)
	#right.global_position = right.global_position.lerp(right_target,delta)
	#right.global_rotation_degrees.y = lerpf(right.global_rotation_degrees.y,rand_rotation,delta)
#
	#if cam.global_position.distance_to(cam_target) < 0.05:
		#var cam_offset = [(randf() - randf()),randf() - randf()]
		#cam_target = Vector3(
			#base_offset[0] + cam_offset[0],
			#1.6,
			#base_offset[1] + cam_offset[1])
#
	#if left.global_position.distance_to(left_target) < 0.05 or right.global_position.distance_to(right_target) < 0.05:
		#var left_offset = [(randf() - randf())/10,(randf() - randf())/10,(randf() - randf())/10]
		#left_target = Vector3(
			#cam_target[0] + left_offset[0],
			#cam_target[1] + left_offset[1],
			#cam_target[2] + left_offset[2])
		#var right_offset = [(randf() - randf())/10,(randf() - randf())/10,(randf() - randf())/10]
		#right_target = Vector3(
			#cam_target[0] + right_offset[0],
			#cam_target[1] + right_offset[1],
			#cam_target[2] + right_offset[2])
