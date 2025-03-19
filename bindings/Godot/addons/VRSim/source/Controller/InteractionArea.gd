extends Area3D

var _shapes : Array[Object] = []

func getClosest():
	return _get_closest()


func _ready():
	body_shape_entered.connect(_on_body_shape_entered)
	body_shape_exited.connect(_on_body_shape_exit)

func _on_body_shape_entered(body_rid: RID, body: Node3D, body_shape_index: int, local_shape_index: int):
		
	var body_shape_owner = body.shape_find_owner(body_shape_index)
	var body_shape_node = body.shape_owner_get_owner(body_shape_owner)
	
	_shapes.append(body_shape_node)

func _on_body_shape_exit(body_rid: RID, body: Node3D, body_shape_index: int, local_shape_index: int):
		
	var body_shape_owner = body.shape_find_owner(body_shape_index)
	var body_shape_node = body.shape_owner_get_owner(body_shape_owner)

	var local_shape_owner = shape_find_owner(local_shape_index)
	var local_shape_node = shape_owner_get_owner(local_shape_owner)
		
	_shapes.erase(body_shape_node)

func _get_closest() ->  PhysicsBody3D:
	var min_distance : float = 10000.0 
	var closest_body : Node3D = null
	for body : Object in _shapes:
		var dist = global_position.distance_to(body.global_position)
		if dist < min_distance:
			min_distance = dist
			closest_body = body
	return closest_body

#func _physics_process(delta):
	#for 
