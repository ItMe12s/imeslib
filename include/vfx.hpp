#pragma once

#include <Geode/binding/GameObject.hpp>
#include <Geode/loader/EventExport.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/loader/Priority.hpp>
#include <Geode/utils/cocos.hpp>
#include <array>
#include <concepts>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#define MY_MOD_ID "imes.imeslib"

namespace imeslib::vfx {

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

    struct Material {
        geode::WeakRef<cocos2d::CCNode> node;
    };

    using Target = std::variant<Game, Scene, Node, Hud, Material>;

    // Textures
    struct Frame {
        std::string name;
    };

    struct File {
        asp::fs::Path path;
    };

    struct GameView {
        bool hud = false;
    };

    struct Fx;

    struct FxOutput {
        uint32_t id = 0;
        uint32_t gen = 0;
        std::optional<Target> target;

        explicit FxOutput(Fx fx, std::optional<Target> target = std::nullopt);
    };

    using Texture = std::variant<geode::Ref<cocos2d::CCTexture2D>, Frame, File, GameView, FxOutput>;

    // Params
    using Value = std::variant<
        bool, int, float, cocos2d::CCPoint, std::array<float, 3>, std::array<float, 4>,
        cocos2d::ccColor4F, std::vector<float>, Texture>;
    using Params = std::vector<std::pair<std::string, Value>>;

    struct Pass {
        std::string name;
        std::string shader;
        float scale = 1.f;
        std::vector<std::pair<std::string, std::string>> inputs;
        Params params;
        bool nearest = false;
        std::string prev;
    };

    struct ParamInfo {
        std::string name;
        Value value;
        std::optional<float> min;
        std::optional<float> max;
    };

    using ParamInfos = std::vector<ParamInfo>;

    // Options
    enum class EasingStyle {
        Linear,
        Sine,
        Back,
        Quad,
        Quart,
        Quint,
        Bounce,
        Elastic,
        Exponential,
        Circular,
        Cubic
    };

    enum class EasingDirection {
        In,
        Out,
        InOut
    };

    struct TweenInfo {
        float time = 1.f;
        EasingStyle style = EasingStyle::Quad;
        EasingDirection direction = EasingDirection::Out;
        int repeatCount = 0;
        bool reverses = false;
        float delay = 0.f;
    };

    struct Filter {
        bool self = false;
        bool others = false;
        std::vector<std::string> mods, shaders;
    };

    enum class Blend {
        Normal,
        Add,
        Multiply,
        Screen,
        Overlay,
        Lighten,
        Darken,
        Subtract,
        Difference,
        SoftLight,
        ColorDodge,
        HardLight,
        Color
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

    struct StateEvent : geode::Event<StateEvent, bool(State), void(uint64_t fx)> {
        using Event::Event;
    };

    // Handle
    struct Param;

    struct Fx {
        uint32_t id = 0;
        uint32_t gen = 0;

        static geode::Result<Fx> create(
            std::string shader, Params params = {}, geode::Mod* caller = geode::Mod::get()
        );
        static geode::Result<Fx> create(
            std::vector<Pass> passes, Params params = {}, geode::Mod* caller = geode::Mod::get()
        );
        void destroy() const;
        bool isValid() const;
        void addTarget(Target target) const;
        void removeTarget(Target target) const;
        void show(TweenInfo fade = {.time = 0.f}) const;
        void hide(TweenInfo fade = {.time = 0.f}) const;
        bool isShown() const;
        void pause() const;
        void resume() const;
        bool isPaused() const;
        bool isSuppressed() const;
        void setPersist(bool persist = true) const;
        void setAnchor(geode::WeakRef<GameObject> obj) const;
        void setBlend(Blend blend) const;
        void setPriority(int priority = geode::Priority::Normal) const;
        void setPriorityAfter(std::string id) const;
        void setPriorityBefore(std::string id) const;
        geode::ListenerHandle onState(geode::CopyableFunction<void(State)> callback) const;
        Param param(std::string key) const;
        void set(Params params) const;

        bool operator==(Fx const&) const = default;
    };

    struct Param {
        Fx fx;
        uint32_t index = 0;

        Param const& operator=(Value value) const;

        template <std::same_as<double> T>
        Param const& operator=(T value) const {
            return *this = Value(static_cast<float>(value));
        }

