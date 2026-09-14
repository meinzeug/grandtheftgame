extends Node3D

const CELL := 80.0
var data: Dictionary
var detail_cells: Dictionary = {}
var last_cell := Vector2i(999, 999)
var cube := BoxMesh.new()
var instance_material := StandardMaterial3D.new()
var resident_cell_count := 0

func _init() -> void:
	cube.size = Vector3.ONE
	instance_material.vertex_color_use_as_albedo = true
	instance_material.roughness = 0.78
	cube.material = instance_material

func batch(parent: Node3D, boxes: Array, label: String) -> MultiMeshInstance3D:
	var multi := MultiMesh.new()
	multi.transform_format = MultiMesh.TRANSFORM_3D
	multi.use_colors = true
	multi.mesh = cube
	multi.instance_count = boxes.size()
	for i in boxes.size():
		var item: Array = boxes[i]
		multi.set_instance_transform(i, Transform3D(Basis.IDENTITY.scaled(item[1]), item[0]))
		multi.set_instance_color(i, item[2])
	var node := MultiMeshInstance3D.new()
	node.name = label
	node.multimesh = multi
	parent.add_child(node)
	return node

func entry(x: float, y: float, z: float, sx: float, sy: float, sz: float, tint: Color) -> Array:
	return [Vector3(x, z, -y), Vector3(sx, sz, sy), tint]

func prop(path: String, pos: Vector3, label: String) -> Node3D:
	var scene := load(path) as PackedScene
	if scene == null:
		push_error("Missing imported asset: " + path)
		return null
	var model := scene.instantiate() as Node3D
	model.name = label
	add_child(model)
	model.position = pos
	hide_collision(model)
	return model

func hide_collision(node: Node) -> void:
	if str(node.name).begins_with("UCX_") and node is Node3D:
		node.visible = false
	for child in node.get_children():
		hide_collision(child)

func build() -> void:
	data = JSON.parse_string(FileAccess.get_file_as_string("res://Generated/world.json"))
	var boxes: Array = []
	boxes.append(entry(0, 0, -0.6, 450, 450, 1.2, Color("667069")))
	for axis in range(-2, 3):
		boxes.append(entry(axis * 80, 0, 0.015, 21, 450, 0.02, Color("303e43")))
		boxes.append(entry(0, axis * 80, 0.025, 450, 21, 0.02, Color("303e43")))
		for dash in range(-210, 220, 12):
			boxes.append(entry(axis * 80, dash, 0.05, 0.15, 4, 0.025, Color("c7b885")))
			boxes.append(entry(dash, axis * 80, 0.06, 4, 0.15, 0.025, Color("c7b885")))
	for x in range(-2, 2):
		for y in range(-2, 2):
			boxes.append(entry(x * 80 + 40, y * 80 + 40, 0.12, 58, 58, 0.24, Color("94988b")))
			for stripe in range(-4, 5, 2):
				boxes.append(entry(x * 80 + stripe, y * 80 + 14, 0.07, 1, 5, 0.03, Color("d7d7ba")))
	for b in data.buildings:
		boxes.append(entry(b.x, b.y, b.height / 2, b.sx, b.sy, b.height, Color(b.color[0], b.color[1], b.color[2])))
		boxes.append(entry(b.x, b.y, b.height + 0.18, b.sx + 0.6, b.sy + 0.6, 0.36, Color("425052")))
	boxes.append(entry(0, -226, -0.6, 450, 3, 3, Color("566560")))
	for i in range(3):
		var x := 80 + i * 45
		boxes.append(entry(x, -209, 13, 1.1, 1.1, 26, Color("c37840")))
		boxes.append(entry(x, -219, 25, 1.2, 28, 1, Color("c37840")))
		boxes.append(entry(x, -232, 17, 0.08, 0.08, 16, Color("515650")))
		boxes.append(entry(x + 8, -202, 1.5, 12, 2.5, 3, Color("49756f")))
	batch(self, boxes, "CityShells")
	prop("res://Generated/SM_Kiosk.fbx", Vector3(-23, 0, 175), "NilaKiosk")
	for x in range(-210, 220, 12):
		prop("res://Generated/SM_Bollard.fbx", Vector3(x, 0, 221), "QuayBollard")
	var sites: Array = [entry(179, 12, 1, 1, 1.6, 2, Color("235b55")), entry(-184, 175, 2.1, 5, 8, 4.2, Color("ae865e"))]
	batch(self, sites, "MissionSites")
	for site in [["NILA / MORROW QUAY", Vector3(-23, 3.5, 175)], ["ASTER / SERVICE DEPOT", Vector3(179, 3.8, -12)], ["NIEDRIGWASSER / DRUCKEREI", Vector3(-184, 5, -175)]]:
		var sign_node := Label3D.new()
		sign_node.text = site[0]
		sign_node.font_size = 42
		sign_node.pixel_size = 0.007
		sign_node.billboard = BaseMaterial3D.BILLBOARD_ENABLED
		sign_node.modulate = Color("f2dfb9")
		add_child(sign_node)
		sign_node.position = site[1]
	var water := MeshInstance3D.new()
	var plane := PlaneMesh.new()
	plane.size = Vector2(1400, 400)
	water.mesh = plane
	var water_mat := ShaderMaterial.new()
	water_mat.shader = load("res://Shaders/water.gdshader")
	water.material_override = water_mat
	add_child(water)
	water.position = Vector3(0, -1.1, 426)
	stream(Vector3(-18, 0, 185))

func stream(player_position: Vector3) -> void:
	var cell := Vector2i(floori(player_position.x / CELL), floori(-player_position.z / CELL))
	if cell == last_cell:
		return
	last_cell = cell
	var wanted: Array[Vector2i] = []
	for x in range(cell.x - 1, cell.x + 2):
		for y in range(cell.y - 1, cell.y + 2):
			wanted.append(Vector2i(x, y))
	for old in detail_cells.keys():
		if not wanted.has(old):
			detail_cells[old].queue_free()
			detail_cells.erase(old)
	for next in wanted:
		if detail_cells.has(next):
			continue
		var boxes: Array = []
		for b in data.buildings:
			if Vector2i(floori(b.x / CELL), floori(b.y / CELL)) != next:
				continue
			for floor_index in range(1, int(b.height / 3.4)):
				var z: float = floor_index * 3.4
				boxes.append(entry(b.x, b.y, z - 1.1, b.sx + 0.1, b.sy + 0.1, 0.12, Color("68706a")))
				for col in range(-2, 3):
					for side in [-1, 1]:
						var tint := Color("cbad77") if (int(b.id) + floor_index + col) % 4 == 0 else Color("314f59")
						boxes.append(entry(b.x + col * 3, b.y + side * (b.sy / 2 + 0.07), z, 1.5, 0.1, 1.8, tint))
						boxes.append(entry(b.x + side * (b.sx / 2 + 0.07), b.y + col * 3, z, 0.1, 1.5, 1.8, tint))
			boxes.append(entry(b.x, b.y - b.sy / 2 - 0.5, 2.7, b.sx - 3, 1.5, 0.25, Color("31776b")))
			boxes.append(entry(b.x, b.y - b.sy / 2 - 0.1, 1.2, 2, 0.15, 2.4, Color("203b3a")))
			boxes.append(entry(b.x + 3, b.y + 2, b.height + 0.6, 3, 2, 1.2, Color("798680")))
			boxes.append(entry(b.x - 4, b.y, b.height + 1.5, 1.2, 1.2, 3, Color("61655f")))
		detail_cells[next] = batch(self, boxes, "Cell_%s_%s" % [next.x, next.y])
	resident_cell_count = detail_cells.size()
