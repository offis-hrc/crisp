extends XRCamera3D

var target : Transform3D

func _ready():
	target = global_transform
	target.origin.x += randf_range(-1,1)
	target.origin.z += randf_range(-1,1)
	print("Target: ", target.origin)

func _physics_process(delta):
	
	if global_position.distance_to(target.origin) < 0.2:
		target = global_transform
		target.origin.x += randf_range(-1,1)
		target.origin.z += randf_range(-1,1)
	
	global_transform = global_transform.interpolate_with(target, delta*2)
