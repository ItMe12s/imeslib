#pragma once

#include "fx/Registry.hpp"

#include <optional>

namespace imeslib {

    std::optional<Tween> makeTween(vfx::Value& current, vfx::Value to, vfx::TweenInfo info);
    void startTween(Slot& slot, uint32_t index, vfx::Value to, vfx::TweenInfo info);
    bool stepTween(Tween& tween, vfx::Value& target, float delta);
    void stepTweens(Slot& slot);
} // namespace imeslib
