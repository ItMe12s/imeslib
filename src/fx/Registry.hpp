#pragma once

#include "shader/Program.hpp"
#include "vfx.hpp"

#include <array>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace imeslib {

    // Types
    struct Shader {
        std::string file;
        Program program;
        bool graph = false;
        uint32_t loads = 0;
    };

    struct PassInfo {
        std::string name;
        float scale = 1.f;
        std::vector<std::pair<std::string, size_t>> inputs;
        GLenum filter = GL_LINEAR;
    };

    struct Sampler {
        geode::Ref<cocos2d::CCTexture2D> texture;
        std::array<float, 4> rect = {};
        std::optional<vfx::GameView> view;
        std::optional<vfx::FxOutput> output;
    };

    struct Tween {
        vfx::Value from;
        vfx::Value to;
        vfx::TweenInfo info;
        float elapsed = 0.f;
    };

    struct MaterialProgram {
        geode::Ref<cocos2d::CCGLProgram> cc;
        Program program;
        uint32_t loads = 0;
    };

    struct Slot {
        std::vector<std::string> steps;
        std::vector<Program const*> programs;
        std::vector<PassInfo> passes;
        std::string graph;
        geode::Mod* owner = nullptr;
        vfx::Params params;
        std::vector<vfx::Target> targets;
        geode::WeakRef<GameObject> anchor;
        cocos2d::CCPoint anchorUv = {0.5f, 0.5f};
        float zoom = 1.f;
        bool shown = false;
        float fade = 0.f;
        bool paused = false;
        bool suppressed = false;
        bool persist = false;
        vfx::Blend blend = vfx::Blend::Normal;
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
        std::optional<MaterialProgram> material;
    };

    // Registry
    inline std::map<std::string, Shader> registry;
    inline std::vector<Slot> slots;

    inline Slot* find(vfx::Fx fx) {
        if (fx.id == 0 || fx.id > slots.size()) return nullptr;
        auto& slot = slots[fx.id - 1];
        return slot.alive && slot.gen == fx.gen ? &slot : nullptr;
    }

    inline vfx::Fx handleOf(Slot const& slot) {
        return {static_cast<uint32_t>(&slot - slots.data() + 1), slot.gen};
    }

    inline bool isActive(Slot const& slot) {
        return slot.alive && !slot.suppressed && (slot.shown || slot.fade > 0.f);
    }

    inline geode::WeakRef<cocos2d::CCNode> const* nodeOf(vfx::Target const& target) {
        if (auto node = std::get_if<vfx::Node>(&target)) return &node->node;
        if (auto material = std::get_if<vfx::Material>(&target)) return &material->node;
        return nullptr;
    }

    void warnOnce(Slot const& slot, std::string_view what, std::string_view key);
    void destroyFx(vfx::Fx fx);
} // namespace imeslib
