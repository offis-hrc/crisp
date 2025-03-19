extends Control

@onready var collisionShapeBtn : CheckButton = $HBoxContainer/CheckButton

func _ready():
	collisionShapeBtn.toggled.connect(_on_show_collisionShapes)
	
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
	
	#if value:
		#EngineDebugger.
