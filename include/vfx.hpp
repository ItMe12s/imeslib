#pragma once

#include <Geode/Enums.hpp>
#include <Geode/loader/EventExport.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/utils/cocos.hpp>
#include <array>
#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#define MY_MOD_ID "imes.imeslib"

namespace imeslib::vfx {

    // Types
    struct Frame {
        std::string name;
    };

    struct File {
        asp::fs::Path path;
    };

    using Texture = std::variant<geode::Ref<cocos2d::CCTexture2D>, Frame, File>;
    using Value = std::variant<
        bool, int, float, cocos2d::CCPoint, std::array<float, 3>, std::array<float, 4>,
        cocos2d::ccColor4F, std::vector<float>, Texture>;
    using Params = std::vector<std::pair<std::string, Value>>;

    // Targets
    struct Game {
        bool hud = false;
    };

    struct Scene {};

    struct Node {
        geode::WeakRef<cocos2d::CCNode> node;
        float padding = 0.f;
    };

    struct Hud {};

    using Target = std::variant<Game, Scene, Node, Hud>;

    // Options
    struct Fade {
        float time = 0.f;
        EasingType easing = EasingType::None;
    };

    struct Filter {
        bool self = false;
        bool others = false;
        std::vector<std::string> mods, shaders;
    };

    enum class State {
        Shown,
        Hidden,
        Paused,
        Resumed,
        Suppressed,
        Released,
        Destroyed
    };

    // Handle
    struct Fx {
        uint32_t id = 0;
        uint32_t gen = 0;

        static geode::Result<Fx> create(
            std::string shader, Params params = {}, geode::Mod* caller = geode::Mod::get()
        );
        void destroy() const;
        bool isValid() const;
        void addTarget(Target target) const;
        void removeTarget(Target target) const;
        void show(Fade fade = {}) const;
        void hide(Fade fade = {}) const;
        bool isShown() const;
    };

    // Exports
    GEODE_EVENT_EXPORT(int, apiVersion, (), ());
    GEODE_EVENT_EXPORT(std::vector<std::string>, shaders, (), ());
    GEODE_EVENT_EXPORT(std::vector<std::string>, list, (), ());

    namespace detail {
        GEODE_EVENT_EXPORT(
            geode::Result<Fx>, create, (geode::Mod * caller, std::string shader, Params params),
            (caller, shader, params)
        );
        GEODE_EVENT_EXPORT(void, destroy, (Fx fx), (fx));
        GEODE_EVENT_EXPORT(bool, isValid, (Fx fx), (fx));
        GEODE_EVENT_EXPORT(void, addTarget, (Fx fx, Target target), (fx, target));
        GEODE_EVENT_EXPORT(void, removeTarget, (Fx fx, Target target), (fx, target));
        GEODE_EVENT_EXPORT(void, show, (Fx fx, Fade fade), (fx, fade));
        GEODE_EVENT_EXPORT(void, hide, (Fx fx, Fade fade), (fx, fade));
        GEODE_EVENT_EXPORT(bool, isShown, (Fx fx), (fx));
        GEODE_EVENT_EXPORT(
            geode::Result<>, load, (geode::Mod * caller, std::string name, File file),
            (caller, name, file)
        );
    } // namespace detail

    // Wrappers
    inline geode::Result<Fx> Fx::create(std::string shader, Params params, geode::Mod* caller) {
        return detail::create(caller, std::move(shader), std::move(params));
    }

    inline void Fx::destroy() const {
        detail::destroy(*this);
    }

    inline bool Fx::isValid() const {
        return detail::isValid(*this);
    }

    inline void Fx::addTarget(Target target) const {
        detail::addTarget(*this, std::move(target));
    }

    inline void Fx::removeTarget(Target target) const {
        detail::removeTarget(*this, std::move(target));
    }

    inline void Fx::show(Fade fade) const {
        detail::show(*this, fade);
    }

    inline void Fx::hide(Fade fade) const {
        detail::hide(*this, fade);
    }

    inline bool Fx::isShown() const {
        return detail::isShown(*this);
    }

    inline geode::Result<> load(std::string name, File file, geode::Mod* caller = geode::Mod::get()) {
        return detail::load(caller, std::move(name), std::move(file));
    }
} // namespace imeslib::vfx

#undef MY_MOD_ID
