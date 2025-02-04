@tool
extends Node

# internal variables
@onready var _socket = SocketAbstraction.new()
var _def_func := func(msg) : return msg
var _msgFactory : Dictionary = {
	"Scene/Get": _def_func,
	"Pose/Get": VRSimMessages.Pose.create,
	"PoseArray/Get": VRSimMessages.Pose.create_array,
	"Hand/Get": VRSimMessages.HandState.create,
	"Hand/Left/Get": VRSimMessages.HandState.create,
	"Hand/Right/Get": VRSimMessages.HandState.create,
	"Skeleton/Get": _def_func,
	"Info": _def_func,
	"Request": _def_func,
	"Response": _def_func,
}
var _msgTypes : Dictionary = {
	"Scene/Get": TYPE_DICTIONARY,
	"Pose/Get": VRSimMessages.Pose,
	"PoseArray/Get": TYPE_ARRAY,
	"Hand/Get": VRSimMessages.HandState,
	"Hand/Left/Get": VRSimMessages.HandState,
	"Hand/Right/Get": VRSimMessages.HandState,
	"Skeleton/Get": TYPE_DICTIONARY,
	"Info": TYPE_DICTIONARY,
	"Request": TYPE_DICTIONARY,
	"Response": TYPE_DICTIONARY,
}

var last_connected = false

class Statistics:
	var msgFreq = {}
	var _msgCount = {}
	var period = 100
	func recordMsg(endpoint):
		if _msgCount.has(endpoint):
			_msgCount[endpoint] += 1
		else:
			_msgCount[endpoint] = 1
	
	func processFreq():
		for key in _msgCount:
			msgFreq[key] = _msgCount[key]/period
			_msgCount[key] = 0

var statistics = Statistics.new()

var clientID :int= -1

signal connected
signal disconnected

func _ready():
	_socket.name = "SocketAbstraction"
	add_child(_socket)
	subscribe("Info" , _on_info)
	# if it is not in the editor send the enter VR message
	if not Engine.is_editor_hint():
		start()
		#var msg = {"id" : 77}
		#_socket.send("VR/Enter", msg)


func _on_info(msg : Dictionary):
	if msg["type"] == "new_user" or msg["type"] == "info":
		clientID = int(msg["answer"])
		connected.emit()

func start():
	if _socket.isConnected() or _socket.isConnecting():
		return
	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	_socket.url = settings.url
	_socket.port = settings.port
	var socket_addr = "{tls}://{url}{port}".format({
		"tls" : "wss" if _socket.tls else "ws",
		"url" : _socket.url,
		"port" : ":" + str(_socket.port)
	})
	#print(socket_addr)
	_socket.forceTryConnect()

# ======================
# Accessors
# ======================

func send(endpoint : String, msg : Dictionary):
	_socket.send(endpoint, msg)

func subscribe(endpoint : String, callback : Callable):
	if not has_signal(endpoint):
		add_user_signal(endpoint, [{"name":endpoint , "type" : _msgTypes[endpoint]}] )
	if is_connected(endpoint,callback):
		return
	connect(endpoint, callback, 1)
	var subRequest = {
		"id" : 99,
		"type" : "Subscribe",
		"ask"  : endpoint
	}
	_socket.send("Request",subRequest)
	
# ======================
# Logic
# ======================
var last_t = Time.get_ticks_msec()

func _process(delta):
	if not _socket.isConnected():
		if last_connected:
			last_connected = false
			disconnected.emit()
		return
	
	if last_connected == false:
		last_connected = true
		print("Emitting Connected")
		# Request user id info
		var msg = {
			"id" : "77",
			"type" : "Info",
			"ask" : ""
		}
		send("Request",msg)
	
	for msg in _socket.getMessages():
		#print("Socket: ", msg["endpoint"])
		if not has_signal(msg["endpoint"]):
			return
		var data = _msgFactory[msg["endpoint"]].call(msg)
		emit_signal(msg["endpoint"], data)
		statistics.recordMsg(msg["endpoint"])

#func debugCB(msg):
	#print("DEBUG: ", msg)
	#if (last_t - Time.get_ticks_msec()) > 1000:
		#last_t = Time.get_ticks_msec() 
		#statistics.processFreq()
		#for key in statistics.msgFreq:
			#print(key , "  ->  ", statistics.msgFreq[key])
