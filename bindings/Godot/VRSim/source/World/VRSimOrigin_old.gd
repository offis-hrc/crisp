extends Node3D

var interactableScript = load("res://VRSimBindings/ModelInteraction/InteractableBody.gd")

var known_model_files : Dictionary = {}

var statistics : Dictionary = {}

var models : Dictionary = {}

var blacklist : Array[String] = []
var grabed_obj : Node3D
var grabed_obj_name : String

#@onready var Socket : VRSimSocket = $"../Socket"

func _ready():

	_find_all_models()
	#for key : String in (known_model_files):
		#if key.ends_with(".tscn"):
			#DebugLogSingleton.p(key+ "   " + known_model_files[key])
		
	VRSimSocket.subscribe("PoseArray/Get", _poseArrayMsgCb)
	VRSimSocket.subscribe("Pose/Get", _poseMsgCb)
	VRSimSocket.subscribe("Scene/Get", _sceneMsgCb)

	#print(ResourceLoader.exists("finger.dae"))

	SignalBus.grab_start.connect(_on_grab_start_cb)
	SignalBus.grab_stop.connect(_on_grab_stop_cb)

func list_all_entities():
	for child in get_children():
		print(child.name)

func strip_number(s : String):
	while not s.is_empty() and s.right(1).is_valid_int():
		s = s.substr(0,-2)
		print(s)
	return s
	
func save_all_entities():
	for child in get_children():
		# 1. remove number
		var save_name = strip_number(child.name)
		print("Saving ", child , " to ", save_name)
		var scene = PackedScene.new()
		scene.pack(child)
		var err = ResourceSaver.save(scene, "res://addons/VRSim/tmp/" + save_name + ".tscn")
		print("Error " , err)
func _on_grab_start_cb(trackerHand, obj):
	#blacklist.append(obj.name)
	grabed_obj = obj
	grabed_obj_name = obj.name
	
func _on_grab_stop_cb(trackerHand, obj):
	grabed_obj = null
	grabed_obj_name = ""

# ===================================
# Scene Message Parsing
# ===================================
func _find_all_models(path = "res://VRSimBindings"):
	var dir = DirAccess.open(path)
	if dir:
		dir.list_dir_begin()
		var file_name = dir.get_next()
		while file_name != "":
			# Export fix, files are exported with .import but the
			# resource loader only knows them without 
			if file_name.ends_with(".import"):
				file_name = file_name.replace('.import', '')
			
			# godot cant load stl's so they are replaced with gltf files
			var replaced_from = null
			var replaced_with = null
			if file_name.ends_with(".stl"):
				file_name = file_name.replace(".stl",".gltf")
				replaced_from = ".stl"
				replaced_with = ".gltf"
			
			
			
			# handle scenes
			#print(file_name.split(".")[0] + ".tscn")
			#if ResourceLoader.exists(file_name.split(".")[0] + ".tscn"):
				#print(">>>>   ",file_name)
				#DebugLogSingleton.p("Found Scene " + file_name)
			
			if file_name.ends_with(".tscn.remap"):
				file_name = file_name.trim_suffix('.remap')
			
			#if file_name.to_lower().contains("part") or file_name.contains("screw"):
				#DebugLogSingleton.p(">>>>>>    "+ file_name)
			
			
			var file_path = path + "/" + file_name
			if ResourceLoader.exists(file_path):
				if replaced_from != null:
					file_name = file_name.replace(replaced_with,replaced_from)
				known_model_files[file_name] = file_path
				
				
			if dir.current_is_dir():
				_find_all_models(file_path)
			file_name = dir.get_next()
	#return file_paths

func _check_blacklist(model_name,elm):
	print(model_name,elm)

func _sceneMsgCb(msg):
	for model in msg["models"]:
		#print(model["name"] , "   ", model["name"].findn("hand"))
		# FIXME model name find is not a good way to go about it
		
		if models.has(model["name"]) or model["name"].findn("left_hand") != -1 or model["name"].findn("right_hand") != -1 or model["name"].findn("body_") != -1:
			continue
		call_deferred("handleModel",model)
	
