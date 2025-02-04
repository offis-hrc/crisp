@tool
extends Node3D

class_name VRSimOrigin

var _graph : WorldGraph = null
var _worldUpdateTimer = Timer.new()
var _useScenes = true
var _sync = true

var modelDictionary : Dictionary
@onready var interactableScript :Script = preload("res://addons/VRSim/source/ModelInteraction/InteractableBody.gd") 
@onready var defaultMaterial : StandardMaterial3D = preload("res://addons/VRSim/assets/materials/default.tres")

func setUseScenes(val : bool):
	_useScenes = val

func clear():
	for child in get_children():
		child.free()
	if _graph == null:
		_graph = WorldGraph.new()
	_graph.update.connect(buildWorld)
	print(_graph)
	VRSimSocket.subscribe("PoseArray/Get", _poseArrayMsgCb)
	VRSimSocket.subscribe("Pose/Get", _poseMsgCb)
	
func buildWorld():
	if not _graph.hasInitilized():
		print("Graph has not initilized")
		return

	for n in _graph.getNewNodes():
		if n.begins_with("body_") or n.begins_with("right_hand_") or n.begins_with("left_hand_"):
			continue
		_buildModel(n, _graph.getLink(n))

	for n in _graph.getDeltedNodes():
		var child = find_child(n,true,false)
		if child != null:
			if modelDictionary.erase(child.name):
				print("deleting child ", child.name)
			child.free()

#func saveToScenes():
	#for child in get_children():
		#if child is PhysicsBody3D:
			#
			## TODO check if this child is already present
			#
			#var scene = PackedScene.new()
			#var pre_transform = child.global_transform
			#child.global_transform = Transform3D.IDENTITY
			#child.rotate_x(-1.57)
			#_recursive_set_owner(child,child)
			#var result = scene.pack(child)
			#if result == OK:
				## TODO world be interesting to check for duplicate nodes which can be saved as the same
				#VRSimModelDatabase.save(child.name, scene)
			#else:
				#print("cant save child ", child)
			#child.global_transform = pre_transform
			#_recursive_set_owner(self,child)
	#print("Saving to scene")
	#print_tree_pretty()

#func _recursive_set_owner(_owner, parent):
	#for child in parent.get_children():
		#child.set_owner(_owner)
		#_recursive_set_owner(_owner, child)

func setGraph(g : WorldGraph):
	self._graph = g

func _ready():
	print("Getting Ready")
	clear()

func _poseArrayMsgCb(msg : Array[VRSimMessages.Pose]):
	#DebugLogSingleton.p("FPS {fps}".format({"fps":Engine.get_frames_per_second()}))
	# Frequenzy of at most 30 times per second
	for pose in msg:
		_poseMsgCb(pose)

#var t = Time.get_ticks_msec()
func _poseMsgCb(msg : VRSimMessages.Pose):
	if !modelDictionary.has(msg.name):# or grabed_obj_name == msg.name:
		return
		
	# These are models for my collision/hands
	# TODO ony blacklist the models of this user
	# TODO create scenes for these models so they look better than the blockout version 
	if msg.name.begins_with("body_") or msg.name.begins_with("right_hand_") or msg.name.begins_with("left_hand_"):
		return
		
	if Engine.is_editor_hint():
		var rec = find_correct_node(msg.name.split("::"))
		if rec != null:
			rec.set_transform(msg.transform)
	else:
		var recipient = modelDictionary[msg.name]
		recipient.set_transform(msg.transform)

