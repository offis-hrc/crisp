@tool
extends Node

# ======================
## Interface
# ======================

func hasModel(_name:String):
	return db.has(_name)

func modelPath(_name:String):
	
	if _name.ends_with(".stl"):
		_name.replace(".stl", ".gltf")
	
	if db.has(_name):
		return db[_name]

func hasScene(_name:String):
	if not _name.ends_with(".tscn"):
		_name = _name + ".tscn"
	return db.has(_name)

func getScene(_name:String):
	if not _name.ends_with(".tscn"):
		_name = _name + ".tscn"
	if db.has(_name):
		return db[_name]

func save(_name : String, scene : PackedScene, _path : String ="" ):
	var path = ""
	if _path.is_empty():
		var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
		root_path = settings.model_path
		path = root_path + "/" + _name + ".tscn"
	else:
		path = _path + "/" + _name + ".tscn"
	print("Saving scene ", scene , " at [",path,"]")
	var error = ResourceSaver.save(scene, path)  # Or "user://..."
	if error != OK:
		push_error("An error occurred while saving the scene to disk.")
	
	#if Engine.is_editor_hint():
		#EditorInterface.get_resource_filesystem().update_file(path)


# ======================
## Logic
# ======================

var db : Dictionary
var root_path :String

func _init():
	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	root_path = settings.model_path
	scan()
	#if Engine.is_editor_hint():
		#EditorInterface.get_resource_filesystem().filesystem_changed.connect(_scan)

func scan(clear=false):
	if clear:
		db = {}
	var settings = ResourceLoader.load("res://addons/VRSim/settings.tres")
	root_path = settings.model_path
	_find_all_models(root_path)

func _find_all_models(path = "res://"):
	var dir = DirAccess.open(path)
	if dir:
		dir.list_dir_begin()
		var file_name = dir.get_next()
		while file_name != "":
			# Export fix, files are exported with .import but the
			# resource loader only knows them without 
			if file_name.ends_with(".import"):
				file_name = file_name.replace('.import', '')
			
			# godot cant load stl's so they are replaced with gltf files
			var replaced_from = null
			var replaced_with = null
			if file_name.ends_with(".stl"):
				file_name = file_name.replace(".stl",".gltf")
				replaced_from = ".stl"
				replaced_with = ".gltf"
			
			if file_name.ends_with(".tscn.remap"):
				file_name = file_name.trim_suffix('.remap')
			
			var file_path = path + "/" + file_name
			if ResourceLoader.exists(file_path):
				if replaced_from != null:
					file_name = file_name.replace(replaced_with,replaced_from)
				#print("Found file: ", file_name)
				db[file_name] = file_path
				
			if dir.current_is_dir():
				_find_all_models(file_path)
			file_name = dir.get_next()
