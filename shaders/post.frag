#version 450
// Enhanced look 3: the last pass. The HDR scene (look3.frag, resolved from 4x MSAA) gets a soft bloom from blurred
// copies at 1/4, 1/8 and 1/16 size, a filmic tone map (ACES fit) in linear light, and is then laid over the sky
// picture or the view's background colour by its coverage (alpha), so cut-out edges and see-through glass stay right.
layout(location = 0) in vec2 v_uv;
layout(set = 2, binding = 0) uniform sampler2D hdr;
layout(set = 2, binding = 1) uniform sampler2D b4;
layout(set = 2, binding = 2) uniform sampler2D b8;
layout(set = 2, binding = 3) uniform sampler2D b16;
layout(set = 2, binding = 4) uniform sampler2D sky;
layout(set = 3, binding = 0) uniform Post {
    vec4 p;       // x: exposure; y: bloom strength; z: bloom threshold; w: 1 = sky picture
    vec4 texel;   // xy: 1 / size of b4; zw: 1 / size of b8
    vec4 texel2;  // xy: 1 / size of b16; z: sky covers the top z of the view (0..1); w: 1 = bloom on
    vec4 bg;      // the view's background colour (straight alpha), under the sky picture's bottom edge too
};
layout(location = 0) out vec4 out_color;

vec3 aces(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }

vec3 blur(sampler2D t, vec2 uv, vec2 px) {
    vec3 s = texture(t, uv).rgb * 0.25;
    s += (texture(t, uv + vec2(px.x, 0.0) * 1.5).rgb + texture(t, uv - vec2(px.x, 0.0) * 1.5).rgb +
          texture(t, uv + vec2(0.0, px.y) * 1.5).rgb + texture(t, uv - vec2(0.0, px.y) * 1.5).rgb) * 0.125;
    s += (texture(t, uv + px * 1.5).rgb + texture(t, uv - px * 1.5).rgb + texture(t, uv + vec2(px.x, -px.y) * 1.5).rgb +
          texture(t, uv + vec2(-px.x, px.y) * 1.5).rgb) * 0.0625;
    return s;
}

void main() {
    vec4 s = texture(hdr, v_uv);
    float a = clamp(s.a, 0.0, 1.0);
    vec3 c = a > 0.001 ? s.rgb / a : vec3(0.0);  // the background was cleared to nothing: undo its share of edge pixels
    if (texel2.w > 0.5) {
        float thr = p.z;
        vec3 b = max(blur(b4, v_uv, texel.xy) - thr, 0.0) * 0.5 + max(blur(b8, v_uv, texel.zw) - thr, 0.0) * 0.8 +
                 max(blur(b16, v_uv, texel2.xy) - thr, 0.0) * 1.0;
        c += b * p.y;
        a = max(a, clamp(dot(b * p.y, vec3(0.33)), 0.0, 1.0));  // a glow spills a little past the car's edge
    }
    // filmic shoulder for the bright end (HDR highlights roll off instead of clipping); the darks and mid-tones keep
    // the game's own colours, so night scenes and the original palette are not crushed by the curve's toe
    vec3 lin = pow(max(c, 0.0), vec3(2.2)) * p.x;
    vec3 tone = pow(aces(lin), vec3(1.0 / 2.2));
    float peak = max(c.r, max(c.g, c.b));
    c = mix(clamp(c, 0.0, 1.0), tone, smoothstep(0.35, 0.9, peak));
    vec4 under = bg;
    if (p.w > 0.5 && v_uv.y < texel2.z) under = vec4(texture(sky, vec2(v_uv.x, v_uv.y / texel2.z)).rgb, 1.0);
    float oa = a + under.a * (1.0 - a);
    vec3 rgb = oa > 0.0001 ? (c * a + under.rgb * under.a * (1.0 - a)) / oa : vec3(0.0);
    out_color = vec4(rgb, oa);
}
