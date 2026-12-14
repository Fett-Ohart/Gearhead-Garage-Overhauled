#version 450
#extension GL_GOOGLE_include_directive : require
// Simple lighting close to the original's look: one sun-like light plus ambient, both sides lit. The shading itself is
// in model_shade.glsl, shared with look3.frag (the Enhanced look 3 engine): paint finishes live there.
#include "model_shade.glsl"

void main() { gh_shade(); }