# World Building
func _buildModel(_name,attr):	
	# Case 1 Root node
	if _name.split("::").size() == 1:
		
		# special case when a scene is available
		if _useScenes and VRSimModelDatabase.hasScene(_name):
			_handleScene(_name)
			var path = VRSimModelDatabase.getScene(_name)
			#print(" Scene known [",_name,"] ", path)
		
		var base = null
		if attr["isStatic"]:
			base = StaticBody3D.new()
		else:
			base = CharacterBody3D.new()
			# TODO add script
			base.set_script(interactableScript)
			#base.attached()
			
		base.set_name(_name)
		base.transform = attr["transform"]
		add_child(base, true)
		base.set_owner(self)
		
		#print("adding " , base , " to scene")
		return
	
	var _p = _name.split("::")
	if (not attr.has("isCollision") or not attr["isCollision"]) and (not attr.has("isVisual") or not attr["isVisual"]):
		var base := Node3D.new()
		var parent = find_correct_parent(_p,_p[-1])
		base.set_name(_p[-1])
		base.transform = attr["transform"]
		
		if parent != null:
			parent.add_child(base, true)
			base.set_owner(self)
			modelDictionary[_name] = base
		else:
			print("Parent not found " , _p[-2] , "  --  ", _p)
	
	elif (attr.has("isCollision") and attr["isCollision"]) and not _graph.getLink(_p[0])["isStatic"]:
		var base = _createCollision(_p[-1] + "_shape" , attr)
		var remoteTransform = RemoteTransform3D.new()
		remoteTransform.set_name(_p[-1])
		var parent = find_correct_parent(_p,_p[-1])
		var root = find_correct_root(_p,_p[-1])
		if parent != null and root != null:
			root.add_child(base, true)
			base.set_owner(self)
			#base.rotate_x(-1.5708)
			
			# TODO get parent depth and construct node path from that
			#print("Depth: " ,len(_p)-1)
			var remote_path = "../".repeat(len(_p)-1) + base.name
			#print(remote_path)
			
			remoteTransform.set_remote_node(remote_path)#base.get_path())
			parent.add_child(remoteTransform, true)
			remoteTransform.set_owner(self)
			remoteTransform.rotate_x(-1.5708)
			
			modelDictionary[_name] = remoteTransform
		else:
			print("Parent not found " , _p[-2] , "  --  ", _p)
		
		#parent.print_tree_pretty()
	
	elif (attr.has("isVisual") and attr["isVisual"]):
		#print("creating visual for ", _name)
		var base = _createVisual(_p[-1],attr)
		var parent = find_correct_parent(_p,_p[-1])
		if parent != null:
			parent.add_child(base, true)
			base.rotate_x(-1.5708)
			base.set_owner(self)
			modelDictionary[_name] = base
		else:
			print("Parent not found " , _p[-2] , "  --  ", _p)
			
func _createCollision(_name,attr):
	var collisionShape = CollisionShape3D.new()
	collisionShape.name = _name
	var shape = null

	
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

	var mesh = null
	if attr["geometry"] == "box":
		mesh = BoxMesh.new()
		mesh.size = attr["size"]
		
	#FIXME normal rotation needs to be taken into account for this collider
	elif attr["geometry"] == "plane":
		#var size : = Vector3(attr["size"].x,0.001,attr["size"].y)
		mesh = PlaneMesh.new()
		mesh.orientation = mesh.FACE_Z
		meshInstance.rotate_x(3.14159)
		mesh.size = attr["size"]
		
	elif attr["geometry"] == "cylinder":
		mesh = CylinderShape3D.new()
		mesh.height = attr["length"]
		mesh.top_radius = attr["radius"]
		mesh.bottom_radius = attr["radius"]
		
	elif attr["geometry"] == "sphere":
		mesh = SphereShape3D.new()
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
				base_node.rotate_x(1.5708)
				return base_node
				
			elif res is ArrayMesh:
				meshInstance.mesh = res
				meshInstance.rotate_x(1.5708)	
		else:
			print("Coudlnt find file for model: ", file)
		#print(msg["mesh"]["filename"])
		#var path = msg["mesh"]["filename"].split("//")
	else:
		print("Unable to handle mesh")
		print(attr)
		
	if mesh != null:
		meshInstance.mesh = mesh
		if (attr.has("material")):
			var material :StandardMaterial3D = meshInstance.mesh.surface_get_material(0)
			if material == null:
				material = defaultMaterial.duplicate(true)

			# ambient -> albedo
			# diffuse -> fallback for albedo
			# specular
			# emissive -> emissive

			if attr.has("ambient"):
				material.albedo_color = attr["ambient"]
			elif attr.has("diffuse"):
				material.albedo_color = attr["diffuse"]
			if attr.has("emissive"):
				material.emission_enabled = true
				material.emission = attr["emissive"]
			meshInstance.mesh.surface_set_material(0,material)
		else:
			var material : StandardMaterial3D = meshInstance.mesh.surface_get_material(0)
			if material == null:
				var mat = defaultMaterial.duplicate(true)
				meshInstance.mesh.surface_set_material(0,mat)
			
			
	return meshInstance

func _handleScene(_name):
	var path = VRSimModelDatabase.getScene(_name)
	print(" Scene known [",_name,"] ", path)
	var scene :PhysicsBody3D= ResourceLoader.load(path).instantiate() 
	_recursive_add_to_db(scene.name,scene)

func _recursive_add_to_db(_name , _node):
	modelDictionary[_name] = _node
	for child in _node.get_children():
		if child is CollisionShape3D:
			continue
		_recursive_add_to_db(_name + "::" + child.name ,child)

func find_correct_node(p:Array[String],root:Node3D=self):
	root = root.find_child(p[0])
	if root == null:
		print("error finding child ", p)
	if p.size() == 1:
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
