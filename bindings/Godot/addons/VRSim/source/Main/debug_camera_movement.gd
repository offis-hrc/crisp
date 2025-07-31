extends XRCamera3D

var target : Transform3D
var targetL : Transform3D
var targetR : Transform3D

@export var leftC : XRController3D
@export var rightC : XRController3D
@export var enabled :bool = true

func _ready():
	getTargets()

func getTargets():
	target = global_transform
	target.origin.x += randf_range(-1,1)
	target.origin.z += randf_range(-1,1)
	
	targetL = target
	targetL.origin.y -= 0.4 + randf_range(-1,1)/10
	targetL.origin.x += randf_range(-1,1)/8
	targetL.origin.z += randf_range(-1,1)/8

	targetR = target
	targetR.origin.y -= 0.4 + randf_range(-1,1)/10
	targetR.origin.x += randf_range(-1,1)/8
	targetR.origin.z += randf_range(-1,1)/8

func _physics_process(delta):
	if not enabled:
		return
		
	if global_position.distance_to(target.origin) < 0.2:
		getTargets()
	
	var SCALE = 0.2
	
	global_transform = global_transform.interpolate_with(target, delta*SCALE)
	leftC.global_transform = leftC.global_transform.interpolate_with(targetL, delta*SCALE)
	rightC.global_transform = rightC.global_transform.interpolate_with(targetR, delta*SCALE)
