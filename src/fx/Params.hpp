#pragma once

#include "fx/Slot.hpp"

#include <optional>
#include <string_view>
#include <utility>

namespace imeslib {

    void resolveTextures(Slot& slot);
    std::optional<std::pair<size_t, std::string_view>> paramTarget(Slot const& slot, std::string_view key);
    Uniform const* uniformOf(Slot const& slot, std::string_view key);
    GLint uploadParams(Slot const& slot, Program const& program, size_t pass);
    void restoreFilters();
} // namespace imeslib
