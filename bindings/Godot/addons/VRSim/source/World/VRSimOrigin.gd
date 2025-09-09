@tool
extends Node3D

class_name VRSimOrigin

var _graph : WorldGraph = null
var _worldUpdateTimer = Timer.new()
var _useScenes = true
var _sync = true

var modelDictionary : Dictionary
@onready var interactableScript :Script = preload("res://addons/VRSim/source/ModelInteraction/InteractableBody.gd") 
var defaultMaterial : StandardMaterial3D = preload("res://addons/VRSim/assets/materials/default.tres")

signal start_loading
signal finished_loading

var is_subscribed = false
var is_initialized = false


func setUseScenes(val : bool):
	_useScenes = val

func clear():
	for child in get_children():
		child.free()
	is_initialized = false

func _handle_vr_model(_name,attr):
	print("Building VR Model: ", _name)

func _is_me(_name : String) ->bool:
	return (
		_name.begins_with("vrsim_" + str(VRSimSocket.clientID))
	)

func buildWorld():
	if not _graph.hasInitilized():
		Debugger.log("Graph has not initilized")
		return

	for n in _graph.getNewNodes():
		if (_is_me(n)):
			continue
			
		_buildModel(n, _graph.getLink(n))

	for n in _graph.getDeltedNodes():
		var child = find_child(n,true,false)
		if child != null:
			if modelDictionary.erase(child.name):
				print("deleting child ", child.name)
			child.free()
		
	if not is_initialized:
		is_initialized = true
		Debugger.log("Finished loading")
		finished_loading.emit()
	
func initilize():
	VRSimModelDatabase.scan()

	VRSimSocket.subscribe("PoseArray/Get", _poseArrayMsgCb)
	VRSimSocket.subscribe("Pose/Get", _poseMsgCb)
			
	if _graph == null:
		_graph = WorldGraph.new()
	_graph.update.connect(buildWorld)
	
	is_subscribed = true
	start_loading.emit()
	
func setGraph(g : WorldGraph):
	self._graph = g

func _ready():
	clear()
	if get_parent() == get_tree().root:
		# print("Self starting initilization as root node")
		initilize()

func _poseArrayMsgCb(msg : Array[VRSimMessages.Pose]):
	#DebugLogSingleton.p("FPS {fps}".format({"fps":Engine.get_frames_per_second()}))
	# Frequenzy of at most 30 times per second
	for pose in msg:
		_poseMsgCb(pose)

var stats = {}
var lastprint = Time.get_ticks_msec()
var printPeriod = 1000
func _poseMsgCb(msg : VRSimMessages.Pose):
	
	if _is_me(msg.name):
		return
	#if msg.name.begins_with("vrsim_"):
		#return
	if !modelDictionary.has(msg.name) or not is_inside_tree():
		return
	
	#if msg.name.begins_with("Carrot1"):
		#print(msg.name)
		#print(msg.transform.origin)
	
	#if Engine.is_editor_hint():
	#
		#var root = EditorInterface.get_edited_scene_root()
		#if root == null:
			#return
		#var rec = find_correct_node(
			#msg.name.split("::"),
			#root
		#)
		#if rec != null:
			#var myT = root.get_global_transform()
			#var t = myT * msg.transform
			#rec.set_global_transform(t)
	#else:
	var recipient = modelDictionary[msg.name]
	if is_instance_valid(recipient):
		var t = global_transform * msg.transform
		if not t.is_finite():
			# print(recipient, " -- ",t.basis)
			return
		recipient.set_global_transform(t)

