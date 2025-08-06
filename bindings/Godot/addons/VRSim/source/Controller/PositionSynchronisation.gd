extends Node3D

# =================================
#	Position Synchronisation
# =================================
# This script synchronises the Hand Models positon
# with the Gazebo simualted Hand

var is_right := false
var side_name = "Left"
var origin : Node3D
var id  : int = -1
#@onready var ghostHandRoot := $"../GhostModel"
#@onready var ghostHandMesh : MeshInstance3D = $"../GhostModel/Armature/Skeleton3D/mesh_Hand_Nails_low_R"

var target_pose :Transform3D
var _offset_rotation := Transform3D.IDENTITY
@onready var ghost_model : Node3D = $"../GhostModel"
@onready var ghost_mesh = $"../GhostModel/Armature/Skeleton3D"
func _ready():
	target_pose = ghost_model.transform
	is_right = get_parent().is_right
	#origin = get_parent().VROrigin
	#print(origin)
	
	if is_right:
		side_name = "Right"
	#var endpoint :String= "Hand/"+side_name+"/Get"
	#VRSimSocket.subscribe(endpoint, _onHandMsg)
	VRSimSocket.subscribe("Hand/Get", _onHandMsg)

	_offset_rotation = _offset_rotation.rotated(Vector3.RIGHT,deg_to_rad(-90))

	# TODO add info on physics backbone to Info and if its 
	# mujoco rotate the hand by 180 degree
	VRSimSocket.subscribe("Info", _onInfo)
	#$"Armature".rotate_z(PI)
	
func _onInfo(msg : Dictionary):
	pass

# TODO create Hand message
var c = 0
var t = Time.get_ticks_msec()
func _onHandMsg(msg : Array[VRSimMessages.HandState]):

	if self.id == -1 and VRSimSocket.clientID != -1 :
		#Debugger.log("I am " + str(VRSimSocket.clientID) + "")
		self.id = VRSimSocket.clientID
		print("GOT MY ID : " , self.id)
	
	
	#print("----------")
	for state in msg:
		# TODO reanable when proper hand spawning is implemented in mujoco
		#print("[{0}] : {1}".format([self.id, state.id]))
		if state.id != self.id or state.right != is_right:
			continue

		var quat :Quaternion= state.pose.basis.get_rotation_quaternion()
		var pos :Vector3 = state.pose.origin
		target_pose = _offset_rotation * Transform3D(Basis(quat),pos)
		c += 1
		
	#if Time.get_ticks_msec() - t >= 1000:
		#print("[",self.id,"|"+side_name+ "] ",c, " Msg/Sec")
		#c = 0
		#t = Time.get_ticks_msec()
	
	
	#set_global_transform(targetPose)
# delta * FOLLOW_SPEED -> the transform reaches its target in
# 1/FOLLOW_SPEED seconds
const FOLLOW_SPEED :float = 100

func _physics_process(delta: float) -> void:
	## Set the transform to the Target with some interopolation to make it appear 
	## smother
	#set_transform(transform.interpolate_with(target_pose,delta*FOLLOW_SPEED))
	
	# no interpolation as hands wherem oving slowly
	set_global_transform(target_pose)
	
	var ghost_dist := global_position.distance_to(ghost_model.global_position)
	
	#var now = Time.get_ticks_msec()
	#if (now - t) > 4000 and is_right:
		#t = now
		#Debugger.log("Hand Dist: "+ str(ghost_dist))
		
	if ghost_dist < 0.1:
		ghost_mesh.visible = false
	else:
		ghost_mesh.visible = true
