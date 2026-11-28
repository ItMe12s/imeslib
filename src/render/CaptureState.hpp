#pragma once

#include "fx/Slot.hpp"
#include "render/Gl.hpp"
#include "shader/Program.hpp"
#include "vfx.hpp"

#include <Geode/cocos/base_nodes/CCNode.h>
#include <Geode/loader/Hook.hpp>
#include <Geode/utils/function.hpp>
#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <ranges>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace imeslib {

    // Types
    struct Prev {
        std::array<RenderTarget, 2> targets;
        std::array<GLsizei, 2> size = {};
        uint32_t gen = 0;
        unsigned frame = 0;
    };

    struct Kept {
        RenderTarget target;
        std::optional<size_t> prevStep;
        uint32_t gen = 0;
        unsigned frame = 0;
    };

    struct Pooled {
        RenderTarget target;
        GLsizei w = 0;
        GLsizei h = 0;
        unsigned frame = 0;
        bool busy = false;
    };

    using PrevKey = std::pair<size_t, size_t>;

    struct Capture {
        RenderTarget target;
        std::deque<Pooled> pool;
        std::map<PrevKey, Prev> prevs;
        std::map<size_t, Kept> kept;
        RenderTarget output;
        GLuint view = 0;
        unsigned viewFrame = 0;
        bool capturing = false;
    };

    struct Rect {
        GLint x;
        GLint y;
        GLsizei w;
        GLsizei h;
    };

    struct Active {
        GLuint framebuffer;
        std::array<GLint, 4> viewport;
        std::array<GLint, 2> offset;
        std::array<float, 2> scale;
    };

    enum class Backdrop {
        Caller,
        Black,
        Transparent
    };

    enum class Upscaler {
        Nearest,
        Bilinear,
        Fsr
    };

    struct Pass {
        Program const* program;
        size_t index;
        uint32_t gen;
        size_t step;
        bool last;
        size_t first;
        float scale;
        GLenum filter;
        size_t prev;

        Slot const& slot() const {
            return slots[index];
        }

        bool live() const {
            return slot().alive && slot().gen == gen;
        }
    };

    struct Out {
        RenderTarget* target = nullptr;
        Pooled* pooled = nullptr;
        GLenum filter = GL_LINEAR;
    };

    // State
    inline geode::Hook* sceneHook = nullptr;
    inline geode::Hook* gameHook = nullptr;
    inline geode::Hook* scissorHook = nullptr;
    inline geode::Hook* viewportHook = nullptr;
    inline Capture sceneCapture;
    inline Capture worldCapture;
    inline Capture hudCapture;
    inline Capture gameCapture;
    inline std::unordered_map<cocos2d::CCNode*, Capture> nodeCaptures;

    inline void forEachCapture(geode::FunctionRef<void(Capture&)> fn) {
        for (auto state : {&sceneCapture, &worldCapture, &hudCapture, &gameCapture})
            fn(*state);
        for (auto& state : nodeCaptures | std::views::values)
            fn(state);
    }

    inline Program copyProgram;
    inline bool copyFailed = false;
    inline bool ssaaFailed = false;
    inline bool fsrFailed = false;
    inline float worldScale = 1.f;
    inline Upscaler upscaler = Upscaler::Bilinear;
    inline float fsrStrength = 1.f;
    inline std::optional<Active> active;

    // Chain
    template <class T>
    inline bool holds(vfx::Target const& target) {
        return std::holds_alternative<T>(target);
    }

    inline auto isGame(bool hud) {
        return [hud](vfx::Target const& target) {
            auto game = std::get_if<vfx::Game>(&target);
            return game && game->hud == hud;
        };
    }

    inline GLint scaledBy(float n, float factor) {
        return static_cast<GLint>(std::lround(n * factor));
    }

    std::vector<Pass> chainOf(geode::FunctionRef<bool(vfx::Target const&)> match);
    bool anyView(std::optional<bool> hud = std::nullopt);

    // Draw
    void setDrawState();
    std::array<GLsizei, 2> passSize(Pass const& pass, GLsizei w, GLsizei h);
    void drawPass(
        Pass const& pass, std::vector<Out> const& outs, Out const& source, Out const& input,
        Out const& prev, GLsizei w, GLsizei h, bool transparent, std::array<float, 4> const& screen
    );
    bool copyReady();
    void drawCopy(
        Program const& program, RenderTarget const& source, GLsizei w, GLsizei h, bool transparent
    );
    void resolve(RenderTarget& source, GLsizei w, GLsizei h, bool transparent);

    // Capture
    void capture(
        Capture& state, std::vector<Pass> const& chain, Backdrop backdrop, std::optional<Rect> area,
        geode::FunctionRef<void()> visit, bool keep = false, float scale = 1.f
    );
    void visitNode(cocos2d::CCNode* node, Capture& state, geode::FunctionRef<void()> visit);
} // namespace imeslib
