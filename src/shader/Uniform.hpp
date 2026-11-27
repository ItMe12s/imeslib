#pragma once

#include "shader/Program.hpp"
#include "vfx.hpp"

#include <optional>
#include <string_view>

namespace imeslib {

    GLint laneCount(GLenum type);
    bool fits(Uniform const& u, vfx::Value const& value);
    std::optional<vfx::Value> defaultValue(Uniform const& u);
    std::string_view typeName(Uniform const& u);
} // namespace imeslib
