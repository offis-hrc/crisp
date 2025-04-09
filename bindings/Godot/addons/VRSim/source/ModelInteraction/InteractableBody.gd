#@tool
extends PhysicsBody3D

# This script is responsible for creating the shader outline 
# effect when a collider is hovered. 
# It is currently not working correctly

class_name InteractableBody3D

var meshes : Array[MeshInstance3D]

#var meshInstance : MeshInstance3D = null
var sourceHighlightShader : Shader = preload("res://addons/VRSim/assets/shader/highlight.gdshader")
var defaultMaterial : StandardMaterial3D = preload("res://addons/VRSim/assets/materials/default.tres")
#@onready var highlightMaterial = ShaderMaterial.new()

var is_hovered : bool = false
var is_grabed : bool = false
var shader_active : bool = true
var is_active : bool = false

@export var hover_color : Color = Color.FOREST_GREEN
@export var hover_thickness : float = 0.02
@export var grab_color : Color = Color.SLATE_BLUE
@export var grab_thickness : float = 0.02

#@export_tool_button("Hello") var hello_action = hello

var _shape2collision : Dictionary = {}

func _recursive_decent(node : Node3D, remove = ""):
	var s = node.name.split("_")
	if len(s) > 3:
		if node.name.split("_")[-2] == "geom":
			remove = node.get_parent().name
	#if (node.name.get_slice("_",-1)):
	if not remove.is_empty():
		var new_name = node.name.get_slice(remove + "_",1)
		node.set_name(new_name)
	for child in node.get_children():
		if child is MeshInstance3D:
			continue
		_recursive_decent(child,remove)

func hello():
	_recursive_decent(self)
	#for child in self.get_children():
		#if child is CollisionShape3D:
			#print(child.name, child.name.rfind("geom"))
			#var new_name = child.name.erase(0,child.name.rfind("geom"))
			#print(new_name)


	

func _init():
	print("Initilized Model: ", name)
	if not child_entered_tree.is_connected(_on_child_entered):
		child_entered_tree.connect(_on_child_entered)
		
	var error
	error = SignalBus.connect("cnt_hover_start" , _on_hover_start , CONNECT_DEFERRED)
	if error != OK:
		Debugger.log("[{0}] cnt_hover_start not connecting {1}".format([name,error]), Debugger.LOG_LEVEL.WARNING)
	
	error = SignalBus.connect("cnt_hover_stop"  , _on_hover_stop  , CONNECT_DEFERRED)
	if error != OK:
		Debugger.log("[{0}] cnt_hover_stop not connecting {1}".format([name,error]), Debugger.LOG_LEVEL.WARNING)
	
	error = SignalBus.connect("cnt_grab_start"  , _on_grab_start  , CONNECT_DEFERRED)
	if error != OK:
		Debugger.log("[{0}] cnt_grab_start not connecting {1}".format([name,error]), Debugger.LOG_LEVEL.WARNING)
	
	error = SignalBus.connect("cnt_grab_stop"  , _on_grag_stop   , CONNECT_DEFERRED)
	if error != OK:
		Debugger.log("[{0}] cnt_grab_stop not connecting {1}".format([name,error]), Debugger.LOG_LEVEL.WARNING)

func _ready():
	var children = get_children()
	#print("----------")
	while not children.is_empty():
		var child :Node3D= children.pop_back()
		children.append_array(child.get_children())
		if child is RemoteTransform3D:
			print(child.get_node(child.remote_path))
			var shape = child.get_node(child.remote_path)
			if not shape:
				continue
			_shape2collision[shape.name] = child.get_parent_node_3d()
	
	#print(name)
	#print(_shape2collision)
	
	#SignalBus.cnt_hover_start.connect(_on_hover_start)
	#SignalBus.cnt_hover_stop.connect(_on_hover_stop)
	#SignalBus.cnt_grab_start.connect(_on_grab_start)
	#SignalBus.cnt_grab_stop.connect(_on_grag_stop)
	
	#var timer := Timer.new()
	#timer.wait_time = 1.0
	#timer.one_shot = false # don't loop, run once
	#timer.autostart = true # start timer when added to a scene
	#timer.timeout.connect(_debug)
	#add_child(timer)
	#timer.start()
	


#func _debug():
	#print("Debugg")
	#if hover_active == false and grab_active == false:
		#set_hover(true)
	#elif hover_active == true and grab_active == false:
		#set_grab(true)
	#else:
		#set_grab(false)
		

func _on_child_entered(child : Node):
	if child is MeshInstance3D and child.mesh != null :
		#print(child.name , " entered")
		var highlightMaterial = ShaderMaterial.new()
		highlightMaterial.shader = sourceHighlightShader.duplicate(true)
		
		if child.mesh.surface_get_material(0) == null:
			var mat = defaultMaterial.duplicate(true)
			child.mesh.surface_set_material(0,mat)
		
		#Debugger.log("Interactable Body: "+ str(child.mesh.surface_get_material(0).albedo_color))
		child.mesh.surface_get_material(0).render_priority = 1
		child.mesh.surface_get_material(0).set_next_pass(highlightMaterial)
		child.mesh.surface_get_material(0).next_pass.set_shader_parameter("color" , hover_color)
		child.mesh.surface_get_material(0).next_pass.set_shader_parameter("size" , 0.1)
		#Debugger.log("Interactable Body: "+ str(child.mesh.surface_get_material(0).get_next_pass()))

		#print(child.mesh.surface_get_material(0).next_pass)
	
		meshes.append(child)
	else:
		child.child_entered_tree.connect(_on_child_entered)


var hover_on_right = false
var grab_on_right = false
var hover_active = false
var grab_active = false

func _on_hover_start(right_controller:bool,hovered_node:Node3D):
	
	if grab_active or self != hovered_node.get_parent_node_3d():
		return
	hover_on_right = right_controller
	set_hover(true)
	#Debugger.log("Start Hover" + self.name)

func _on_hover_stop(right_controller:bool):
	if hover_on_right != right_controller:
		return
	set_hover(false)
	#Debugger.log("Stopped Hover "+ self.name)

func _on_grab_start(right_controller:bool,grabed_node:Node3D):
	if self != grabed_node.get_parent_node_3d():
		return
	grab_on_right = right_controller
	set_grab(true)
	#Debugger.log("Start Grab" + self.name)
		
func _on_grag_stop(right_controller:bool):
	if grab_on_right != right_controller:
		return
	set_grab(false)
	#Debugger.log("Stopped Grabed " + self.name)

func on_grab_start_cb(obj):
	if len(meshes) == 0 or self != obj:
		return
		
	set_grab(true)
		
func on_grab_stop_cb(trackerHand, obj):
	if len(meshes) == 0 or self != obj:
		return
		
	set_grab(true)
	
func set_hover(value):
	#Debugger.log("Hovering: " + name)
	if value:
		hover_active = true
		for m : MeshInstance3D in meshes:
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("color" , hover_color)
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("size" , 1+hover_thickness)
	else:
		for m : MeshInstance3D in meshes:
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("size" , 0.1)
	hover_active = value
		
func set_grab(value):
	#Debugger.log("Grabbing: " + name)
	grab_active = value
	if value:
		hover_active = false
		for m : MeshInstance3D in meshes:
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("color" , grab_color)
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("size" , 1+grab_thickness)	
	else:
		for m : MeshInstance3D in meshes:
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("size" , 0.1)
