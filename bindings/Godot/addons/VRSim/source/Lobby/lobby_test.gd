extends Timer


var i = 0
var text = "111.222.333.44499999"

func _ready():
	timeout.connect(_on_timeout)
	SignalBus.toggleXRKeyboard.emit()

func _on_timeout():
	if i >= 18:
		stop()
		print("Done")
		return
	
	SignalBus.pressXRKeyboard.emit(text[i])
	i += 1