func _createVisual(msg, _name) -> Node3D:
	var meshInstance = MeshInstance3D.new()
	meshInstance.name = _name

	var mesh = null
	if msg.has("box"):
		var size : Vector3 = abs(VRSimMessages.fromGazeboV3(VRSimMessages.MsgToV3(msg["box"]["size"])))
		mesh = BoxMesh.new()
		mesh.size = size
		
	elif msg.has("plane"):
		var normal : Vector3 = abs(VRSimMessages.fromGazeboV3(
			VRSimMessages.MsgToV3(msg["plane"]["normal"])
		))
		var size :Vector2 = VRSimMessages.MsgToV2(msg["plane"]["size"])
		mesh = PlaneMesh.new()
		mesh.orientation = mesh.FACE_Z
		mesh.size = size
		
	elif msg.has("cylinder"):
		mesh = CylinderMesh.new()
		var height : float = msg["cylinder"]["length"]
		var radius : float = msg["cylinder"]["radius"]
		mesh.height =height
		mesh.top_radius = radius
		mesh.bottom_radius = radius
		
	elif msg.has("sphere"):
		mesh = SphereMesh.new()
		var radius : float = msg["sphere"]["radius"]
		mesh.radius = radius
		mesh.height = radius * 2
	
	elif msg.has("mesh"):
		var filename = msg["mesh"]["filename"]
		var file = filename.split("/")[-1]
		
		# TODO first look if a predefined scene is known
		
		#print(msg["name"] , " : ", msg["mesh"]["filename"])
		if known_model_files.has(file):
			var res = ResourceLoader.load(known_model_files[file])
			# FIXME when exporting something is wrong with the resource i belive
			# every model loads correctly except the PackedScene .dae models of the panda
			if res is PackedScene:
				mesh = res.instantiate()
				var base_node : Node3D = Node3D.new()
				base_node.add_child(mesh,true)
				base_node.name = _name
				base_node.rotate_x(1.5708)
				return base_node
			elif res is ArrayMesh:
				meshInstance.mesh = res
				meshInstance.rotate_x(1.5708)
			#else:
				#DebugLogSingleton.p("cant handle mesh type: {r}".format({"r": res}))
		else:
			print("Coudlnt find file for model: ", file)
		#print(msg["mesh"]["filename"])
		#var path = msg["mesh"]["filename"].split("//")
	else:
		print("Unable to handle mesh:")
		print(msg)
		print("<<>>")
	
	if mesh != null:
		meshInstance.mesh = mesh
	return meshInstance

func _createCollision(msg, _name) -> CollisionShape3D:
	var collisionShape = CollisionShape3D.new()
	collisionShape.name = _name
	var shape = null

	
	if msg.has("box"):
		var size : Vector3 = abs(VRSimMessages.fromGazeboV3(
			VRSimMessages.MsgToV3(msg["box"]["size"])
		))
		shape = BoxShape3D.new()
		shape.size = size
	#FIXME normal rotation needs to be taken into account for this collider
	elif msg.has("plane"):
		var normal : Vector3 = abs(VRSimMessages.fromGazeboV3(
			VRSimMessages.MsgToV3(msg["plane"]["normal"])
		))
		var size_v2 : Vector2 = VRSimMessages.MsgToV2(msg["plane"]["size"])
		var size : = Vector3(size_v2.x,0.001,size_v2.y)
		shape = BoxShape3D.new()
		shape.size = size
		
	elif msg.has("cylinder"):
		var length : float = msg["cylinder"]["length"]
		var radius : float = msg["cylinder"]["radius"]
		shape = CylinderShape3D.new()
		shape.height = length
		shape.radius = radius
		
	elif msg.has("sphere"):
		var radius : float = msg["sphere"]["radius"]
		shape = SphereShape3D.new()
		shape.radius = radius
	elif msg.has("mesh"):
		#return collisionShape
		var filename = msg["mesh"]["filename"]
		var file = filename.split("/")[-1]
		print(file)
		if known_model_files.has(file):
			var res = ResourceLoader.load(known_model_files[file])
			# TODO fix rotation of hitboxes
			
			if res is PackedScene:
				var node = res.instantiate()
				#var aabb = mesh
				var aabb = null
				for mesh in node.find_children("*","MeshInstance3D"):
					if aabb:
						aabb.merge(mesh.get_aabb())
					else:
						aabb = mesh.get_aabb()
				
				shape = BoxShape3D.new()
				if aabb:
					shape.size = aabb.size
					collisionShape.position = aabb.position
					#collisionShape.rotate_x(1.5709)
				print(collisionShape.transform)
				
			elif res is ArrayMesh:
				var mesh := MeshInstance3D.new()
				mesh.mesh = res
				var aabb = mesh.get_aabb()
				shape = BoxShape3D.new()
				if aabb:
					shape.size = aabb.size
					collisionShape.position = aabb.position
					#collisionShape.rotate_x(1.5709)
				#collisionShape.rotate_x(1.5709)
				
			

			
	else:
		# TODO make mesh take aabb then delet mesh
		print("currently unable to handle collision: ")
		print(msg)
		
	collisionShape.shape = shape
	
	return collisionShape