        void tween(Value to, TweenInfo info = {}) const;

        template <std::same_as<double> T>
        void tween(T to, TweenInfo info = {}) const {
            tween(Value(static_cast<float>(to)), info);
        }

        operator Value() const;
    };

    class Suppression {
    public:
        Suppression() = default;

        explicit Suppression(uint64_t id) : m_id(id) {}

        Suppression(Suppression&& other) noexcept;
        Suppression& operator=(Suppression&& other) noexcept;
        ~Suppression();

    private:
        uint64_t m_id = 0;
    };

    // Exports
    GEODE_EVENT_EXPORT(int, apiVersion, (), ());
    GEODE_EVENT_EXPORT(std::vector<std::string>, shaders, (), ());
    GEODE_EVENT_EXPORT(ParamInfos, info, (std::string shader), (shader));
    GEODE_EVENT_EXPORT(std::vector<std::string>, list, (), ());

    namespace detail {
        inline uint64_t key(Fx fx) {
            return (static_cast<uint64_t>(fx.id) << 32) | fx.gen;
        }

        GEODE_EVENT_EXPORT(
            geode::Result<Fx>, create, (geode::Mod * caller, std::string shader, Params params),
            (caller, shader, params)
        );
        GEODE_EVENT_EXPORT(
            geode::Result<Fx>, createGraph,
            (geode::Mod * caller, std::vector<Pass> passes, Params params), (caller, passes, params)
        );
        GEODE_EVENT_EXPORT(
            geode::Result<Fx>, play,
            (geode::Mod * caller, std::string shader, Target target, Params params, float duration),
            (caller, shader, target, params, duration)
        );
        GEODE_EVENT_EXPORT(
            geode::Result<Fx>, playGraph,
            (geode::Mod * caller, std::vector<Pass> passes, Target target, Params params,
             float duration),
            (caller, passes, target, params, duration)
        );
        GEODE_EVENT_EXPORT(void, destroy, (Fx fx), (fx));
        GEODE_EVENT_EXPORT(bool, isValid, (Fx fx), (fx));
        GEODE_EVENT_EXPORT(void, addTarget, (Fx fx, Target target), (fx, target));
        GEODE_EVENT_EXPORT(void, removeTarget, (Fx fx, Target target), (fx, target));
        GEODE_EVENT_EXPORT(void, show, (Fx fx, TweenInfo fade), (fx, fade));
        GEODE_EVENT_EXPORT(void, hide, (Fx fx, TweenInfo fade), (fx, fade));
        GEODE_EVENT_EXPORT(bool, isShown, (Fx fx), (fx));
        GEODE_EVENT_EXPORT(void, pause, (Fx fx), (fx));
        GEODE_EVENT_EXPORT(void, resume, (Fx fx), (fx));
        GEODE_EVENT_EXPORT(bool, isPaused, (Fx fx), (fx));
        GEODE_EVENT_EXPORT(bool, isSuppressed, (Fx fx), (fx));
        GEODE_EVENT_EXPORT(void, setPersist, (Fx fx, bool persist), (fx, persist));
        GEODE_EVENT_EXPORT(void, setAnchor, (Fx fx, geode::WeakRef<GameObject> obj), (fx, obj));
        GEODE_EVENT_EXPORT(void, setBlend, (Fx fx, Blend blend), (fx, blend));
        GEODE_EVENT_EXPORT(void, setPriority, (Fx fx, int priority), (fx, priority));
        GEODE_EVENT_EXPORT(void, setPriorityAfter, (Fx fx, std::string id), (fx, id));
        GEODE_EVENT_EXPORT(void, setPriorityBefore, (Fx fx, std::string id), (fx, id));
        GEODE_EVENT_EXPORT(Param, param, (Fx fx, std::string key), (fx, key));
        GEODE_EVENT_EXPORT(void, setParam, (Param param, Value value), (param, value));
        GEODE_EVENT_EXPORT(Value, getParam, (Param param), (param));
        GEODE_EVENT_EXPORT(void, tween, (Param param, Value to, TweenInfo info), (param, to, info));
        GEODE_EVENT_EXPORT(void, set, (Fx fx, Params params), (fx, params));
        GEODE_EVENT_EXPORT(
            geode::Result<>, load, (geode::Mod * caller, std::string name, File file),
            (caller, name, file)
        );
        GEODE_EVENT_EXPORT(uint64_t, suppress, (geode::Mod * caller, Filter filter), (caller, filter));
        GEODE_EVENT_EXPORT(void, unsuppress, (uint64_t id), (id));
    } // namespace detail

