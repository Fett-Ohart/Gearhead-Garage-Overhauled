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
    vec4 finish;        // x: paint finish of a painted panel (0 the original's, 1 metallic, 2 pearl, 3 matte)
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
    float ndv = max(dot(n, to_cam), 0.0);
    if (finish.x > 2.5) {          // matte: soft light, no shine
        float lum = dot(base.rgb, vec3(0.3, 0.59, 0.11));
        rgb = mix(base.rgb, vec3(lum), 0.15) * (0.5 + 0.45 * diffuse);
    } else if (finish.x > 1.5) {   // pearl: the colour drifts toward a cool sheen at glancing angles
        vec3 sheen = vec3(0.78, 0.84, 1.0) * 0.85 + base.rgb * 0.3;  // a cool, pale sheen over any colour
        vec3 b = mix(base.rgb, sheen, pow(1.0 - ndv, 1.5) * 0.8);
        float s = pow(max(dot(reflect(-l, n), to_cam), 0.0), 40.0) * 0.45;
        rgb = b * (0.38 + 0.72 * diffuse) + vec3(s);
    } else if (finish.x > 0.5) {   // metallic: deeper at the edges, a tight bright highlight, a hint of sky
        vec3 r = reflect(-to_cam, n);
        vec3 env = mix(vec3(0.25, 0.22, 0.2), vec3(0.75, 0.82, 0.9), clamp(r.y * 0.5 + 0.5, 0.0, 1.0));
        float s = pow(max(dot(reflect(-l, n), to_cam), 0.0), 40.0);
        float flake = fract(sin(dot(floor(v_world * 1.5), vec3(12.9898, 78.233, 37.719))) * 43758.5453);
        rgb = base.rgb * (0.25 + 0.85 * diffuse) * (0.45 + 0.55 * ndv) + env * base.rgb * 0.5 + vec3(s)
            + vec3(step(0.9, flake) * 0.12 * diffuse);
    }
    out_color = vec4(rgb, 1.0);
}