func createModelHierachy(_name : String):
	var names = _name.split("::")
	var parents = _travel_hierachy(null,names,[])
	return parents

func _handleTscn(msg):
	var _name = msg["name"]
	var obj_position: Vector3 = VRSimMessages.fromGazeboV3(Vector3.ZERO)
	if msg.has("position"):
		obj_position = VRSimMessages.fromGazeboV3(
			VRSimMessages.MsgToV3(msg["position"])
		)
		
	var obj_orientation: Quaternion =  Quaternion(Vector3.RIGHT, -1.5708)
	if msg.has("orientation"):
		obj_orientation = VRSimMessages.fromGazeboQ(
			VRSimMessages.MsgToQ(msg["orientation"])
		)
	if isRoot(_name):
		var scene = ResourceLoader.load(known_model_files[_name + ".tscn"]).instantiate()
		if scene == null:
			print("Cant find Scene " , _name)
		scene.set_name(_name)
		scene.transform.origin = obj_position
		scene.transform.basis = Basis(obj_orientation)
		add_child(scene, true)
		scene.set_owner(self)
		models[scene.name] = scene
	else:
		# find my object and set the position
		var node = self
		for partial_name in _name.split("::"):
			node = node.find_child(partial_name)
			if node == null:
				print("cant find [",partial_name,"] in ", _name)
		node.transform.origin = obj_position
		node.transform.basis = Basis(obj_orientation)
		models[node.name] = node
		
