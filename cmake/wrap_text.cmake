# Turns a text file (the HLSL shaders) into a header with the text as one string.
file(READ ${IN} body)
file(WRITE ${OUT} "// Generated from ${NAME}; do not edit.\n#pragma once\nnamespace {\nconstexpr char ${VAR}[] = R\"GH_TEXT(${body})GH_TEXT\";\n}\n")
