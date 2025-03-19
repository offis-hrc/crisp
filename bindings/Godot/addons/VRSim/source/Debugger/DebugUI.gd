extends Control

@onready var tabs := $MarginContainer/VBoxContainer/TabBar
@onready var console := $MarginContainer/VBoxContainer/Console
@onready var settings := $MarginContainer/VBoxContainer/Settings
@onready var statistics := $MarginContainer/VBoxContainer/Statistics

@onready var consoleText := $MarginContainer/VBoxContainer/Console/ScrollContainer/RichTextLabel

func _ready():
	
	tabs.tab_changed.connect(_on_tab_change)
	Debugger.newLine.connect(_on_newLine)
	Debugger.popLine.connect(_on_popLine)
		
	var margin_value = 5
	$MarginContainer.add_theme_constant_override("margin_top", margin_value)
	$MarginContainer.add_theme_constant_override("margin_left", margin_value)
	$MarginContainer.add_theme_constant_override("margin_bottom", margin_value)
	$MarginContainer.add_theme_constant_override("margin_right", margin_value)

	#_setcontent()
	
func _on_tab_change(tab):
	console.visible = false
	settings.visible = false
	statistics.visible = false
	if tab == 0:
		console.visible = true
	if tab == 1:
		settings.visible = true
	if tab == 2:
		statistics.visible = true

func _on_popLine():
	var t :String= consoleText.text
	var index :int= t.find("\n")
	consoleText.text = t.substr(index+1)

func _setcontent():
	for i in range(len(Debugger.lines)):
		_on_newLine(Debugger.lines[i],Debugger.levels[i])

func _on_newLine(line:String, level : Debugger.LOG_LEVEL):
	var t = Time.get_ticks_msec() 
	var sec = round(t/1000)
	var msec = round((t-sec*1000)/10)
	var color = "white"
	if level == Debugger.LOG_LEVEL.WARNING:
		color = "yellow"
	if level == Debugger.LOG_LEVEL.ERROR:
		color = "red"
		
	consoleText.text += "[color={3}][{0}.{1}] {2}[/color]\n".format([str(sec),str(msec),line,color])
