extends Control

@onready var fingerTrackingBtn : CheckButton = $GridContainer/FingerTrackingSetting
@onready var collisionShapeBtn : CheckButton = $GridContainer/CollisionSetting

func _ready():
	collisionShapeBtn.toggled.connect(_on_show_collisionShapes)
	call_deferred("do_setup")

func do_setup():
	var main = null
	for c in get_tree().root.get_children():
		if c is Node3D and c.name == "Main":
			main = c
	if not main:
		return

	print("Found main: ", main)
	print(main.openxr_interface)
	
func _on_show_collisionShapes(value):
	var tree = get_tree()
	tree.debug_collisions_hint = value
	Debugger.log("Toggle showing collision shapes")
	var node_stack: Array[Node] = [tree.get_root()]
	while not node_stack.is_empty():
		var node : Node = node_stack.pop_back()
		if is_instance_valid(node):
			if node is CollisionObject3D:
				var parent: Node = node.get_parent()
				print(parent)
				if parent:
					parent.remove_child(node)
					parent.add_child(node)
			node_stack.append_array(node.get_children())
	
