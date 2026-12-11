#version 450
// Simple lighting close to the original's look: one sun-like light plus ambient, both sides lit.
// SDL GPU (SPIR-V): fragment samplers live in set 2, fragment uniforms in set 3.
layout(location = 0) in vec3 v_normal;
layout(location = 1) in vec2 v_uv;
layout(location = 2) in vec3 v_world;

layout(set = 2, binding = 0) uniform sampler2D tex;

layout(set = 3, binding = 0) uniform Material {
    vec4 color;         // base colour (multiplies the texture)
    vec4 light_dir;     // xyz: direction the light shines from; w: 1 = use texture
    vec4 camera_pos;    // xyz: camera position, for a small highlight
};

layout(location = 0) out vec4 out_color;

void main() {
    vec3 n = normalize(v_normal);
    vec3 to_cam = normalize(camera_pos.xyz - v_world);
    if (dot(n, to_cam) < 0.0) n = -n;   // double-sided: light the side facing the camera
    vec3 l = normalize(light_dir.xyz);
    float diffuse = max(dot(n, l), 0.0);
    float spec = pow(max(dot(reflect(-l, n), to_cam), 0.0), 24.0) * 0.25;
    vec4 base = color;
    if (light_dir.w > 0.5) base *= texture(tex, v_uv);
    if (base.a < 0.05) discard;
    vec3 rgb = base.rgb * (0.35 + 0.75 * diffuse) + vec3(spec);
    out_color = vec4(rgb, 1.0);
}
