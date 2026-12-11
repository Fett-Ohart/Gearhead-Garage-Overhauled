# Turns glslangValidator's --vn header (an array of uint32 words) into helpers returning bytes and size.
file(READ ${IN} body)
file(WRITE ${OUT} "// Generated from a GLSL shader; do not edit.\n#pragma once\n#include <cstddef>\n#include <cstdint>\nnamespace {\n${body}\ninline const uint8_t* ${VAR}_bytes() { return reinterpret_cast<const uint8_t*>(${VAR}_words); }\ninline size_t ${VAR}_size() { return sizeof(${VAR}_words); }\n}\n")
