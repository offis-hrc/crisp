extends XRController3D

var active : bool = false

func _ready():
	button_pressed.connect(_onBtnPress)
	button_released.connect(_onBtnRelease)
	
func _process(delta):
	if active:
		print("Teleporting")

func _onBtnPress(btn):
	if btn != "ax_button":
		return 
	
	active = true
	
	
func _onBtnRelease(btn):
	if btn != "ax_button":
		return 

	active = false
