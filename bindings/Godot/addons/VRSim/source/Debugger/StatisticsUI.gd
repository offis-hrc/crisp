extends Control

@onready var text := $ScrollContainer/RichTextLabel

var list = []
var last_t = Time.get_ticks_msec()
var start = Time.get_ticks_msec()
func _physics_process(delta):
	var now = Time.get_ticks_msec()
	if now - last_t >= 1000:
		last_t = now
	
		#list.append(Engine.get_frames_per_second())
		var t = "FPS: "+ str(Engine.get_frames_per_second())+"\nMessage Frequencies [msg/s]\n"
		for key in Debugger.msgStatistics.msgFreq:
			t += "{0}\t: {1}\n".format([key,Debugger.msgStatistics.avgFreq[key]])
		#print(t)
		text.text = t
		
	#if now - start >= 60000:
		#start = now
		#
		#var sum :float= 0
		#for val in list:
			#sum += val
		#var mean = sum/len(list)
		#
		#var tmp : float = 0
		#for val in list:
			#tmp += (val - mean) * (val - mean)
		#var std = sqrt(tmp/(len(list)-1))
		#Debugger.log("FPS: " + str(mean) + " +/- " + str(std))