func handleModel(msg):
	var _name = msg["name"]
	
	if _name in models:
		for model in msg["models"]:
			handleModel(model)
		return
	
	# First option is always a present scene file
	if known_model_files.has(_name.split("::")[0] + ".tscn"):
		_handleTscn(msg)
		return
	
	var obj_position: Vector3 = VRSimMessages.fromGazeboV3(Vector3.ZERO)
	if msg.has("position"):
		obj_position = VRSimMessages.fromGazeboV3(
			VRSimMessages.MsgToV3(msg["position"])
		)
		
	var obj_orientation: Quaternion =  Quaternion(Vector3.RIGHT, -1.5708)
	if msg.has("orientation"):
		obj_orientation = VRSimMessages.fromGazeboQ(
			VRSimMessages.MsgToQ(msg["orientation"])
		)
	# create the root physics object
	if isRoot(_name):
		var base = find_child(_name)
		if base == null:
			if msg["isStatic"]:
				base = StaticBody3D.new()
			else:
				base = CharacterBody3D.new()
				base.set_script(interactableScript)
		else:
			if msg["isStatic"] and not base is StaticBody3D:
				var tmp = StaticBody3D.new()
				base.replace_by(tmp, true)
			elif not base is CharacterBody3D:
				var tmp = CharacterBody3D.new()
				base.replace_by(tmp, true)
				base.set_script(interactableScript)
				
		base.set_name(_name)
		base.transform.origin = obj_position
		base.transform.basis = Basis(obj_orientation)
		add_child(base, true)
		base.set_owner(self)

		

	var hierarchy = createModelHierachy(_name)

	# ================================
	# HACK panda somehow has the wrong orientation as a whole, soe if it
	# is a panda visual we append it to another node that is rotated first
	if _name.split("::")[0] == "panda":
		var n = hierarchy[0].find_child("panda_correction",true,false)
		if len(hierarchy) == 1 and n == null:
			var new_n = Node3D.new()
			new_n.name = "panda_correction"
			hierarchy[-1].add_child(new_n, true)
			new_n.set_owner(self)
			new_n.rotate_x(1.5709)
			n = new_n
		else:
			hierarchy[1].reparent(n)
			hierarchy.insert(1,n)
		
		if _name == "panda::panda_rightfinger::panda_rightfinger_visual":
			hierarchy[-1].rotate_z(1.5709*2)
		if _name == "panda::panda_link7::panda_link7_fixed_joint_lump__panda_hand_visual_1":
			hierarchy[-1].rotate_z(-1.5709/2)
			hierarchy[-1].position = Vector3(0,0,0.11)
	
	if _name.split("::")[0] == "Handarbeitsplatz" and len(hierarchy) == 2:
		hierarchy[1].rotation = Vector3(-1.5709,0,0)
	# ================================
		
	if msg["isCollision"] and not hierarchy[0] is StaticBody3D and not hasCollision(msg["name"]):
		var node = _createCollision(msg, hierarchy[-1].name + "_collision")
		var remoteTransform = RemoteTransform3D.new()
		hierarchy[0].add_child(node, true)
		node.set_owner(hierarchy[0])
		remoteTransform.remote_path = node.get_path()
		hierarchy[-1].add_child(remoteTransform, true)
		remoteTransform.set_owner(hierarchy[-1])
		remoteTransform.rotate_x(-1.5708)
		models[node.name] = node
	
	elif not msg["isCollision"] and not hasMesh(hierarchy) and needsMesh(msg):
		var node = _createVisual(msg, "{prefix}_visual".format({"prefix":hierarchy[-1].name}))
		models[node.name] = node
		hierarchy[-1].add_child(node, true)
		node.set_owner(hierarchy[-1])
	#if _name.split("::")[0] == "panda":


	models[_name] = hierarchy[-1]
	for model in msg["models"]:
		handleModel(model)

# This function gets a list of models based on a supplied name

func _travel_hierachy(current_node : Node3D ,child_names : Array ,parents: Array):
	if child_names.size() == 0:
		return parents
	
	var node_name = child_names.pop_front()
	var next_node = null
	if current_node == null:
		next_node = find_child(node_name, true, false)
	else:
		next_node = current_node.find_child(node_name, true, false)
	if next_node == null:
		next_node = Node3D.new()
		next_node.name = node_name
		#next_node.rotate_x(-1.5709)
		if current_node == null:
			add_child(next_node, true)
		else:
			current_node.add_child(next_node, true)
	
	parents.append(next_node)
	parents = _travel_hierachy(next_node, child_names, parents)
	return parents
	
func isRoot(_name : String):
	return (_name.split("::").size()) <= 1

func needsMesh(msg):
	if msg.has("box"):
		return true
	elif msg.has("plane"):
		return true
	elif msg.has("mesh"):
		return true
	elif msg.has("cylinder"):
		return true
	elif msg.has("sphere"):
		return true
	else:
		return false

func hasMesh(hierachy):
	for child in hierachy[-1].get_children():
		if child is MeshInstance3D:
			return true
	return false

func hasCollision(_name : String):
	for child in createModelHierachy(_name)[-1].get_children():
		if child is CollisionShape3D:
			return true
	return false

# ===================================
# Pose Message Parsing
# ===================================

func _poseArrayMsgCb(msg : Array[VRSimMessages.Pose]):
	#DebugLogSingleton.p("FPS {fps}".format({"fps":Engine.get_frames_per_second()}))
	# Frequenzy of at most 30 times per second
	for pose in msg:
		_poseMsgCb(pose)

#var t = Time.get_ticks_msec()
func _poseMsgCb(msg : VRSimMessages.Pose):
	if !models.has(msg.name):# or grabed_obj_name == msg.name:
		return
	var recipient = models.get(msg.name)
	recipient.set_transform(msg.transform)
