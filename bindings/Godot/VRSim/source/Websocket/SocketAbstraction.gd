@tool
extends Node

class_name SocketAbstraction

# Global parameters for setting up the Websocket
var url : String = ""
var port : int = 0


# Internal variables
@onready var _socket : WebSocketPeer = WebSocketPeer.new()
var supported_protocols: PackedStringArray = [
]
var tls_options: TLSOptions = TLSOptions.client_unsafe()
var tls = false


@onready var timer := Timer.new()

var _connected : bool = false
var _connecting : bool = false

var _ready_state : WebSocketPeer.State

var _outBuffer : Array[String] = []
var _inBuffer : Array[Dictionary] = []

# ======================
# Accesors
# ======================

func isConnected() -> bool:
	return _connected

func isConnecting() -> bool:
	return _connecting

func getState() -> WebSocketPeer.State:
	return _ready_state

func forceTryConnect() ->void:
	_connect()

func send(endpoint : String, msg : Dictionary) -> void:
	var text_msg = {"endpoint" : endpoint, "data" : msg}
	_outBuffer.append(JSON.stringify(text_msg))

func getMessages() -> Array:
	var tmp = _inBuffer.duplicate()
	_inBuffer.clear()
	return tmp

# ======================
# Logic
# ======================

func _ready():
	timer.wait_time = 1.0
	timer.timeout.connect(_connect)
	add_child(timer)

func _connect():
	if _connected or url.is_empty() or port == 0:
		return
	_socket.close()
	
	var socket_addr = "{tls}://{url}{port}".format({
		"tls" : "wss" if self.tls else "ws",
		"url" : url,
		"port" : ":" + str(port) if port != 0 else ""
	})
	# print("Trying to connect to [",socket_addr,"]")
	_socket.supported_protocols = supported_protocols
	var err = _socket.connect_to_url(socket_addr,tls_options)
	#if err == OK:
		#print("Connected to Socket on : [",socket_addr,"]")
	#else:
		#print("Unable to connect to Socket on : [",socket_addr,"]")
		#_connected = false

func _process(delta):
	_socket.poll()
	_ready_state = _socket.get_ready_state()

	if _connected:
		if _ready_state == WebSocketPeer.STATE_OPEN:
			_handle_open()
		elif _ready_state == WebSocketPeer.STATE_CLOSING:
			_handle_closing()
		elif _ready_state == WebSocketPeer.STATE_CLOSED:
			_handle_closed()
	elif _ready_state == WebSocketPeer.STATE_OPEN:
		var socket_addr = "{tls}://{url}{port}".format({
			"tls" : "wss" if self.tls else "ws",
			"url" : url,
			"port" : ":" + str(port) if port != 0 else ""
		})
		print("Connected to Socket on : [",socket_addr,"]")
		_connected = true
		_connecting = false
	elif _ready_state == WebSocketPeer.STATE_CONNECTING:
		_connecting = true
	else:
		_connected = false
		_connecting = false
	
func _handle_open():
	while _socket.get_available_packet_count():
		var tmp = _socket.get_packet().get_string_from_utf8()
		_inBuffer.append(JSON.parse_string(tmp))
	
	for msg in _outBuffer:
		_socket.send_text(msg)
	_outBuffer.clear()
	
func _handle_closing():
	_connected = false
	_connecting = false
	
func _handle_closed():
	var code = _socket.get_close_code()
	var reason = _socket.get_close_reason()
	print("WebSocket closed with code: %d, reason %s. Clean: %s" % [code, reason, code != -1])
	_connected = false
	_connecting = false
