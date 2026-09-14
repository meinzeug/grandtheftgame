extends Node3D

const Character = preload("res://Scripts/character.gd")
const District = preload("res://Scripts/world.gd")
const HUD = preload("res://Scripts/hud.gd")
var sim: RefCounted
var district: Node3D
var hud: Control
var hero: Node3D
var camera: Camera3D
var sun: DirectionalLight3D
var marker: MeshInstance3D
var residents: Array[Node3D] = []
var cars: Array[Node3D] = []
var officers: Array[Node3D] = []
var state: Dictionary = {}
var yaw := PI / 2
var pitch := 0.28
var started := false
var paused := false
var audio: AudioStreamPlayer
var pending := {"interact": false, "fire": false, "melee": false}
var frame_limit := 0
var capture_path := ""
var smoke := false
var mission_test := false
var mission_stage := 0
var frames := 0
var previous_position := Vector3.ZERO
var transient_notice := ""
var notice_timer := 0.0
var exiting := false

func _ready() -> void:
	get_tree().auto_accept_quit = false
	var early_args := OS.get_cmdline_user_args()
	if early_args.has("--licenses"):
		var directory := early_args[early_args.find("--licenses") + 1]
		var license_file := FileAccess.open(directory.path_join("GODOT-LICENSE.txt"), FileAccess.WRITE)
		license_file.store_string(Engine.get_license_text())
		license_file.close()
		var third_party := FileAccess.open(directory.path_join("GODOT-THIRD-PARTY.json"), FileAccess.WRITE)
		third_party.store_string(JSON.stringify({"licenses": Engine.get_license_info(), "copyrights": Engine.get_copyright_info()}, "  "))
		third_party.close()
		print("BRACKWATER_LICENSES_OK")
		get_tree().quit(0)
		return
	if not ClassDB.class_exists("BrackwaterSimulation"):
		push_error("C++ simulation missing. Run python3 Tools/godot/run.py build.")
		get_tree().quit(1)
		return
	sim = ClassDB.instantiate("BrackwaterSimulation")
	state = sim.get_state()
	var args := OS.get_cmdline_user_args()
	smoke = args.has("--smoke")
	mission_test = args.has("--mission-test")
	if args.has("--frames"):
		frame_limit = int(args[args.find("--frames") + 1])
	if args.has("--screenshot"):
		capture_path = args[args.find("--screenshot") + 1]
	started = smoke or mission_test
	setup_environment()
	district = District.new()
	add_child(district)
	district.build()
	hero = make_character(Color("327d70"))
	make_character(Color("b47d4c")).position = Vector3(-19, 0, 175)
	make_character(Color("71937a")).position = Vector3(-179, 0, -175)
	var coats := [Color("9b7151"), Color("4d7075"), Color("a5aa94"), Color("855767")]
	for i in 144:
		residents.append(make_character(coats[i % 4]))
	for i in 3:
		officers.append(make_character(Color("2e4764")))
	var car_scene := load("res://Generated/SM_Kestrel.fbx") as PackedScene
	if car_scene == null:
		push_error("Kestrel FBX import missing")
		get_tree().quit(1)
		return
	for i in 25:
		var car := car_scene.instantiate() as Node3D
		add_child(car)
		district.hide_collision(car)
		cars.append(car)
	camera = Camera3D.new()
	camera.fov = 68
	camera.far = 650
	add_child(camera)
	marker = MeshInstance3D.new()
	var mesh := CylinderMesh.new()
	mesh.top_radius = 0.3
	mesh.bottom_radius = 0.6
	mesh.height = 1.1
	marker.mesh = mesh
	var mat := StandardMaterial3D.new()
	mat.albedo_color = Color("67e8c0")
	mat.emission_enabled = true
	mat.emission = Color("42be93")
	marker.material_override = mat
	add_child(marker)
	var canvas := CanvasLayer.new()
	add_child(canvas)
	hud = HUD.new()
	hud.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	hud.mouse_filter = Control.MOUSE_FILTER_IGNORE
	canvas.add_child(hud)
	hud.world_data = district.data
	audio = AudioStreamPlayer.new()
	audio.stream = load("res://Generated/A_Harbor.wav")
	if audio.stream is AudioStreamWAV:
		audio.stream.loop_mode = AudioStreamWAV.LOOP_FORWARD
		audio.stream.loop_end = 176400
	add_child(audio)
	audio.volume_db = -9
	if not smoke and not mission_test and DisplayServer.get_name() != "headless":
		audio.play()
	previous_position = state.position
	refresh(0)
	print("BRACKWATER_READY: Godot ", Engine.get_version_info().string, " / C++ simulation / 144 residents / 25 cars")

