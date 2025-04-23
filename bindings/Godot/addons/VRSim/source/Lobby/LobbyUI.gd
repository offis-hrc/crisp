extends CanvasLayer

@onready var url_btn : Button = $Control/MarginContainer/VBoxContainer/HBoxContainer2/Button
@onready var port_btn : Button = $Control/MarginContainer/VBoxContainer/HBoxContainer/Button
@onready var spectate_btn : CheckButton = $Control/MarginContainer/VBoxContainer/HBoxContainer4/Button
@onready var connect_btn : Button = $Control/MarginContainer/VBoxContainer/HBoxContainer3/Button2
@onready var connect_valid : ColorRect = $Control/MarginContainer/VBoxContainer/HBoxContainer3/ColorRect
@onready var user_text : Label = $Control/MarginContainer/VBoxContainer/Label
@onready var join_btn : Button = $Control/MarginContainer/VBoxContainer/Button

func _ready():
	
	var margin_value = 10
	$Control/MarginContainer.add_theme_constant_override("margin_top", margin_value)
	$Control/MarginContainer.add_theme_constant_override("margin_left", margin_value)
	$Control/MarginContainer.add_theme_constant_override("margin_bottom", margin_value)
	$Control/MarginContainer.add_theme_constant_override("margin_right", margin_value)

	var settings : VRSimSettings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	
	url_btn.text = settings.url
	url_btn.button_up.connect(_on_url_btn)
	
	port_btn.text = str(settings.port)
	port_btn.button_up.connect(_on_port_btn)
	
	SignalBus.sendXRKeyboard.connect(_on_keybord)
	
	VRSimSocket.connected.connect(_on_connect)
	VRSimSocket.disconnected.connect(_on_disconnect)
	_on_disconnect()
	
	SignalBus.pressXRKeyboard.connect(_on_keybord)
	
	connect_btn.text = "Connect"
	connect_btn.button_up.connect(_on_connect_btn)
	
	join_btn.button_up.connect(_on_join_btn)
	join_btn.text = "Join"
	join_btn.disabled = false
	spectate_btn.button_up.connect(_on_spectate_btn)
	# Debug test
	# on_connect_btn()
	
	
var url_active = false
var port_active = false

func _on_spectate_btn(toggle):
	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	settings.participant = not toggle
	var t = "Spectator"
	if settings.participant:
		t = "Participant"
	Debugger.log("Changing type to ", t)
	ResourceSaver.save(settings, "res://addons/VRSim/settings.tres")

func _on_url_btn():
	port_active = false
	url_active = not url_active
	if url_active:
		url_btn.text = ""
		Debugger.log("Toggle Keyboard")
		SignalBus.toggleXRKeyboard.emit(true)
	else:
		var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
		settings.url = url_btn.text
		ResourceSaver.save(settings, "res://addons/VRSim/settings.tres")
		
	if not port_active and not  url_active:
		SignalBus.toggleXRKeyboard.emit(false)

func _on_port_btn():
	url_active = false
	port_active = not port_active
	if port_active:
		Debugger.log("Toggle Keyboard")
		port_btn.text = ""
		SignalBus.toggleXRKeyboard.emit(true)
	else:
		var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
		settings.port = int(port_btn.text)
		ResourceSaver.save(settings, "res://addons/VRSim/settings.tres")
	
	if not port_active and not  url_active:
		SignalBus.toggleXRKeyboard.emit(false)
	
var connecting = false
func _on_connect_btn():
	if not connecting:
		if VRSimSocket.isConnected():
			Debugger.log("Already connected")
			_on_connect()
		else:
			connecting = true
			VRSimSocket.start()
			connect_btn.text = "Connecting ..."
	else:
		connecting = false
		VRSimSocket.stop()
		connect_btn.text = "Connect"

func _on_connect():
	connect_btn.text = "Connected"
	connect_valid.color = Color.LIME_GREEN
	user_text.text = "User ["+str(VRSimSocket.clientID)+"]"
	join_btn.disabled = false
	
func _on_disconnect():
	connect_btn.text = "Connect"
	connect_valid.color = Color.RED
	user_text.text = "User [ ]"
	#join_btn.disabled = true

func _on_keybord(key):
	#print("Keyboard key, ", key)
	print("URL Active ", url_active)
	print("Port Active ", url_active)
	if url_active:
		_url_key(key)
	elif port_active:
		_port_key(key)

func _url_key(key):

	if key=="Enter":
		url_active = false
		SignalBus.toggleXRKeyboard.emit()

	var split = url_btn.text.split(".")
	
	if len(split) == 4 and len(split[3]) == 3:
		return

	if len(split[-1]) == 3 and key != ".":
		return
	if len(url_btn.text) > 0 and url_btn.text[-1] == "." and key == ".":
		return

	url_btn.text += key
	split = url_btn.text.split(".")
	if len(split) != 4 and url_btn.text[-1] != "." and len(split[-1]) == 3:
		url_btn.text += "."
		return
	
func _port_key(key):

	if key=="Enter":
		port_active = false
		SignalBus.toggleXRKeyboard.emit()
	
	if len(port_btn.text) >= 4:
		return
	port_btn.text += key

func _on_join_btn():
	join_btn.text = "loading..."
	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	var type = "participant" 
	if not settings.participant:
		type = "spectator" 
	var msg = {"id" : 77, "type" : "VR/Enter", "ask" : type}
	VRSimSocket.send("VR/Enter", msg)
	Debugger.log("entering as " + type)
	SignalBus.changeScene.emit("sim")
