@tool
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
@export var hover_thickness : float = 3.0 
@export var grab_color : Color = Color.SLATE_BLUE
@export var grab_thickness : float = 1.0

func _init():
	child_entered_tree.connect(_on_child_entered)
	SignalBus.grab_start.connect(on_grab_start_cb)
	SignalBus.grab_stop.connect(on_grab_stop_cb)
	SignalBus.grab_hover.connect(on_hover_cb)
	
func _on_child_entered(child : Node):
	if child is MeshInstance3D:
		#print(child.name , " entered")
		var highlightMaterial = ShaderMaterial.new()
		highlightMaterial.shader = sourceHighlightShader.duplicate(true)
		
		if child.mesh.surface_get_material(0) == null:
			var mat = defaultMaterial.duplicate(true)
			child.mesh.surface_set_material(0,mat)
			
		highlightMaterial.set_shader_parameter("outline_active" , true)
		highlightMaterial.set_shader_parameter("outline_color" , hover_color)
		highlightMaterial.set_shader_parameter("outline_width" , hover_thickness)
		child.mesh.surface_get_material(0).render_priority = 1
		child.mesh.surface_get_material(0).set_next_pass(highlightMaterial)
	
		meshes.append(child)
	else:
		child.child_entered_tree.connect(_on_child_entered)

func on_hover_cb(trackerHand, obj, _is_hovering):
	if len(meshes) == 0 or self != obj:
		return
	set_hover(_is_hovering)

func on_grab_start_cb(trackerHand, obj):
	if len(meshes) == 0 or self != obj:
		return
		
	set_grab(true)
		
func on_grab_stop_cb(trackerHand, obj):
	if len(meshes) == 0 or self != obj:
		return
		
	set_grab(true)
	
func set_hover(value):
	if value:
		for m : MeshInstance3D in meshes:
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("outline_active" , true)
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("outline_color" , hover_color)
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("outline_width" , hover_thickness)
	else:
		for m : MeshInstance3D in meshes:
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("outline_active" , false)
		
func set_grab(value):
	if value:
		for m : MeshInstance3D in meshes:
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("outline_active" , true)
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("outline_color" , grab_color)
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("outline_width" , grab_thickness)
	else:
		for m : MeshInstance3D in meshes:
			m.mesh.surface_get_material(0).next_pass.set_shader_parameter("outline_active" , false)
