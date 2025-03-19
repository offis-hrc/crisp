extends CanvasLayer

var is_active = false

func _ready():
	SignalBus.toggleXRKeyboard.connect(_on_toggle)
	for child in $ColorRect/HBoxContainer.get_children():
		if child is MarginContainer:
			var btn:Button = child.get_child(0)
			btn.button_up.connect(_on_button.bind(btn.text))
			
func _on_toggle(value):
	is_active = value

func _on_button(key:String):
	Debugger.log("Keyboard: " + key)
	SignalBus.sendXRKeyboard.emit(key)
