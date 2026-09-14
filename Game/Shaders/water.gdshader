shader_type spatial;
render_mode cull_disabled;

void fragment() {
	float wake = sin(UV.x * 260.0 + TIME * 0.6 + sin(UV.y * 90.0)) * sin(UV.y * 180.0 - TIME * 0.8);
	ALBEDO = mix(vec3(0.035, 0.16, 0.19), vec3(0.13, 0.29, 0.29), wake * 0.5 + 0.5);
	ROUGHNESS = 0.35;
	METALLIC = 0.25;
}
