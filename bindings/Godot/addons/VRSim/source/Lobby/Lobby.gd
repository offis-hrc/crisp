extends Node3D

@onready var keyboard = $Keyboard
@onready var ui = $UI

func _ready():
	keyboard.visible = false
	keyboard.process_mode = Node.PROCESS_MODE_DISABLED
	SignalBus.toggleXRKeyboard.connect(_on_toggle)

var is_active = false
func _on_toggle(value):
	is_active = value
	if is_active:
		keyboard.visible = true
		keyboard.process_mode = Node.PROCESS_MODE_INHERIT
	else:
		keyboard.visible = false
		keyboard.process_mode = Node.PROCESS_MODE_DISABLED