# World Building
func _buildModel(_name:String,attr):	
	
	# Case 1 Scene Known
	
	
	
	var root_name = _name.split("::")[0]
		
	# special case when a scene is available
	if _useScenes and VRSimModelDatabase.hasScene(root_name):
		if _name == root_name:
			_handleScene(_name)
		var path = VRSimModelDatabase.getScene(_name)
		return
	
	
	# Case 2 Root node
	if _name.split("::").size() == 1:
	
		#print(" Scene known [",_name,"] ")
		
		var base = null
		if attr["isStatic"]:
			base = StaticBody3D.new()
		else:
			base = CharacterBody3D.new()
			base.set_collision_mask_value(1,false)
			# TODO add script
			base.set_script(interactableScript)
			#base.attached()
			
		base.set_name(_name)
		base.global_transform = attr["transform"]
		add_child(base, true)
		base.set_owner(self)
		modelDictionary[_name] = base
		#print("adding " , base , " to scene")
		return

	var _p = _name.split("::")
	
	# Neither collision body or visual
	if (not attr.has("isCollision") or not attr["isCollision"]) and (not attr.has("isVisual") or not attr["isVisual"]):
		var parent = find_correct_parent(_p,_p[-1])
		
		if parent != null:
			var base := Node3D.new()
			base.set_name(_p[-1])
			base.global_transform = attr["transform"]
			parent.add_child(base, true)
			base.set_owner(self)
			modelDictionary[_name] = base
		else:
			print("Parent not found " , _p[-2] , "  --  ", _p)
	
	# is collision model, dont give vrsim internal models collision shapes 
	elif (attr.has("isCollision") and attr["isCollision"]) and not _name.begins_with("vrsim_"):# and not _graph.getLink(_p[0])["isStatic"]:
		var parent = find_correct_parent(_p,_p[-1])
		var root = find_correct_root(_p,_p[-1])
		
		if parent != null and root != null:
			
			# FIXME check if _p[-2] + "_" + _p[-1] is the right way
			var col_base = _createCollision(_p[-2] + "_" + _p[-1] + "_shape" , attr)
			root.add_child(col_base, true)
			col_base.set_owner(self)
			
			var base = Node3D.new()
			base.name = _p[-1]
			parent.add_child(base, true)
			base.set_owner(self)
			#base.global_transform = attr["transform"]
			
			var remoteTransform = RemoteTransform3D.new()
			remoteTransform.set_name(_p[-1] + "_remote")
			base.add_child(remoteTransform, true)
			remoteTransform.rotate_x(-1.5708)
			remoteTransform.set_owner(self)
			var remote_path = remoteTransform.get_path_to(col_base)#"../".repeat(len(_p)-1) + col_base.name
			remoteTransform.set_remote_node(remote_path)#base.get_path())
			
			modelDictionary[_name] = base
		else:
			print("Parent not found " , _p[-2] , "  --  ", _p)
			
	# is vizual model
	elif (attr.has("isVisual") and attr["isVisual"]):
		#print("creating visual for ", _name)
		
		var parent = find_correct_parent(_p,_p[-1])
		if parent != null:
			var base = Node3D.new()
			#base.global_transform = attr["transform"]
			base.name = _p[-1]
			
			parent.add_child(base, true)
			base.set_owner(self)
			
			var vis_base = _createVisual(_p[-1] + "_visual",attr)
			base.add_child(vis_base, true)
			vis_base.set_owner(self)
			vis_base.rotate_x(-1.5708)
			modelDictionary[_name] = base
		else:
			print("Parent not found " , _p[-2] , "  --  ", _p)
			
func _createCollision(_name,attr):
	
	var collisionShape = CollisionShape3D.new()
	collisionShape.name = _name
	var shape = null

	if not attr.has("geometry"):
		return collisionShape
	
	if attr["geometry"] == "box":
		shape = BoxShape3D.new()
		shape.size = attr["size"]
	#FIXME normal rotation needs to be taken into account for this collider
	elif attr["geometry"] == "plane":
		var size : = Vector3(attr["size"].x,0.001,attr["size"].y)
		shape = BoxShape3D.new()
		shape.size = size
		
	elif attr["geometry"] == "cylinder":
		shape = CylinderShape3D.new()
		shape.height = attr["length"]
		shape.radius = attr["radius"]
		
	elif attr["geometry"] == "capsule":
		shape = CapsuleShape3D.new()
		shape.height = attr["length"]
		shape.radius = attr["radius"]
	
	elif attr["geometry"] == "sphere":
		shape = SphereShape3D.new()
		shape.radius = attr["radius"]
	elif attr["geometry"] == "mesh":
		#return collisionShape
		var filename = attr["filename"]
		var file = filename.split("/")[-1]
		#print(file)
		if VRSimModelDatabase.hasModel(file):
			var res = ResourceLoader.load(VRSimModelDatabase.modelPath(file))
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
				#print(collisionShape.transform)
				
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
		print(attr)
	
	collisionShape.shape = shape
	
	return collisionShape

