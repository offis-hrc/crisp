extends Node3D

# =================================
#	Position Synchronisation
# =================================
# This script synchronises the Hand Models positon
# with the Gazebo simualted Hand

var is_right := false
var side_name = "Left"

#@onready var ghostHandRoot := $"../GhostModel"
#@onready var ghostHandMesh : MeshInstance3D = $"../GhostModel/Armature/Skeleton3D/mesh_Hand_Nails_low_R"

var target_pose :Transform3D

func _ready():
	target_pose = $"../GhostModel".transform
	is_right = get_parent().is_right
	if is_right:
		side_name = "Right"
	var endpoint :String= "Hand/"+side_name+"/Get"
	VRSimSocket.subscribe(endpoint, _onHandMsg)

# TODO create Hand message
func _onHandMsg(msg : VRSimMessages.HandState):
	if msg.id != VRSimSocket.clientID:
		return
	#print("Receiving [",msg.id,"==",VRSimSocket.clientID,"]")
	target_pose = msg.pose

# delta * FOLLOW_SPEED -> the transform reaches its target in
# 1/FOLLOW_SPEED seconds
const FOLLOW_SPEED :float = 50

func _process(delta: float) -> void:
	# Set the transform to the Target with some interopolation to make it appear 
	# smother
	set_transform(transform.interpolate_with(target_pose,delta*FOLLOW_SPEED))
	