func setup_environment() -> void:
	var env := Environment.new()
	env.background_mode = Environment.BG_SKY
	var sky := Sky.new()
	var sky_mat := ProceduralSkyMaterial.new()
	sky_mat.sky_top_color = Color("527782")
	sky_mat.sky_horizon_color = Color("d5bca0")
	sky_mat.ground_horizon_color = Color("b2aea0")
	sky_mat.ground_bottom_color = Color("475d60")
	sky_mat.sky_curve = 0.2
	sky.sky_material = sky_mat
	env.sky = sky
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color("a9c4c0")
	env.ambient_light_energy = 0.28
	env.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	env.fog_enabled = true
	env.fog_light_color = Color("899e98")
	env.fog_density = 0.003
	var world_environment := WorldEnvironment.new()
	world_environment.environment = env
	add_child(world_environment)
	sun = DirectionalLight3D.new()
	sun.light_color = Color("ffe0a7")
	sun.light_energy = 0.7
	sun.rotation_degrees = Vector3(-28, -35, 0)
	sun.shadow_enabled = true
	sun.directional_shadow_max_distance = 90
	add_child(sun)

func make_character(tint: Color) -> Node3D:
	var character := Character.new()
	add_child(character)
	character.setup(tint)
	return character

func _exit_tree() -> void:
	if is_instance_valid(audio):
		audio.stop()
		audio.stream = null
	sim = null

func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_CLOSE_REQUEST:
		quit_cleanly(0)

func quit_cleanly(code: int) -> void:
	exiting = true
	if is_instance_valid(audio):
		audio.stop()
		audio.stream = null
		audio.queue_free()
	# Let the audio mixer release its queued playback before engine teardown.
	await get_tree().create_timer(0.12).timeout
	get_tree().quit(code)

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo:
		match event.physical_keycode:
			KEY_F10:
				quit_cleanly(0)
			KEY_ENTER:
				started = true
				paused = false
				Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
			KEY_ESCAPE:
				paused = not paused
				Input.mouse_mode = Input.MOUSE_MODE_VISIBLE if paused else Input.MOUSE_MODE_CAPTURED
			KEY_F3:
				hud.debug = not hud.debug
			KEY_M:
				AudioServer.set_bus_mute(0, not AudioServer.is_bus_mute(0))
		if not started or paused:
			return
		match event.physical_keycode:
			KEY_E:
				pending.interact = true
			KEY_Q:
				pending.melee = true
			KEY_R:
				sim.reset()
				yaw = PI / 2
			KEY_F5:
				transient_notice = "Checkpoint gespeichert." if sim.save_checkpoint(ProjectSettings.globalize_path("user://checkpoint.sav")) else "Speichern nur zu Fuß und ohne laufende Meldung oder Suche."
				notice_timer = 5
			KEY_F9:
				transient_notice = "Checkpoint geladen." if sim.load_checkpoint(ProjectSettings.globalize_path("user://checkpoint.sav")) else "Kein gültiger Checkpoint vorhanden."
				yaw = sim.get_state().yaw
				notice_timer = 5
	if started and not paused:
		if event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
			yaw -= event.relative.x * 0.003
			pitch = clampf(pitch + event.relative.y * 0.003, 0.07, 0.85)
		if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
			pending.fire = true

func _physics_process(delta: float) -> void:
	if not started or paused or mission_test or smoke or sim == null:
		return
	var command := pending.duplicate()
	command.forward = float(Input.is_physical_key_pressed(KEY_W)) - float(Input.is_physical_key_pressed(KEY_S))
	command.right = float(Input.is_physical_key_pressed(KEY_D)) - float(Input.is_physical_key_pressed(KEY_A))
	command.yaw = yaw
	command.sprint = Input.is_physical_key_pressed(KEY_SHIFT)
	command.brake = Input.is_physical_key_pressed(KEY_SPACE)
	sim.advance(delta, command)
	pending = {"interact": false, "fire": false, "melee": false}

func _process(delta: float) -> void:
	if sim == null or camera == null or exiting:
		return
	if smoke:
		sim.advance(1.0 / 60, {"forward": 0.5, "yaw": PI / 2})
	if mission_test:
		for i in 30:
			mission_tick()
			if exiting:
				return
	refresh(delta)
	frames += 1
	if frame_limit > 0 and frames >= frame_limit:
		finish_capture()