    // Wrappers
    inline FxOutput::FxOutput(Fx fx, std::optional<Target> target) :
        id(fx.id), gen(fx.gen), target(std::move(target)) {}

    inline geode::Result<Fx> Fx::create(std::string shader, Params params, geode::Mod* caller) {
        return detail::create(caller, std::move(shader), std::move(params));
    }

    inline geode::Result<Fx> Fx::create(std::vector<Pass> passes, Params params, geode::Mod* caller) {
        return detail::createGraph(caller, std::move(passes), std::move(params));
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

    inline void Fx::show(TweenInfo fade) const {
        detail::show(*this, fade);
    }

    inline void Fx::hide(TweenInfo fade) const {
        detail::hide(*this, fade);
    }

    inline bool Fx::isShown() const {
        return detail::isShown(*this);
    }

    inline void Fx::pause() const {
        detail::pause(*this);
    }

    inline void Fx::resume() const {
        detail::resume(*this);
    }

    inline bool Fx::isPaused() const {
        return detail::isPaused(*this);
    }

    inline bool Fx::isSuppressed() const {
        return detail::isSuppressed(*this);
    }

    inline void Fx::setPersist(bool persist) const {
        detail::setPersist(*this, persist);
    }

    inline void Fx::setAnchor(geode::WeakRef<GameObject> obj) const {
        detail::setAnchor(*this, std::move(obj));
    }

    inline void Fx::setBlend(Blend blend) const {
        detail::setBlend(*this, blend);
    }

    inline void Fx::setPriority(int priority) const {
        detail::setPriority(*this, priority);
    }

    inline void Fx::setPriorityAfter(std::string id) const {
        detail::setPriorityAfter(*this, std::move(id));
    }

    inline void Fx::setPriorityBefore(std::string id) const {
        detail::setPriorityBefore(*this, std::move(id));
    }

    inline geode::ListenerHandle Fx::onState(geode::CopyableFunction<void(State)> callback) const {
        return StateEvent(detail::key(*this)).listen(std::move(callback));
    }

    inline Param Fx::param(std::string key) const {
        return detail::param(*this, std::move(key));
    }

    inline void Fx::set(Params params) const {
        detail::set(*this, std::move(params));
    }

    inline Param const& Param::operator=(Value value) const {
        detail::setParam(*this, std::move(value));
        return *this;
    }

    inline void Param::tween(Value to, TweenInfo info) const {
        detail::tween(*this, std::move(to), info);
    }

    inline Param::operator Value() const {
        return detail::getParam(*this);
    }

    inline Suppression::Suppression(Suppression&& other) noexcept :
        m_id(std::exchange(other.m_id, 0)) {}

    inline Suppression& Suppression::operator=(Suppression&& other) noexcept {
        if (this == &other) return *this;
        if (m_id) detail::unsuppress(m_id);
        m_id = std::exchange(other.m_id, 0);
        return *this;
    }

    inline Suppression::~Suppression() {
        if (m_id) detail::unsuppress(m_id);
    }

    inline geode::Result<> load(std::string name, File file, geode::Mod* caller = geode::Mod::get()) {
        return detail::load(caller, std::move(name), std::move(file));
    }

    inline geode::Result<Fx> play(
        std::string shader, Target target, Params params, float duration,
        geode::Mod* caller = geode::Mod::get()
    ) {
        return detail::play(caller, std::move(shader), std::move(target), std::move(params), duration);
    }

    inline geode::Result<Fx> play(
        std::vector<Pass> passes, Target target, Params params, float duration,
        geode::Mod* caller = geode::Mod::get()
    ) {
        return detail::playGraph(
            caller, std::move(passes), std::move(target), std::move(params), duration
        );
    }

    inline Suppression suppress(Filter filter, geode::Mod* caller = geode::Mod::get()) {
        return Suppression(detail::suppress(caller, std::move(filter)));
    }
} // namespace imeslib::vfx

#undef MY_MOD_ID
