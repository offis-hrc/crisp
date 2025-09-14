extends XRController3D

var active : bool = true
enum Mode {
	POSITION,
	ROTATION
}
@export var joystick_action : String = "primary"
@export var mode : Mode = Mode.POSITION 
@export var scaling : Vector2 = Vector2(0.1,0.1)
@export var target : Node3D
@export var reference : Node3D

var joystick : Vector2
@onready var player_body : XRToolsPlayerBody = $"../PlayerBody"

func _ready():
	pass
	
func _process(delta):
	if not active:
		return
	
	joystick = get_vector2(joystick_action)
	#print(joystick)
	if joystick.is_zero_approx():
		return
		
	joystick = joystick * scaling
	
	
	
	if mode == Mode.POSITION:

		var local_dir := Vector3(-joystick.x,0,joystick.y)
		var target_transform = reference.global_transform.translated_local(local_dir)
		var world_dir :Vector3 = reference.global_position - target_transform.origin
		world_dir.y = 0
		target.global_position += world_dir

		
	else:
		
		var power = joystick.x
		player_body.rotate_player(power)
		#var last_target_transform :Transform3D= reference.global_transform.rotated(Vector3.UP,power)
		#
		#var new_transform :Transform3D= last_target_transform
		#new_transform.basis.y = Vector3.UP
		#new_transform.basis.x = new_transform.basis.y.cross(new_transform.basis.z).normalized()
		#new_transform.basis.z = new_transform.basis.x.cross(new_transform.basis.y).normalized()
		
		
		
		#Debugger.log("Rotation: " + str(joystick))