func refresh(delta: float) -> void:
	state = sim.get_state()
	var p: Vector3 = state.position
	hero.position = p
	hero.rotation.y = state.yaw
	hero.visible = state.vehicle < 0
	hero.animate(state.time, p.distance_to(previous_position) > 0.005)
	previous_position = p
	var population: PackedFloat32Array = sim.get_population()
	for i in residents.size():
		var offset := i * 7
		var person := residents[i]
		person.position = Vector3(population[offset], 0, population[offset + 1])
		person.rotation.y = population[offset + 2]
		person.visible = person.position.distance_to(p) < 120
		var activity := int(population[offset + 3])
		if person.visible:
			person.animate(state.time + i, activity == 0 or activity == 2, activity)
	var vehicles: PackedFloat32Array = sim.get_vehicles()
	for i in cars.size():
		cars[i].position = Vector3(vehicles[i * 4], 0, vehicles[i * 4 + 1])
		cars[i].rotation.y = vehicles[i * 4 + 2]
	var police: PackedFloat32Array = sim.get_police()
	for i in officers.size():
		officers[i].position = Vector3(police[i * 3], 0, police[i * 3 + 1])
		officers[i].rotation.y = police[i * 3 + 2]
		officers[i].animate(state.time, started and not paused)
	marker.position = state.objective + Vector3(0, 3.2 + sin(state.time * 2) * 0.3, 0)
	marker.rotation.y = state.time
	marker.visible = state.mission < 4
	district.stream(p)
	var view_yaw: float = state.yaw if state.vehicle >= 0 else yaw
	var forward := Vector3(cos(view_yaw), 0, -sin(view_yaw))
	var distance := 10.0 if state.vehicle >= 0 else 6.2
	var ray := 0.4
	while ray < distance:
		if sim.blocked(p - forward * ray, 0.3):
			distance = maxf(0.35, ray - 0.4)
			break
		ray += 0.3
	camera.position = p - forward * distance + Vector3(0, 1.8 + distance * sin(pitch), 0)
	camera.look_at(p + forward * 3 + Vector3(0, 1.25, 0))
	sun.rotation_degrees.x = -maxf(3, sin((state.hour - 6) * PI / 12) * 65)
	hud.state = state.duplicate()
	if notice_timer > 0:
		notice_timer -= delta
		hud.state.notification = transient_notice
		hud.state.notification_timer = notice_timer
	hud.population = population
	hud.police = police
	hud.title = not started
	hud.paused = paused
	hud.cells = district.resident_cell_count
	hud.queue_redraw()

func mission_tick() -> void:
	var current: Dictionary = sim.get_state()
	if current.mission == 5 or current.time > 800:
		push_error("Godot mission acceptance failed at stage %d / state %s" % [mission_stage, str(current)])
		exiting = true
		get_tree().quit(1)
		return
	var route := [Vector3(-18, 0, 175), Vector3(-18, 0, 190), Vector3(175, 0, 190), Vector3(175, 0, -12), Vector3(210, 0, -12), Vector3(210, 0, -210), Vector3(-178, 0, -210), Vector3(-178, 0, -175)]
	if mission_stage == 7 and current.mission == 2:
		sim.advance(1.0 / 60, {})
		return
	if mission_stage < route.size():
		var difference: Vector3 = route[mission_stage] - current.position
		if difference.length() < 0.2:
			if mission_stage == 0 or mission_stage == 3 or mission_stage == 7:
				sim.advance(1.0 / 60, {"interact": true})
			mission_stage += 1
		else:
			yaw = atan2(-difference.z, difference.x)
			sim.advance(1.0 / 60, {"forward": 1.0, "yaw": yaw, "sprint": true})
	else:
		var final_state: Dictionary = sim.get_state()
		if final_state.mission != 4 or final_state.money != 770 or final_state.reports < 1:
			push_error("Godot integration mission did not complete: " + str(final_state))
			get_tree().quit(1)
		else:
			print("BRACKWATER_MISSION_PASS: full populated mission, health=", final_state.health, " / reward=", final_state.money, " / reports=", final_state.reports)
			get_tree().quit(0)
		exiting = true

func finish_capture() -> void:
	exiting = true
	if not capture_path.is_empty():
		await RenderingServer.frame_post_draw
		var result := get_viewport().get_texture().get_image().save_png(capture_path)
		if result != OK:
			push_error("Screenshot save failed")
			get_tree().quit(1)
			return
	print("BRACKWATER_SMOKE_PASS: frames=", frames, " / ticks=", state.ticks, " / cells=", district.resident_cell_count)
	quit_cleanly(0)
