#pragma once

#include "../include/vfx.hpp"
#include "Program.hpp"

#include <array>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace imeslib {

    // Types
    struct Shader {
        std::string file;
        Program program;
    };

    struct Sampler {
        geode::Ref<cocos2d::CCTexture2D> texture;
        std::array<float, 4> rect = {};
    };

    struct Tween {
        vfx::Value from;
        vfx::Value to;
        vfx::TweenInfo info;
        float elapsed = 0.f;
    };

    struct Slot {
        std::vector<std::string> steps;
        geode::Mod* owner = nullptr;
        vfx::Params params;
        std::vector<vfx::Target> targets;
        bool shown = false;
        float fade = 0.f;
        bool paused = false;
        bool persist = false;
        int priority = geode::Priority::Normal;
        std::string after;
        std::string before;
        std::optional<float> lifetime;
        uint32_t gen = 0;
        bool alive = false;
        uint64_t created = 0;
        float time = 0.f;
        float delta = 0.f;
        std::map<std::string, Sampler, std::less<>> textures;
        std::map<uint32_t, Tween> tweens;
        std::optional<Tween> fadeTween;
    };

    // Registry
    inline std::map<std::string, Shader> registry;
    inline std::vector<Slot> slots;

    inline Slot* find(vfx::Fx fx) {
        if (fx.id == 0 || fx.id > slots.size()) return nullptr;
        auto& slot = slots[fx.id - 1];
        return slot.alive && slot.gen == fx.gen ? &slot : nullptr;
    }

    void warnOnce(Slot const& slot, std::string_view what, std::string const& key);
    void destroyFx(vfx::Fx fx);

    // Shaders
    geode::Result<Program> compileFile(std::string const& filename, std::string_view shader);

    // Capture
    void refreshCapture();
    void releaseCapture(bool deleteNames);

    // Params
    bool fits(Uniform const& u, vfx::Value const& value);
    std::optional<vfx::Value> defaultValue(Uniform const& u);
    void resolveTextures(Slot& slot);
    std::optional<std::pair<size_t, std::string_view>> paramTarget(Slot const& slot, std::string_view key);
    void uploadParams(Slot const& slot, Program const& program, size_t step);

    // Tweens
    void startTween(Slot& slot, uint32_t index, vfx::Value to, vfx::TweenInfo info);
    bool stepTween(Tween& tween, vfx::Value& target, float delta);
    void stepTweens(Slot& slot);
} // namespace imeslib
