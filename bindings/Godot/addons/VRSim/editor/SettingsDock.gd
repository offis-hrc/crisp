@tool
extends Control

@onready var url_line = $HBoxContainer/GridContainer2/URLLineEdit
@onready var port_line = $HBoxContainer/GridContainer2/PortLineEdit
@onready var connect_btn = $HBoxContainer/Button

var last_t = Time.get_ticks_msec()

func _ready():
	url_line.text_submitted.connect(_new_url)
	port_line.text_submitted.connect(_new_port)
	$HBoxContainer/SyncWorldButton.disabled = true
	$HBoxContainer/SyncWorldButton.button_up.connect(_try_sync_world)
	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	url_line.text = settings.url
	port_line.text = str(settings.port)
	
	connect_btn.button_up.connect(connect_btn_pressed)
	
	VRSimSocket.connected.connect(_on_connect)
	VRSimSocket.disconnected.connect(_on_disconnect)
	#$HBoxContainer/GridContainer/ColorRect.color = Color.LIGHT_CORAL
	$HBoxContainer/GridContainer/HBoxContainer/CheckBox.button_pressed = false

	# TODO make checks if the path is valid when entering a new one
	# or make a folder select menu <- better
	$HBoxContainer/GridContainer/PathLineEdit.text = settings.model_path
	$HBoxContainer/GridContainer/PathLineEdit.button_up.connect(_on_path_btn)
	$HBoxContainer/GridContainer/FileDialog.dir_selected.connect(_on_path_accept)
	
	$HBoxContainer/GridContainer/FileDialog.current_path = settings.model_path
	
	$HBoxContainer/CreateScenesbutton.disabled = true
	$HBoxContainer/CreateScenesbutton.button_up.connect(_save_world_to_scenes_btn)
	
	$HBoxContainer/LoadScenesbutton.disabled = true
	$HBoxContainer/LoadScenesbutton.button_up.connect(_load_world_btn)

	$HBoxContainer/ConfirmationDialog.confirmed.connect(_on_overwrite)
	$HBoxContainer/ConfirmationDialog.canceled.connect(_on_cancle)
	
var count : int = 0
func _process(delta):
	if Time.get_ticks_msec() - last_t > 100:
		last_t = Time.get_ticks_msec()
		var r = EditorInterface.get_edited_scene_root()
		if r is VRSimOrigin:
			$HBoxContainer/LoadScenesbutton.text = "Reload Scene"
		else:
			$HBoxContainer/LoadScenesbutton.text = "Load Scene"
		if count == 10:
			count = 0
			if should_connect:
				VRSimSocket.start()
		count += 1

var should_connect = false

func connect_btn_pressed():
	should_connect = true
	
	#if should_connect:
		#connect_btn.text = "Disconnect"
		#VRSimSocket.stop()
	#else:
		#connect_btn.text = "Connect"

func _new_url(text : String):
	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	settings.url = text
	print(text)
	ResourceSaver.save(settings, "res://addons/VRSim/settings.tres")
	#VRSimSocket.start()
	
func _new_port(text : String):
	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	settings.port = int(text)
	ResourceSaver.save(settings, "res://addons/VRSim/settings.tres")
	#VRSimSocket.start()

func _on_connect():
	$HBoxContainer/LoadScenesbutton.disabled = false
	$HBoxContainer/SyncWorldButton.disabled = false
	$HBoxContainer/GridContainer/HBoxContainer/CheckBox.button_pressed = true
	$HBoxContainer/GridContainer/HBoxContainer/IDLabel.set_text("client ID ["+str(VRSimSocket.clientID)+"]")
	#$HBoxContainer/GridContainer/ColorRect.color = Color.LIGHT_GREEN
	
func _on_disconnect():
	$HBoxContainer/SyncWorldButton.disabled = true
	$HBoxContainer/CreateScenesbutton.disabled = true
	$HBoxContainer/LoadScenesbutton.disabled = true
	$HBoxContainer/GridContainer/HBoxContainer/CheckBox.button_pressed = false
	$HBoxContainer/GridContainer/HBoxContainer/IDLabel.set_text("client ID [/]")
	#$HBoxContainer/GridContainer/ColorRect.color = Color.LIGHT_CORAL

func _on_path_btn():
	$HBoxContainer/GridContainer/FileDialog.visible = true

func _on_path_accept(path : String):
	# TODO check if path is valid
	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	settings.model_path = path
	ResourceSaver.save(settings, "res://addons/VRSim/settings.tres")
	$HBoxContainer/GridContainer/PathLineEdit.text = settings.model_path
	
