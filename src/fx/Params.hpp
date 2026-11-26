#pragma once

#include "fx/Registry.hpp"

#include <optional>
#include <string_view>
#include <utility>

namespace imeslib {

    bool fits(Uniform const& u, vfx::Value const& value);
    std::optional<vfx::Value> defaultValue(Uniform const& u);
    void resolveTextures(Slot& slot);
    std::optional<std::pair<size_t, std::string_view>> paramTarget(Slot const& slot, std::string_view key);
    GLint uploadParams(Slot const& slot, Program const& program, size_t step);
} // namespace imeslib
