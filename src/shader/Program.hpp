#pragma once

#include "vfx.hpp"

#include <Geode/Result.hpp>
#include <Geode/cocos/platform/CCGL.h>
#include <functional>
#include <map>
#include <string>
#include <string_view>

namespace imeslib {

    constexpr float pxReference = 1080.f;

    struct Uniform {
        GLint location = -1;
        GLenum type = 0;
        GLint size = 0;
        GLint rect = -1;
        GLenum filter = 0;
    };

    struct Builtins {
        GLint scene = -1;
        GLint input = -1;
        GLint prev = -1;
        GLint time = -1;
        GLint delta = -1;
        GLint resolution = -1;
        GLint texel = -1;
        GLint sceneTexel = -1;
        GLint transparent = -1;
        GLint intensity = -1;
        GLint anchor = -1;
        GLint zoom = -1;
        GLint px = -1;
        GLint blend = -1;
        GLint uvRect = -1;
        GLint quad = -1;
    };

    struct Program {
        GLuint name = 0;
        std::map<std::string, Uniform, std::less<>> uniforms;
        Builtins builtins;
        vfx::ParamInfos defaults;
        bool material = false;
    };

    geode::Result<Program> compileProgram(std::string_view source, bool material = false);
} // namespace imeslib