func _createVisual(_name,attr):
	var meshInstance = MeshInstance3D.new()
	meshInstance.name = _name
	
	#print("Geometry is ", attr["geometry"])

	var mesh = null
	if attr["geometry"] == "box":
		mesh = BoxMesh.new()
		mesh.size = attr["size"]
		
	#FIXME normal rotation needs to be taken into account for this collider
	elif attr["geometry"] == "plane":
		#var size : = Vector3(attr["size"].x,0.001,attr["size"].y)
		mesh = PlaneMesh.new()
		mesh.orientation = mesh.FACE_Y
		meshInstance.rotate_x(3.14)
		mesh.size = attr["size"]
		
	elif attr["geometry"] == "cylinder":
		mesh = CylinderMesh.new()
		mesh.height = attr["length"]
		mesh.top_radius = attr["radius"]
		mesh.bottom_radius = attr["radius"]

	elif attr["geometry"] == "capsule":
		mesh = CapsuleMesh.new()
		mesh.height = attr["length"]
		mesh.radius = attr["radius"]

	elif attr["geometry"] == "sphere":
		mesh = SphereMesh.new()
		mesh.radius = attr["radius"]
		mesh.height = attr["radius"] * 2
		
	elif attr["geometry"] == "mesh":
		#return collisionShape
		var filename = attr["filename"]
		var file = filename.split("/")[-1]

		if VRSimModelDatabase.hasModel(file):
			var res = ResourceLoader.load(VRSimModelDatabase.modelPath(file))
			# TODO fix rotation of hitboxes
			
			if res is PackedScene:
				mesh = res.instantiate()
				var base_node : Node3D = Node3D.new()
				base_node.add_child(mesh,true)
				base_node.name = _name
				#base_node.rotate_x(1.5708)
				return base_node
				
			elif res is ArrayMesh:
				meshInstance.mesh = res
				#meshInstance.rotate_x(1.5708)
		#else:
			#print("Coudlnt find file for model: ", file)
		#print(msg["mesh"]["filename"])
		#var path = msg["mesh"]["filename"].split("//")
	else:
		print("Unable to handle mesh")
		print(attr)
	
	if mesh != null:
		if (attr.has("material")):
			var material :StandardMaterial3D = mesh.surface_get_material(0)
			if material == null:
				material = defaultMaterial.duplicate(true)

			# ambient -> fallback for albedo
			# diffuse -> albedo
			# specular
			# emissive -> emissive
				
			if attr.has("ambient"):
				material.albedo_color = attr["ambient"]
			# Diffuse overwritess ambient. Since there is no ambient color
			if attr.has("diffuse"):
				material.albedo_color = attr["diffuse"]
			if attr.has("emissive"):
				material.emission_enabled = true
				material.emission = attr["emissive"]
						
			mesh.surface_set_material(0,material)
		else:
			var material :StandardMaterial3D = mesh.surface_get_material(0)
			if material == null:
				material = defaultMaterial.duplicate(true)
			mesh.surface_set_material(0,material)
		meshInstance.set_mesh(mesh)
			
	return meshInstance

func _handleScene(_name):
	var path = VRSimModelDatabase.getScene(_name)
	# print(" Scene known [",_name,"] ", path)
	var scene :PhysicsBody3D= ResourceLoader.load(path).instantiate() 
	add_child(scene)
	scene.rotate_x(-1.57)
	scene.set_name(_name)
	scene.set_owner(self)
	_recursive_add_to_db(scene.name,scene)
	
func _recursive_add_to_db(_name , _node):
	#print("Adding ", _name, " to DB")
	modelDictionary[_name] = _node
	for child in _node.get_children():
		if child is CollisionShape3D or child is MeshInstance3D:
			continue
		_recursive_add_to_db(_name + "::" + child.name ,child)

func find_correct_node(p:Array[String],root:Node3D=self):
	#print("Searching ", p)
	if root == null:
		#print("error finding child ", p)
		return null
	root = root.find_child(p[0])
	if p.size() == 1:
		#print("found: ", root)
		return root
	else:
		p.pop_front()
		return find_correct_node(p,root)

func find_correct_parent(prev,me) -> Node3D :
	var parent :Node3D= self
	for p in prev:
		if p == me:
			return parent
		var tmp = parent.find_child(p,true,false)
		if tmp == null:
			print("couldnt find parent of [",me,"] ", prev)
			break
		parent = tmp
	return parent
	
func find_correct_root(prev,me) -> Node3D:
	var root : Node3D = find_child(prev[0],true,false)
	if root != null:
		return root
	else:
		print("couldnt find root of [",me,"] ", prev)
		return self

#var count = 0
#func _physics_process(delta):
	#if not is_subscribed:
		#VRSimSocket.subscribe("PoseArray/Get", _poseArrayMsgCb)
		#VRSimSocket.subscribe("Pose/Get", _poseMsgCb)

	#if count == 500:
		#for key in stats:
			#print(key , "  ->  ", stats[key])
		#stats.clear()
		#count = 0
	#count += 1
