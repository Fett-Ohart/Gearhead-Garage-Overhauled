#version 450
// Car and scene meshes. SDL GPU (SPIR-V): vertex uniforms live in set 1.
layout(location = 0) in vec3 in_pos;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;

layout(set = 1, binding = 0) uniform Matrices {
    mat4 view_proj;
    mat4 model;
    vec4 deform_a;  // Enhanced tire sizes (src/stance.h): center xyz, bead radius
    vec4 deform_b;  // outward factor, width factor, on (> 0.5), z of the inner face (widening pivot)
    vec4 clip;      // cutaway plane (world): kept where dot(xyz, p) + w >= 0; (0, 0, 0, 1) = keep all
    vec4 misc;      // x: depth push (a vehicle's base shell steps back, glass forward: no flicker)
};
out gl_PerVertex { vec4 gl_Position; float gl_ClipDistance[1]; };

layout(location = 0) out vec3 v_normal;
layout(location = 1) out vec2 v_uv;
layout(location = 2) out vec3 v_world;
layout(location = 3) out vec3 v_local;  // look 3: the model-space point (grime stays put as the vehicle turns)

void main() {
    vec3 p = in_pos;
    vec3 n = in_normal;
    if (deform_b.z > 0.5) {  // a tire grown outward from its bead (the rim keeps its size) and widened along the axle
        vec3 d = p - deform_a.xyz;
        float r = length(d.xy);
        if (r > deform_a.w && r > 1e-4) d.xy *= (deform_a.w + (r - deform_a.w) * deform_b.x) / r;
        p = deform_a.xyz + d;
        p.z = deform_b.w + (p.z - deform_b.w) * deform_b.y;  // wider outward from the inner face
        n = normalize(vec3(n.xy, n.z / deform_b.y));
    }
    vec4 world = model * vec4(p, 1.0);
    v_world = world.xyz;
    v_local = p;
    v_normal = mat3(model) * n;
    v_uv = in_uv;
    gl_Position = view_proj * world;
    gl_ClipDistance[0] = dot(clip.xyz, world.xyz) + clip.w;
    gl_Position.z += misc.x * gl_Position.w;
}
