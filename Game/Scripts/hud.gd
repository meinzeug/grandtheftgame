extends Control

const TEAL := Color("5ed6b7")
const CREAM := Color("f0e5ce")
const AMBER := Color("e9b263")
var state: Dictionary = {}
var world_data: Dictionary = {}
var population := PackedFloat32Array()
var police := PackedFloat32Array()
var title := true
var paused := false
var debug := false
var cells := 0

func panel(rect: Rect2) -> void:
	draw_style_box(style(), rect)

func style() -> StyleBoxFlat:
	var box := StyleBoxFlat.new()
	box.bg_color = Color(0.035, 0.075, 0.085, 0.90)
	box.corner_radius_top_left = 4
	box.corner_radius_top_right = 4
	box.corner_radius_bottom_left = 4
	box.corner_radius_bottom_right = 4
	return box

func text(value: String, pos: Vector2, size: int = 18, tint: Color = CREAM) -> void:
	draw_string(ThemeDB.fallback_font, pos, value, HORIZONTAL_ALIGNMENT_LEFT, -1, size, tint)

func chart(p: Vector3) -> Vector2:
	return Vector2(132 + p.x * 0.40, 576 + p.z * 0.40)

func _draw() -> void:
	if state.is_empty():
		return
	var viewport := get_viewport_rect().size
	draw_set_transform(Vector2.ZERO, 0, viewport / Vector2(1280, 720))
	panel(Rect2(0, 0, 1280, 94))
	draw_rect(Rect2(30, 25, 4, 43), TEAL)
	text("BRACKWATER", Vector2(48, 51), 34)
	text("VEYRA   /   MORROW QUAY", Vector2(50, 77), 13, TEAL)
	var minutes := int(state.hour * 60)
	text("%02d:%02d" % [minutes / 60, minutes % 60], Vector2(926, 47), 23)
	text("GEZEITEN  +2,4 M", Vector2(1030, 46), 14, AMBER)
	text(["KEINE FAHNDUNG", "SICHTKONTAKT", "GEBIETSSUCHE"][int(state.search)], Vector2(926, 76), 14, TEAL if state.wanted == 0 else AMBER)
	for i in 3:
		draw_rect(Rect2(1210 + i * 14, 31, 8, 18), AMBER if i < state.wanted else Color("3c504f"))
	panel(Rect2(30, 115, 570, 82))
	text(state.mission_text, Vector2(48, 140), 14, TEAL)
	text(state.objective_text, Vector2(48, 171), 18)
	text("%d m" % state.position.distance_to(state.objective), Vector2(527, 140), 14, AMBER)
	panel(Rect2(30, 474, 204, 204))
	for i in range(-2, 3):
		draw_line(Vector2(132 + i * 32, 486), Vector2(132 + i * 32, 666), Color("435b5b"), 2)
		draw_line(Vector2(42, 576 + i * 32), Vector2(222, 576 + i * 32), Color("435b5b"), 2)
	for b in world_data.get("buildings", []):
		draw_rect(Rect2(chart(Vector3(b.x, 0, -b.y)) - Vector2(b.sx, b.sy) * 0.2, Vector2(b.sx, b.sy) * 0.4), Color("919584"))
	for i in range(0, police.size(), 3):
		draw_circle(chart(Vector3(police[i], 0, police[i + 1])), 2.3, Color("84ace2"))
	draw_circle(chart(state.objective), 3.3, TEAL)
	draw_circle(chart(state.position), 3, CREAM)
	var bearing := Vector2(cos(state.yaw), -sin(state.yaw))
	draw_line(chart(state.position), chart(state.position) + bearing * 9, CREAM, 2)
	text("N", Vector2(215, 491), 14, TEAL)
	panel(Rect2(254, 610, 295, 68))
	text("%d OM" % state.money, Vector2(270, 639), 21, AMBER)
	text("%d / 12" % state.ammo, Vector2(453, 638), 16)
	draw_rect(Rect2(270, 658, 120, 5), Color("364a49"))
	draw_rect(Rect2(270, 658, state.health * 1.2, 5), TEAL)
	draw_rect(Rect2(407, 658, state.stamina * 1.2, 5), AMBER)
	if state.notification_timer > 0:
		panel(Rect2(254, 525, 995, 51))
		text(state.notification, Vector2(270, 556), 15)
	if not state.prompt.is_empty():
		panel(Rect2(450, 463, 395, 42))
		text(state.prompt, Vector2(470, 490), 18, TEAL)
	if state.vehicle >= 0:
		text("%03d" % int(absf(state.speed) * 3.6), Vector2(1100, 633), 56)
		text("KM/H   SABLE KESTREL", Vector2(1050, 666), 13, TEAL)
	else:
		draw_circle(Vector2(640, 360), 2, CREAM)
	text("WASD Bewegung/Fahrt   Maus Kamera   E Aktion   Shift Sprint   Space Bremse   Q Nahkampf   LMB Schuss   Esc Pause", Vector2(254, 705), 13)
	if debug:
		text("GODOT / %d FPS / %d Einwohner / %d Detailzellen / F5 Speichern / F9 Laden / M Ton" % [Engine.get_frames_per_second(), population.size() / 7, cells], Vector2(32, 225), 14, AMBER)
	if title or paused:
		draw_rect(Rect2(0, 0, 1280, 720), Color(0.025, 0.06, 0.07, 0.95))
		draw_rect(Rect2(92, 104, 54, 5), TEAL)
		text("EINE STADT UNTER DRUCK", Vector2(94, 149), 18, TEAL)
		text("BRACKWATER", Vector2(89, 239), 65)
		text("TOTER KANAL" if title else "PAUSE", Vector2(94, 305), 24, AMBER)
		text("Die Pumpen fallen aus. Die Profite steigen.", Vector2(94, 357), 25)
		text("Als Kurierin Mara Venn bringst du ein gestohlenes Wartungsprotokoll", Vector2(94, 407), 19)
		text("durch Morrow Quay. Nila wartet am Kiosk. Der gelbe Kombi ist dein Leihwagen.", Vector2(94, 439), 19)
		text("Zeugen, Sichtlinien und dein Fluchtweg entscheiden, wer dich findet.", Vector2(94, 471), 19)
		draw_rect(Rect2(94, 526, 369, 53), TEAL)
		text("ENTER   SCHICHT BEGINNEN" if title else "ENTER   WEITERSPIELEN", Vector2(113, 559), 18, Color("102329"))
		text("F5/F9 Checkpoint   M Ton   F3 Diagnose   R Neustart   F10 Beenden", Vector2(94, 628), 14)
		text("SPIELBARE ENTWICKLUNGSFASSUNG 0.2   /   GODOT 4   /   EIGENE IP", Vector2(94, 676), 13, Color("87a59c"))
