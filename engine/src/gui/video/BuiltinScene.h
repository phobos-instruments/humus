// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace hum {

inline const char* builtinSceneSource() {
    return
        "uniform float rings, waves, petals, spin, zoom, hue, colour, flash;\n"
        "void main() {\n"
        "    vec2 p = uv * 2.0 - 1.0;\n"
        "    p.x *= hum_Resolution.x / max(hum_Resolution.y, 1.0);\n"
        "    p *= exp2((0.5 - zoom) * 2.0);\n"
        "    float t = hum_Time * 0.5;\n"
        "    float r = length(p);\n"
        "    float a = atan(p.y, p.x) + t * (spin - 0.5) * 4.0;\n"
        "    float n = floor(1.0 + petals * 5.99);\n"
        "    float v = sin(r * (5.0 + 9.0 * rings) - t * 2.5 + hum_Bands[1] * 7.0)\n"
        "            + sin(a * n + t + hum_Bands[4] * 5.0)\n"
        "            + sin((p.x + p.y) * (3.0 + 3.0 * waves) + t * 1.7);\n"
        "    v *= 0.3333;\n"
        "    vec3 col = 0.5 + 0.5 * sin(v * 3.14159 + 6.28318 * hue\n"
        "                               + vec3(0.0, 2.1, 4.2));\n"
        "    col = mix(vec3(dot(col, vec3(0.299, 0.587, 0.114))), col, colour * 2.0);\n"
        "    col *= (0.25 + 0.75 * hum_Level) * hum_Brightness;\n"
        "    col += vec3(0.9, 0.65, 0.3) * hum_OnBeat * flash * 0.6 * hum_Brightness;\n"
        "    gl_FragColor = vec4(clamp(col, 0.0, 1.0), 1.0);\n"
        "}\n";
}

inline std::vector<std::pair<std::string, std::string>> builtinSceneFormerKnobs() {
    return {{"rings", "Knob1"}, {"hue", "Knob2"}, {"waves", "Knob3"}};
}

}
