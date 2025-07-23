@tool
extends Node

class_name WorldGraph

signal initilized
signal update

# ======================
## Interface
# ======================
# How often the World Graph is checked for updates in Hz
@export var worldUpdateInterval = 1

#func updateTransform(_name:String,t : Transform3D):
	#_g.update(_name,"transform",t) 

func hasLink(_name : String):
	return _g._nodes.has(_name)
	
func getLink(_name : String):
	return _g.getN(_name)

func getModelPaths():
	var paths = {}
	for _name in _g._nodes:
		if _g.getN(_name).has("geometry") and _g.getN(_name)["geometry"] == "mesh":
			paths[_name] = _g.getN(_name)["filename"]
	return paths
	
func debugPrint():
	pass

func hasInitilized():
	return _initilized

func getNewNodes():
	return _g.getNewNodes()

# TODO implement
func getDeltedNodes():
	return []

# ======================
# Logic
# ======================

var _initilized := false



class Graph:
	var _nodes : Dictionary
	var updates = []
	var newNodes = []
	var hasNodeUpdate := false
	
	func hasN(_name:String):
		return _nodes.has(_name)
	
	func addN(_name : String) -> bool:
		var newN :bool= false
		var p = _name.split("::")
		var _concat_name = ""
		for parent in p: 
			_concat_name += parent
			if not _nodes.has(_name):
				_nodes[_name] = {}
				newNodes.append(_name)
				hasNodeUpdate = true
				newN = true
			_concat_name += "::"
		return newN
		
	func getN(_name : String):
		return _nodes[_name]

	func update(_name, attr , value, push_update = true):
		if push_update and _nodes[_name].has(attr) and _nodes[_name][attr] == value:
			return
		#print(_name, " -> ", attr , " is updated")
		_nodes[_name][attr] = value
		if push_update:
			updates.append([_name,attr])
	
	func getUpdates():
		var tmp = updates.duplicate()
		updates.clear()
		return tmp
	
	func getNewNodes():
		var tmp = newNodes.duplicate()
		newNodes.clear()
		return tmp
		
var _g := Graph.new()

var is_sub = false
func _init():
	print("Loading world graph")
	
	VRSimSocket.subscribe("Scene/Get", _sceneMsgCallback)
	is_sub = true
	
func _sceneMsgCallback(msg : Dictionary):
		
	for model in msg["models"]:
		# filter models here
		#if model["name"].begins_with("vrsim_"):
			#continue
			
		_processModelMsg(model)
	
	if not _initilized:
		initilized.emit()
		Debugger.log("World Graph has Initilized")
		_initilized = true
	
	# only start building world, etc when the client ID is received
	if _g.hasNodeUpdate and VRSimSocket.clientID != -1:
		update.emit()
		_g.hasNodeUpdate = false

	
	
func _processModelMsg(msg : Dictionary):
	#return
	#print("Processing\n",msg)
	_g.addN(msg["name"])
	
	var obj_position: Vector3 = Vector3.ZERO#VRSimMessages.fromGazeboV3(Vector3.ZERO)
	if msg.has("position"):
		obj_position = VRSimMessages.fromGazeboV3(
			VRSimMessages.MsgToV3(msg["position"])
		)
	
	var obj_orientation: Quaternion =  Quaternion.IDENTITY #Quaternion(Vector3.RIGHT, -1.5708)
	if msg.has("orientation"):
		#print(msg["name"] , " :: ", msg["orientation"])
		obj_orientation= VRSimMessages.fromGazeboQ(
			VRSimMessages.MsgToQ(msg["orientation"])
		)
	
	
	#_g.update(msg["name"],"orientation",obj_orientation) 
	_g.update(msg["name"],"transform",Transform3D(Basis(obj_orientation),obj_position),false) 
	
	
	_g.update(msg["name"],"isStatic",msg["isStatic"]) 
	_g.update(msg["name"],"isCollision",msg["isCollision"]) 
	
	var is_visual = false
	if msg.has("box"):
		is_visual = true
		_g.update(msg["name"],"geometry","box")
		
		var size : Vector3 = abs(VRSimMessages.fromGazeboV3(VRSimMessages.MsgToV3(msg["box"]["size"])))
		_g.update(msg["name"],"size",size)
		
	elif msg.has("plane"):
		is_visual = true
		_g.update(msg["name"],"geometry","plane")
		
		var normal : Vector3 = abs(VRSimMessages.fromGazeboV3(
			VRSimMessages.MsgToV3(msg["plane"]["normal"])
		))
		var size :Vector2 = VRSimMessages.MsgToV2(msg["plane"]["size"])
		_g.update(msg["name"],"normal",normal)
		_g.update(msg["name"],"size",size)
		
	elif msg.has("mesh"):
		is_visual = true
		_g.update(msg["name"],"geometry","mesh")
		var filename = msg["mesh"]["filename"]
		_g.update(msg["name"],"filename", filename)
		
	elif msg.has("cylinder"):
		is_visual = true
		_g.update(msg["name"],"geometry","cylinder")
		var height : float = msg["cylinder"]["length"]
		var radius : float = msg["cylinder"]["radius"]
		_g.update(msg["name"],"length",height)
		_g.update(msg["name"],"radius",radius)

	elif msg.has("capsule"):
		is_visual = true
		_g.update(msg["name"],"geometry","capsule")
		var height : float = msg["capsule"]["length"]
		var radius : float = msg["capsule"]["radius"]
		_g.update(msg["name"],"length",height)
		_g.update(msg["name"],"radius",radius)

	elif msg.has("sphere"):
		is_visual = true
		_g.update(msg["name"],"geometry","sphere")
		var radius : float = msg["sphere"]["radius"]
		_g.update(msg["name"],"radius",radius)
		
	for model in msg["models"]:
		_processModelMsg(model)
	
	if is_visual and not msg["isCollision"]:
		_g.update(msg["name"],"isVisual",true)
		
		# Material
		if msg.has("material"):
			_g.update(msg["name"],"material","BaseMaterial3D")
			if msg["material"].has("ambient"):
				var ambient = Color(
					msg["material"]["ambient"]["r"],
					msg["material"]["ambient"]["g"],
					msg["material"]["ambient"]["b"],
					msg["material"]["ambient"]["a"]
				)
				_g.update(msg["name"],"ambient",ambient)
				
			if msg["material"].has("diffuse"):
				var diffuse = Color(
					msg["material"]["diffuse"]["r"],
					msg["material"]["diffuse"]["g"],
					msg["material"]["diffuse"]["b"],
					msg["material"]["diffuse"]["a"]
				)
				_g.update(msg["name"],"diffuse",diffuse)

				
			if msg["material"].has("specular"):
				var specular = Color(
					msg["material"]["specular"]["r"],
					msg["material"]["specular"]["g"],
					msg["material"]["specular"]["b"],
					msg["material"]["specular"]["a"]
				)
				_g.update(msg["name"],"specular",specular)
			
			if msg["material"].has("emissive"):
				var emissive = Color(
					msg["material"]["emissive"]["r"],
					msg["material"]["emissive"]["g"],
					msg["material"]["emissive"]["b"],
					msg["material"]["emissive"]["a"]
				)
				_g.update(msg["name"],"emissive",emissive)