# TODO change to loading a list of meshes which need to be found in the Models folder
# Then when all a present copy world and make sence
var graph : WorldGraph= null
var worldOriginScene = load("res://addons/VRSim/source/World/VRSimWorld.tscn")
var worldOrigin : VRSimOrigin = null
var worldScenePath = null

func _try_sync_world():
	if graph != null:
		graph.free()
	if vbox !=null:
		vbox.free()
	graph = WorldGraph.new()
	if graph.hasInitilized():
		_sync_world_result()
	else:
		graph.initilized.connect(_sync_world_result)
	#var timer = Timer.new()
	#timer.wait_time = 2
	#timer.one_shot = true
	#timer.timeout.connect(_sync_world_result)
	#add_child(timer,true)
	#timer.start()

var paths : Dictionary
func _sync_world_result():
	VRSimModelDatabase.scan(true)
	paths = graph.getModelPaths()
	_createScollContainer()
	
	$HBoxContainer/LoadScenesbutton.disabled = false


var vbox = null
func _createScollContainer():
	var empty = true
	if vbox !=null:
		vbox.free()
	vbox = VBoxContainer.new()
	
	for key in paths:
		var file_name = paths[key].split("/")[-1]
		var has = VRSimModelDatabase.hasModel(file_name)
		if has:
			var c = vbox.find_child(file_name)
			if c != null:
				vbox.remove_child(c)
			continue
		empty = false
		var label = Label.new()
		if file_name.ends_with(".stl"):
			file_name + " (.gltf)"
		label.name = file_name
		label.text = paths[key]
		label["theme_override_colors/font_color"] = Color.RED
		vbox.add_child(label)
	if empty:
		var label = Label.new()
		label.text = "All Models found"
		label["theme_override_colors/font_color"] = Color.SEA_GREEN
		vbox.add_child(label)
	$HBoxContainer/ScrollContainer.add_child(vbox)

func _load_world_btn():
	var r = EditorInterface.get_edited_scene_root()
	if r is VRSimOrigin:
		r._graph = null
		r.setUseScenes(true)
		#r.setUseScenes(false)
		r.clear()
		r.initilize()
		#var cb = func cb_func():
		#r._graph.upda.connect(cb)

	else:
		EditorInterface.open_scene_from_path("res://addons/VRSim/source/World/VRSimWorld.tscn")
	$HBoxContainer/CreateScenesbutton.disabled = false
	
signal _child_processed
var current_scene = null
var save_path = null
func _save_world_to_scenes_btn():
	if worldOrigin == null:
		var r = EditorInterface.get_edited_scene_root()
		if r is VRSimOrigin:
			worldOrigin = r
		else:
			print("No world Origin")
			return

	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	var save_path = settings.model_path + "/Scenes"
	DirAccess.make_dir_recursive_absolute(save_path)
	
	#worldOrigin.saveToScenes()
	var c = 0
	var mc = worldOrigin.get_child_count()
	for child in worldOrigin.get_children():
		if child is PhysicsBody3D:
			c += 1
			print("["+str(c)+"|"+str(mc)+"]processing Child :", child.name)
			# TODO check if this child is already present
			if ResourceLoader.exists(save_path + "/"  + child.name + ".tscn"):
				$HBoxContainer/ConfirmationDialog.dialog_text = "The Scene '" + child.name + ".tscn' already exists, should it be overwritten"
				$HBoxContainer/ConfirmationDialog.visible = true
				current_scene = child
				await _child_processed
			else:
				_save_current(child)

func _on_overwrite():
	#$HBoxContainer/ConfirmationDialog.visible = false
	print("Overwritting ", current_scene.name)
	if current_scene != null:
		_save_current(current_scene)
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().process_frame
	
	_child_processed.emit()
	
func _on_cancle():
	#$HBoxContainer/ConfirmationDialog.visible = false
	print("Canceled ", current_scene.name)
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().process_frame
	_child_processed.emit()


func _save_current(child : PhysicsBody3D):
	var scene = PackedScene.new()
	var pre_transform = child.global_transform
	child.global_transform = Transform3D.IDENTITY
	child.rotate_x(-PI)
	_recursive_set_owner(child,child)
	
	
	var result = scene.pack(child)
	if result == OK:
		# TODO world be interesting to check for duplicate nodes which can be saved as the same
		var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
		var save_path = settings.model_path + "/Scenes"
		
		VRSimModelDatabase.save(child.name, scene, save_path)
	else:
		print("cant save child ", child)
	_recursive_set_owner(worldOrigin,child)
	child.global_transform = pre_transform
	
	_child_processed.emit()
	
func _recursive_set_owner(_owner, parent):
	for child in parent.get_children():
		child.set_owner(_owner)
		_recursive_set_owner(_owner, child)
