#pragma once

#include <Geode/Result.hpp>
#include <Geode/cocos/platform/CCGL.h>
#include <string_view>

namespace imeslib {
    geode::Result<GLuint> compileProgram(std::string_view effect);
}
