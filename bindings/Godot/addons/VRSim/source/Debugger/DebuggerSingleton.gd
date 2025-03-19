@tool
extends Node

#class_name Debugger

signal newLine
signal popLine

enum LOG_LEVEL {
	DEBUG = 0,
	WARNING = 1,
	ERROR = 2
}

const MAX_LINES = 100
var lines :Array[String] = []
var levels : Array[LOG_LEVEL] = []

class MsgStatistics:
	var msgFreq = {}
	var avgFreq = {}
	var _avgFreq = {}
	var c := 0
	var _msgCount = {}
	func recordMsg(endpoint):
		if _msgCount.has(endpoint):
			_msgCount[endpoint] += 1
		else:
			_msgCount[endpoint] = 1
	
	func processFreq():
		
		var sum = func (accum, number):
			return accum + number

		for key in _msgCount:
			msgFreq[key] = _msgCount[key]
			if _avgFreq.has(key):
				_avgFreq[key].push_back(_msgCount[key])
			else:
				_avgFreq[key] = [_msgCount[key]]
			if len(_avgFreq[key]) == 100:
				_avgFreq[key].pop_front()
			avgFreq[key] = _avgFreq[key].reduce(sum,0)/float(len(_avgFreq[key]))
			
			_msgCount[key] = 0

var msgStatistics = MsgStatistics.new()

func _ready():
	pass
	
func log(line : String, level:=LOG_LEVEL.DEBUG):
	print(line)
	lines.append(line)
	levels.append(level)
	if len(lines) >= MAX_LINES:
		popLine.emit()
		lines.pop_front()
		levels.pop_front()
	newLine.emit(line,level)


var last_t = Time.get_ticks_msec()
func _physics_process(delta):
	var now = Time.get_ticks_msec()
	if now - last_t >= 1000:
		last_t = Time.get_ticks_msec()
		msgStatistics.processFreq()
