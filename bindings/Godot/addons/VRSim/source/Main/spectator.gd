extends Node3D

var activeUsers = []

func _ready():	
	print("Spectator Spawn")
	VRSimSocket.subscribe("Info", _onInfo)

	var userInfo = {
		"id" : 77,
		"type" : "Info",
		"ask"  : "activeUserList"
	}
	VRSimSocket.send("Request",userInfo)

	$requestTimer.timeout.connect(_onTimeout)
	$requestTimer.start()
	
func _onTimeout():
	var userInfo = {
		"id" : 77,
		"type" : "Info",
		"ask"  : "activeUserList"
	}
	VRSimSocket.send("Request",userInfo)

func _onInfo(msg):
	if msg["type"] != "activeUserList":
		return
		
	print("INFO")
	print(msg)
	var users = msg["answer"].split(";")
	print(users)
