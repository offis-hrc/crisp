@tool
extends EditorPlugin

class_name VRSimPlugin


const AUTOLOAD_NAME = "VRSimSocket"
const MODELDATABASE_NAME = "VRSimModelDatabase"
const SIGNALBUS_NAME = "SignalBus"
const DEBUGGER_NAME = "Debugger"

var dock

func _enter_tree():

	if not ResourceLoader.exists("res://addons/VRSim/settings.tres"):
		var settings = VRSimSettings.new()
		ResourceSaver.save(settings, "res://addons/VRSim/settings.tres")

	add_autoload_singleton(AUTOLOAD_NAME, "res://addons/VRSim/source/Websocket/VRSimSocket.gd")
	add_autoload_singleton(MODELDATABASE_NAME, "res://addons/VRSim/source/World/ModelDatabase.gd")
	add_autoload_singleton(SIGNALBUS_NAME, "res://addons/VRSim/source/Websocket/SignalBus.gd")
	add_autoload_singleton(DEBUGGER_NAME, "res://addons/VRSim/source/Debugger/DebuggerSingleton.gd")

	dock = preload("res://addons/VRSim/editor/SettingsDock.tscn").instantiate()
	dock.name = "VRSim"
	add_control_to_dock(DOCK_SLOT_LEFT_BR, dock)
	


func _exit_tree():
	# Clean-up of the plugin goes here.
	remove_control_from_docks(dock)
	dock.free()
	# Erase the control from the memory.
	
	remove_autoload_singleton(AUTOLOAD_NAME)
	remove_autoload_singleton(MODELDATABASE_NAME)
	remove_autoload_singleton(SIGNALBUS_NAME)
	remove_autoload_singleton(DEBUGGER_NAME)
