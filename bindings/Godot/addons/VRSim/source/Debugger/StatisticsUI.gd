extends Control

@onready var text := $ScrollContainer/RichTextLabel

var last_t = Time.get_ticks_msec()
func _physics_process(delta):
	var now = Time.get_ticks_msec()
	if now - last_t >= 1000:
		last_t = Time.get_ticks_msec()
		var t = "Message Frequencies [msg/s]\n"
		for key in Debugger.msgStatistics.msgFreq:
			t += "{0}\t: {1}\n".format([key,Debugger.msgStatistics.avgFreq[key]])
		#print(t)
		text.text = t
