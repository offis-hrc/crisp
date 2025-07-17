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
	var endpoint :String= "Hand/"+side_name+"/Get"
	VRSimSocket.subscribe(endpoint, _onHandMsg)

	_offset_rotation = _offset_rotation.rotated(Vector3.RIGHT,deg_to_rad(-90))

	# TODO add info on physics backbone to Info and if its 
	# mujoco rotate the hand by 180 degree
	VRSimSocket.subscribe("Info", _onInfo)
	#$"Armature".rotate_z(PI)
	
func _onInfo(msg : Dictionary):
	pass

# TODO create Hand message
#var c = 0
#var t = Time.get_ticks_msec()
func _onHandMsg(msg : VRSimMessages.HandState):
	
	#FIXME use clientID to get the correct hand msg
	#This seems currently broken as the mujoc interface 
	#doesnt handle back transfer of repr id to client id
	if self.id == -1 and VRSimSocket.clientID != -1 :
		#Debugger.log("I am " + str(VRSimSocket.clientID) + "")
		self.id = VRSimSocket.clientID
	
	#Debugger.log("I am " + str(self.id) + " >> msg " + str(msg.id) )
	
	# TODO reanable when proper hand spawning is implemented in mujoco
	#if msg.id != self.id or msg.right != is_right:
	#	return
	
	#c += 1
	
	#print(msg)
	#if msg.right != is_right:
		#return
		
	var quat :Quaternion= msg.pose.basis.get_rotation_quaternion()

	var pos :Vector3 = msg.pose.origin
	#if is_right:
		#print(msg.pose)
		
	target_pose = _offset_rotation * Transform3D(Basis(quat),pos)
	
	#set_global_transform(targetPose)
# delta * FOLLOW_SPEED -> the transform reaches its target in
# 1/FOLLOW_SPEED seconds
const FOLLOW_SPEED :float = 100

func _physics_process(delta: float) -> void:
	## Set the transform to the Target with some interopolation to make it appear 
	## smother
	#set_transform(transform.interpolate_with(target_pose,delta*FOLLOW_SPEED))
	
	# no interpolation as hands wherem oving slowly
	set_transform(target_pose)
	
	var ghost_dist := global_position.distance_to(ghost_model.global_position)
	
	#var now = Time.get_ticks_msec()
	#if (now - t) > 4000 and is_right:
		#t = now
		#Debugger.log("Hand Dist: "+ str(ghost_dist))
		
	if ghost_dist < 0.03:
		ghost_mesh.visible = false
	else:
		ghost_mesh.visible = true
