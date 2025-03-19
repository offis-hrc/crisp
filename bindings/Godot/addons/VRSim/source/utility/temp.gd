@tool
extends Node3D

@export var start:bool:
	set(value):
		if Engine.is_editor_hint():
			_start()

@export var maniuplate_model : Node3D
@export var refference_model :Node3D

func _gather_end_nodes(parent, arr, condition):
	if parent.name.ends_with(condition):# or parent.name.ends_with("_remote"):
		arr.append(parent)
	for child in parent.get_children():
		_gather_end_nodes(child, arr, condition)
	return arr

func _add_prefix(parent,condition : Callable,prefix="",posfix=""):
	if condition.call(parent):
		parent.name = prefix + parent.name + posfix
	for child in parent.get_children():
		_add_prefix(child,condition,prefix,posfix)
		
func _start():
	print("Starting")
	var dup = maniuplate_model.duplicate()
	dup.name = "duplicate"
	add_child(dup,true)
	dup.set_owner(get_tree().get_edited_scene_root())
	
	var m_nodes_vis = []
	m_nodes_vis = _gather_end_nodes(dup,m_nodes_vis,"_visual")
	 
	var r_nodes_vis = []
	r_nodes_vis = _gather_end_nodes(refference_model,r_nodes_vis,"_visual")

	var m_nodes_rt = []
	m_nodes_rt = _gather_end_nodes(dup,m_nodes_rt,"_remote")
	 
	var r_nodes_rt = []
	r_nodes_rt = _gather_end_nodes(refference_model,r_nodes_rt,"_remote")
		
	for i in range(len(m_nodes_vis)):
		var m_vis :Node3D= m_nodes_vis[i]
		var r_vis :Node3D= r_nodes_vis[i]
		var m_rt :Node3D= m_nodes_rt[i]
		var r_rt :Node3D= r_nodes_rt[i]
		if m_vis.name != r_vis.name or m_rt.name != r_rt.name:
			print("Problem")
			break

		if i >= 2:
			var vis_geom = m_vis.get_parent_node_3d()
			var rt_geom = m_rt.get_parent_node_3d()
			var link = vis_geom.get_parent_node_3d()
			var offset = Node3D.new()
			offset.name = "offset"
			
			link.add_child(offset)
			offset.set_owner(self)
		
			offset.position = -vis_geom.position
			vis_geom.reparent(offset,false)
			rt_geom.reparent(offset,false)
		
		m_vis.set_global_transform(r_vis.global_transform)
		m_rt.set_global_transform(r_rt.global_transform)
		#m.position -= temp_position

	var cond = func(obj : Node3D):
		return obj.name.begins_with("link")
	_add_prefix(maniuplate_model,cond,"fp3_")
