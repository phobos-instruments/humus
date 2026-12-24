// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <map>
#include <string>

#include <juce_opengl/juce_opengl.h>

#include "gui/video/VisualPlan.h"

namespace hum {

struct UniformShape {
    int comps = 1;
    bool whole = false;
};

inline bool shapeOfType(unsigned int type, UniformShape& out) {
    using namespace juce::gl;
    switch (type) {
        case GL_FLOAT: out = {1, false}; return true;
        case GL_FLOAT_VEC2: out = {2, false}; return true;
        case GL_FLOAT_VEC3: out = {3, false}; return true;
        case GL_FLOAT_VEC4: out = {4, false}; return true;
        case GL_INT: case GL_BOOL: out = {1, true}; return true;
        case GL_INT_VEC2: case GL_BOOL_VEC2: out = {2, true}; return true;
        case GL_INT_VEC3: case GL_BOOL_VEC3: out = {3, true}; return true;
        case GL_INT_VEC4: case GL_BOOL_VEC4: out = {4, true}; return true;
        default: return false;
    }
}

inline std::map<std::string, UniformShape> uniformShapes(unsigned int program) {
    using namespace juce::gl;
    std::map<std::string, UniformShape> out;
    GLint count = 0;
    glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &count);
    for (GLint i = 0; i < count; ++i) {
        GLchar name[128] = {};
        GLsizei length = 0;
        GLint size = 0;
        GLenum type = 0;
        glGetActiveUniform(program, (GLuint) i, (GLsizei) sizeof(name), &length, &size, &type, name);
        std::string n(name, (std::size_t) length);
        if (const auto bracket = n.find('['); bracket != std::string::npos) n.resize(bracket);
        if (UniformShape shape; shapeOfType(type, shape)) out[n] = shape;
    }
    return out;
}

inline void setFitted(int location, const UniformShape& shape, const visual::UniformValue& u) {
    using namespace juce::gl;
    float v[4] = {u.v[0], u.v[1], u.v[2], u.v[3]};
    if (u.comps == 1)
        for (int i = 1; i < 4; ++i) v[i] = u.v[0];
    if (shape.whole) {
        const int w[4] = {(int) v[0], (int) v[1], (int) v[2], (int) v[3]};
        if (shape.comps == 1) glUniform1i(location, w[0]);
        else if (shape.comps == 2) glUniform2i(location, w[0], w[1]);
        else if (shape.comps == 3) glUniform3i(location, w[0], w[1], w[2]);
        else glUniform4i(location, w[0], w[1], w[2], w[3]);
        return;
    }
    if (shape.comps == 1) glUniform1f(location, v[0]);
    else if (shape.comps == 2) glUniform2f(location, v[0], v[1]);
    else if (shape.comps == 3) glUniform3f(location, v[0], v[1], v[2]);
    else glUniform4f(location, v[0], v[1], v[2], v[3]);
}

}
