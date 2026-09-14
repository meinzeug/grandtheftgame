extends Node3D

var limbs: Array[Node3D] = []
var caller: MeshInstance3D

func material(tint: Color) -> StandardMaterial3D:
	var mat := StandardMaterial3D.new()
	mat.albedo_color = tint
	mat.roughness = 0.86
	return mat

func capsule(parent: Node3D, pos: Vector3, radius: float, height: float, mat: Material) -> MeshInstance3D:
	var mesh := CapsuleMesh.new()
	mesh.radius = radius
	mesh.height = height
	mesh.radial_segments = 8
	mesh.rings = 2
	var part := MeshInstance3D.new()
	part.mesh = mesh
	part.material_override = mat
	parent.add_child(part)
	part.position = pos
	return part

func setup(tint: Color) -> void:
	var jacket := material(tint)
	var trousers := material(Color("27353d"))
	var skin := material(Color("a77650"))
	var hair := material(Color("242824"))
	capsule(self, Vector3(0, 1.19, 0), 0.26, 0.69, jacket)
	capsule(self, Vector3(0, 1.72, 0), 0.17, 0.37, skin)
	capsule(self, Vector3(-0.025, 1.85, 0), 0.175, 0.20, hair)
	for side in [-1.0, 1.0]:
		var leg := Node3D.new()
		add_child(leg)
		leg.position = Vector3(0, 0.86, side * 0.145)
		capsule(leg, Vector3(0, -0.37, 0), 0.11, 0.77, trousers)
		var shoe := capsule(leg, Vector3(0.08, -0.77, 0), 0.11, 0.32, hair)
		shoe.rotation.z = PI / 2
		limbs.append(leg)
		var arm := Node3D.new()
		add_child(arm)
		arm.position = Vector3(0, 1.43, side * 0.34)
		capsule(arm, Vector3(0, -0.22, 0), 0.09, 0.57, jacket)
		capsule(arm, Vector3(0, -0.50, 0), 0.075, 0.17, skin)
		limbs.append(arm)
		capsule(self, Vector3(0.162, 1.74, side * 0.075), 0.024, 0.05, hair)
	caller = capsule(self, Vector3(0, 2.25, 0), 0.09, 0.25, material(Color("fbc06a")))
	caller.visible = false

func animate(time: float, moving: bool, activity: int = 0) -> void:
	var phase := sin(time * 8.0) * 0.42 if moving else 0.0
	for i in limbs.size():
		limbs[i].rotation.z = phase * (1 if i == 0 or i == 3 else -1)
	rotation.z = PI / 2 if activity == 5 else 0.0
	caller.visible = activity == 3
