#include "render/Capture.hpp"

#include "fx/Params.hpp"
#include "fx/Registry.hpp"
#include "render/Gl.hpp"
#include "shader/Loader.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCNode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <limits>
#include <map>
#include <optional>
#include <ranges>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#ifdef GEODE_IS_MOBILE
    #include <Geode/modify/CCEGLViewProtocol.hpp>
#else
    #include <Geode/modify/CCEGLView.hpp>
#endif

using namespace geode::prelude;

namespace imeslib {

    // State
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

#ifdef GEODE_IS_MOBILE
    using ScissorView = CCEGLViewProtocol;
    constexpr auto scissorName = "cocos2d::CCEGLViewProtocol::setScissorInPoints";
    constexpr auto viewportName = "cocos2d::CCEGLViewProtocol::setViewPortInPoints";
#else
    using ScissorView = CCEGLView;
    constexpr auto scissorName = "cocos2d::CCEGLView::setScissorInPoints";
    constexpr auto viewportName = "cocos2d::CCEGLView::setViewPortInPoints";
#endif

    static bool queued = false;
    static Hook* sceneHook = nullptr;
    static Hook* gameHook = nullptr;
    static Hook* scissorHook = nullptr;
    static Hook* viewportHook = nullptr;
    static Capture sceneCapture;
    static Capture worldCapture;
    static Capture hudCapture;
    static Capture gameCapture;
    static std::unordered_map<CCNode*, Capture> nodeCaptures;
    static std::optional<std::array<GLsizei, 2>> captureSize;
    static Program copyProgram;
    static bool copyFailed = false;
    static bool ssaaFailed = false;
    static bool fsrFailed = false;
    static Capture const* drawing = nullptr;
    static float worldScale = 1.f;
    static Upscaler upscaler = Upscaler::Bilinear;
    static float fsrStrength = 1.f;
    static std::optional<Active> active;
    static GLint maxTexture = 0;
    static std::array<GLint, 2> maxViewport = {};
    static bool clampLogged = false;

    // Chain
    struct Pass {
        Program const* program;
        size_t index;
        uint32_t gen;
        size_t step;
        bool last;
        size_t first;
        float scale;
        GLenum filter;

        Slot const& slot() const {
            return slots[index];
        }

        bool live() const {
            return slot().alive && slot().gen == gen;
        }
    };

    template <class T>
    static bool holds(vfx::Target const& target) {
        return std::holds_alternative<T>(target);
    }

    static auto isGame(bool hud) {
        return [hud](vfx::Target const& target) {
            auto game = std::get_if<vfx::Game>(&target);
            return game && game->hud == hud;
        };
    }

    static std::vector<Pass> chainOf(auto&& match) {
        static std::vector<Slot const*> found;
        static std::vector<std::pair<int, Slot const*>> ranked;
        found.clear();
        ranked.clear();
        for (auto const& slot : slots) {
            if (slot.alive && !slot.suppressed && slot.fade > 0.f &&
                std::ranges::any_of(slot.targets, match))
                found.push_back(&slot);
        }
        auto effective = [&](Slot const* slot) {
            auto priority = slot->priority;
            for (auto other : found) {
                if (other == slot) continue;
                auto const& id = other->owner->getID();
                if (id == slot->after) priority = std::max(priority, other->priority + 1);
                if (id == slot->before) priority = std::min(priority, other->priority - 1);
            }
            return priority;
        };
        for (auto slot : found)
            ranked.emplace_back(effective(slot), slot);
        std::ranges::sort(ranked, {}, [](auto const& entry) {
            return std::pair(entry.first, entry.second->created);
        });
        std::vector<Pass> passes;
        for (auto slot : ranked | std::views::values) {
            auto start = passes.size();
            for (size_t step = 0; step < slot->steps.size(); step++) {
                auto const& program = *slot->programs[step];
                if (!program.name) {
                    passes.resize(start);
                    break;
                }
                passes.push_back({
                    &program,
                    static_cast<size_t>(slot - slots.data()),
                    slot->gen,
                    step,
                    step + 1 == slot->steps.size(),
                    start,
                    slot->passes[step].scale,
                    slot->passes[step].filter,
                });
            }
        }
        return passes;
    }

    static bool anyShown(auto&& match) {
        return std::ranges::any_of(slots, [&](Slot const& slot) {
            return isActive(slot) && std::ranges::any_of(slot.targets, match);
        });
    }

    static bool anyView(std::optional<bool> hud = std::nullopt) {
        return std::ranges::any_of(slots, [&](Slot const& slot) {
            return isActive(slot) && std::ranges::any_of(slot.params, [&](auto const& param) {
                       auto texture = std::get_if<vfx::Texture>(&param.second);
                       auto view = texture ? std::get_if<vfx::GameView>(texture) : nullptr;
                       return view && (!hud || view->hud == *hud);
                   });
        });
    }

    static Capture* captureOf(vfx::Target const& target) {
        if (auto game = std::get_if<vfx::Game>(&target))
            return game->hud ? &gameCapture : &worldCapture;
        if (holds<vfx::Hud>(target)) return &hudCapture;
        if (holds<vfx::Scene>(target)) return &sceneCapture;
        if (auto node = std::get_if<vfx::Node>(&target)) {
            auto entry = nodeCaptures.find(node->node.lock().data());
            return entry == nodeCaptures.end() ? nullptr : &entry->second;
        }
        return nullptr;
    }

    struct Source {
        Slot const* slot;
        Capture* state;
    };

    static std::optional<Source> sourceOf(vfx::FxOutput const& output) {
        if (output.id == 0 || output.id > slots.size()) return std::nullopt;
        auto const& slot = slots[output.id - 1];
        if (!slot.alive || slot.gen != output.gen) return std::nullopt;
        if (!output.target && slot.targets.empty()) return std::nullopt;
        auto state = captureOf(output.target ? *output.target : slot.targets.front());
        if (!state) return std::nullopt;
        return Source{&slot, state};
    }

    static std::set<size_t> wantedOutputs(Capture const& state) {
        std::set<size_t> wanted;
        for (auto const& reader : slots) {
            if (!isActive(reader)) continue;
            for (auto const& sampler : reader.textures | std::views::values) {
                auto source = sampler.output ? sourceOf(*sampler.output) : std::nullopt;
                if (source && source->state == &state && source->slot != &reader)
                    wanted.insert(source->slot - slots.data());
            }
        }
        return wanted;
    }

    // Composite
    static void setDrawState() {
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_CULL_FACE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        ccGLBlendFunc(GL_ONE, GL_ZERO);
        glDisable(GL_BLEND);
    }

    struct Out {
        RenderTarget* target = nullptr;
        Pooled* pooled = nullptr;
        GLenum filter = GL_LINEAR;
    };

    static std::array<GLsizei, 2> passSize(Pass const& pass, GLsizei w, GLsizei h) {
        auto scaled = [&](GLsizei n) {
            return std::max(1, static_cast<GLsizei>(std::ceil(static_cast<float>(n) * pass.scale)));
        };
        return {scaled(w), scaled(h)};
    }

    static void bindOut(GLint unit, Out const& out) {
        ccGLBindTexture2DN(unit, out.target->texture());
        out.target->setFilter(out.filter, unit);
    }

    static void drawPass(
        Pass const& pass, std::vector<Out> const& outs, Out const& source, Out const& input,
        Out const& prev, GLsizei w, GLsizei h, bool transparent, std::array<float, 4> const& screen
    ) {
        static Slot const dead;
        auto live = pass.live();
        auto const& slot = live ? pass.slot() : dead;
        auto program = pass.program->name;
        auto const& builtins = pass.program->builtins;
        ccGLUseProgram(program);
        auto unit = uploadParams(slot, *pass.program, pass.step);
        glUniform1i(builtins.scene, 0);
        if (input.target == source.target) glUniform1i(builtins.input, 0);
        else {
            bindOut(inputUnit, input);
            glUniform1i(builtins.input, inputUnit);
        }
        if (builtins.prev != -1) {
            if (prev.target) bindOut(prevUnit, prev);
            glUniform1i(builtins.prev, prev.target ? prevUnit : clearUnit);
        }
        if (live) {
            for (auto const& [name, step] : slot.passes[pass.step].inputs) {
                auto uniform = pass.program->uniforms.find(name);
                if (uniform == pass.program->uniforms.end()) continue;
                if (unit >= inputUnit) {
                    warnOnce(slot, "no texture unit for", name);
                    glUniform1i(uniform->second.location, clearUnit);
                    continue;
                }
                bindOut(unit, outs[pass.first + step]);
                glUniform1i(uniform->second.location, unit++);
            }
        }
        auto [sw, sh] = source.target->size();
        glUniform2f(builtins.resolution, static_cast<float>(w), static_cast<float>(h));
        glUniform2f(builtins.texel, 1.f / static_cast<float>(w), 1.f / static_cast<float>(h));
        glUniform2f(builtins.sceneTexel, 1.f / static_cast<float>(sw), 1.f / static_cast<float>(sh));
        glUniform1f(builtins.time, slot.time);
        glUniform1f(builtins.delta, slot.delta);
        glUniform1i(builtins.transparent, transparent);
        glUniform1f(builtins.intensity, !live ? 0.f : pass.last ? slot.fade : 1.f);
        glUniform1i(builtins.blend, pass.last ? static_cast<int>(slot.blend) : 0);
        glUniform2f(
            builtins.anchor,
            slot.anchorUv.x * screen[2] + screen[0],
            slot.anchorUv.y * screen[3] + screen[1]
        );
        glUniform1f(builtins.zoom, slot.zoom);
        bindOut(0, source);
        drawQuad();
    }

    static bool copyReady() {
        if (copyProgram.name || copyFailed) return copyProgram.name != 0;
        auto program = compileProgram("vec4 effect(vec4 scene, vec2 uv) {\n    return scene;\n}\n");
        if (!program) log::error("copy program failed: {}", program.unwrapErr());
        copyFailed = !program;
        copyProgram = std::move(program).unwrapOr(Program{});
        return copyProgram.name != 0;
    }

    static Program const& scaleProgram(std::string const& name, bool& failed) {
        if (!failed) {
            auto program = compiled(name);
            if (program) return *program.unwrap();
            log::error("{} program failed: {}", name, program.unwrapErr());
            failed = true;
        }
        return copyProgram;
    }

    static void drawCopy(
        Program const& program, RenderTarget const& source, GLsizei w, GLsizei h, bool transparent
    ) {
        auto const& builtins = program.builtins;
        auto [sw, sh] = source.size();
        ccGLUseProgram(program.name);
        glUniform1i(builtins.scene, 0);
        glUniform1i(builtins.input, 0);
        glUniform2f(builtins.resolution, static_cast<float>(w), static_cast<float>(h));
        glUniform2f(builtins.texel, 1.f / static_cast<float>(w), 1.f / static_cast<float>(h));
        glUniform2f(builtins.sceneTexel, 1.f / static_cast<float>(sw), 1.f / static_cast<float>(sh));
        glUniform1i(builtins.transparent, transparent);
        glUniform1f(builtins.intensity, 1.f);
        glUniform1i(builtins.blend, 0);
        ccGLBindTexture2DN(0, source.texture());
        drawQuad();
    }

    static void resolve(RenderTarget& source, GLsizei w, GLsizei h, bool transparent) {
        auto [sw, sh] = source.size();
        if (sw == w && sh == h) return drawCopy(copyProgram, source, w, h, transparent);
        auto larger = sw >= w && sh >= h;
        auto nearest = !larger && upscaler == Upscaler::Nearest;
        Program const* program = &copyProgram;
        if (larger) program = &scaleProgram("imes.imeslib/ssaa", ssaaFailed);
        else if (upscaler == Upscaler::Fsr) {
            program = &scaleProgram("imes.imeslib/fsr", fsrFailed);
            if (auto strength = program->uniforms.find("strength");
                strength != program->uniforms.end()) {
                ccGLUseProgram(program->name);
                glUniform1f(strength->second.location, fsrStrength);
            }
        }
        ccGLBindTexture2DN(0, source.texture());
        source.setFilter(nearest ? GL_NEAREST : GL_LINEAR, 0);
        drawCopy(*program, source, w, h, transparent);
        if (nearest) source.setFilter(GL_LINEAR, 0);
    }

    // Prev
    static void dropPrevs(Capture& state, auto&& stale) {
        std::erase_if(state.prevs, [&](auto& entry) {
            if (!stale(entry.first, entry.second)) return false;
            for (auto& target : entry.second.targets) {
                if (state.view == target.texture()) state.view = 0;
                target.release();
            }
            return true;
        });
    }

    static void preparePrevs(
        Capture& state, std::vector<Pass> const& chain, GLsizei w, GLsizei h, unsigned now
    ) {
        std::set<PrevKey> used;
        for (auto const& pass : chain) {
            auto key = PrevKey{pass.index, pass.step};
            if (pass.program->builtins.prev == -1 || !pass.live() || !used.insert(key).second)
                continue;
            auto size = passSize(pass, w, h);
            auto& prev = state.prevs[key];
            auto stale = prev.gen != pass.gen || now - prev.frame > 1 || prev.size != size;
            prev.gen = pass.gen;
            prev.frame = now;
            prev.size = size;
            if (!stale) continue;
            for (auto& target : prev.targets) {
                if (!target.resize(size[0], size[1])) break;
                target.bind();
                target.clear({0.f, 0.f, 0.f, 0.f});
            }
        }
        dropPrevs(state, [&](PrevKey const& key, Prev const&) {
            return !used.contains(key);
        });
    }

    // Pool
    static void releaseKept(Capture& state, Kept& kept) {
        if (state.view == kept.target.texture()) state.view = 0;
        kept.target.release();
    }

    static void trimPool(Capture& state, unsigned now) {
        std::erase_if(state.pool, [&](Pooled& entry) {
            if (now - entry.frame <= 1) return false;
            entry.target.release();
            return true;
        });
        std::erase_if(state.kept, [&](auto& entry) {
            if (now - entry.second.frame <= 1) return false;
            releaseKept(state, entry.second);
            return true;
        });
    }

    // Capture
    static GLint scaledBy(float n, float factor) {
        return static_cast<GLint>(std::lround(n * factor));
    }

    static std::array<GLsizei, 2> internalSize(GLsizei w, GLsizei h, float scale) {
        if (!maxTexture) {
            glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexture);
            glGetIntegerv(GL_MAX_VIEWPORT_DIMS, maxViewport.data());
        }
        auto fit = std::min(
            {scale,
             static_cast<float>(std::min(maxTexture, maxViewport[0])) / static_cast<float>(w),
             static_cast<float>(std::min(maxTexture, maxViewport[1])) / static_cast<float>(h)}
        );
        if (fit < scale && !clampLogged) {
            clampLogged = true;
            log::warn("render scale {} exceeds the GPU limits, using {}", scale, fit);
        }
        return {std::max(1, scaledBy(w, fit)), std::max(1, scaledBy(h, fit))};
    }

    static void capture(
        Capture& state, std::vector<Pass> const& chain, Backdrop backdrop, std::optional<Rect> area,
        auto&& visit, bool keep = false, float scale = 1.f
    ) {
        if (reloading) return visit();
        keep = keep && copyReady();
        if (scale != 1.f && !copyReady()) scale = 1.f;
        if (state.capturing) return visit();
        if (chain.empty() && !keep && scale == 1.f) {
            if (!state.pool.empty() || !state.kept.empty())
                trimPool(state, CCDirector::get()->getTotalFrames());
            return visit();
        }

        GlGuard guard;
        GLint stencilRef = 0;
        auto framebuffer = guard.framebuffer();
        auto const& vp = guard.viewport();
        auto const& scissor = guard.scissor();
        auto const& clear = guard.clearColor();
        auto scissored = guard.enabled(GL_SCISSOR_TEST);
        auto stenciled = guard.enabled(GL_STENCIL_TEST);
        if (stenciled) glGetIntegerv(GL_STENCIL_REF, &stencilRef);
        auto rect = area.value_or(Rect{0, 0, vp[0] + vp[2], vp[1] + vp[3]});
        auto w = rect.w;
        auto h = rect.h;
        std::array<float, 4> screen = {
            static_cast<float>(vp[0] - rect.x) / static_cast<float>(w),
            static_cast<float>(vp[1] - rect.y) / static_cast<float>(h),
            static_cast<float>(vp[2]) / static_cast<float>(w),
            static_cast<float>(vp[3]) / static_cast<float>(h)
        };
        auto internal = scale != 1.f && w > 0 && h > 0;
        auto inner = internal ? internalSize(w, h, scale) : std::array{w, h};
        auto iw = inner[0];
        auto ih = inner[1];
        auto sx = static_cast<float>(iw) / static_cast<float>(w);
        auto sy = static_cast<float>(ih) / static_cast<float>(h);
        std::array<GLint, 4> view = {
            scaledBy(vp[0] - rect.x, sx),
            scaledBy(vp[1] - rect.y, sy),
            scaledBy(vp[2], sx),
            scaledBy(vp[3], sy)
        };

        auto ready = state.target.resize(iw, ih, true);
        if (ready) {
            state.target.bind();
            state.target.clear(
                backdrop == Backdrop::Caller ?
                    ccColor4F{clear[0], clear[1], clear[2], clear[3]} :
                    ccColor4F{0.f, 0.f, 0.f, backdrop == Backdrop::Black ? 1.f : 0.f},
                stencilRef
            );
        }
        guard.restore();
        if (!ready) {
            state.view = 0;
            return visit();
        }

        state.target.bind();
        glViewport(view[0], view[1], view[2], view[3]);
        if (area || internal) glDisable(GL_SCISSOR_TEST);
        auto outerSize = std::exchange(captureSize, std::array{iw, ih});
        auto outer = active.value_or(Active{0, {}, {0, 0}, {1.f, 1.f}});
        auto outerActive = std::exchange(
            active,
            Active{
                state.target.framebuffer(),
                view,
                {scaledBy(outer.offset[0] + rect.x, sx), scaledBy(outer.offset[1] + rect.y, sy)},
                {outer.scale[0] * sx, outer.scale[1] * sy},
            }
        );
        state.capturing = true;
        visit();
        state.capturing = false;
        drawing = &state;
        captureSize = outerSize;
        active = outerActive;

        auto now = CCDirector::get()->getTotalFrames();
        auto transparent = backdrop == Backdrop::Transparent;
        auto toCaller = [&] {
            glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
            glViewport(rect.x, rect.y, w, h);
            if (scissored) {
                glEnable(GL_SCISSOR_TEST);
                glScissor(scissor[0], scissor[1], scissor[2], scissor[3]);
            }
            if (stenciled) glEnable(GL_STENCIL_TEST);
            if (transparent) {
                glEnable(GL_BLEND);
                ccGLBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            }
        };
        auto publish = [&](RenderTarget& target) {
            toCaller();
            resolve(target, w, h, transparent);
            drawing = nullptr;
            if (!keep) return;
            state.view = target.texture();
            state.viewFrame = now;
        };
        if (chain.empty()) {
            setDrawState();
            trimPool(state, now);
            if (!keep) return publish(state.target);
            if (!state.output.resize(iw, ih)) {
                keep = false;
                state.view = 0;
                return publish(state.target);
            }
            state.output.bind();
            drawCopy(copyProgram, state.target, iw, ih, transparent);
            return publish(state.output);
        }

        preparePrevs(state, chain, iw, ih, now);
        trimPool(state, now);
        for (auto& entry : state.pool)
            entry.busy = false;
        auto routed = (keep || internal) && state.output.resize(iw, ih);
        keep = keep && routed;
        if (!keep) state.view = 0;
        auto prevOf = [&](Pass const& pass) -> Prev* {
            auto entry = state.prevs.find({pass.index, pass.step});
            if (entry == state.prevs.end()) return nullptr;
            auto& targets = entry->second.targets;
            return targets[0].texture() && targets[1].texture() ? &entry->second : nullptr;
        };
        auto prevOut = [&](Pass const& pass, unsigned frame) {
            auto prev = prevOf(pass);
            return prev ? Out{&prev->targets[frame % 2], nullptr, pass.filter} : Out{};
        };

        static std::vector<size_t> lastRead;
        static std::vector<Out> outs;
        auto count = chain.size();
        lastRead.assign(count, 0);
        outs.assign(count, Out{});
        for (size_t i = 0; i < count; i++) {
            auto const& pass = chain[i];
            if (i > 0) lastRead[i - 1] = i;
            if (pass.first > 0) lastRead[pass.first - 1] = i;
            if (!pass.live()) continue;
            for (auto const& input : pass.slot().passes[pass.step].inputs)
                lastRead[pass.first + input.second] = i;
        }
        Out base{&state.target};
        auto before = [&](size_t index) -> Out const& {
            return index > 0 ? outs[index - 1] : base;
        };
        auto pick = [&](std::array<GLsizei, 2> size) -> Pooled* {
            auto free = std::ranges::find_if(state.pool, [&](Pooled const& entry) {
                return !entry.busy && entry.w == size[0] && entry.h == size[1];
            });
            auto entry = free == state.pool.end() ?
                &state.pool.emplace_back(Pooled{.w = size[0], .h = size[1]}) :
                &*free;
            entry->frame = now;
            if (!entry->target.resize(size[0], size[1])) return nullptr;
            entry->busy = true;
            return entry;
        };

        auto wanted = wantedOutputs(state);
        auto isKept = [&](Pass const& pass) {
            return pass.last && pass.live() && wanted.contains(pass.index);
        };
        auto keptDest = [&](Pass const& pass, std::array<GLsizei, 2> size) {
            auto& target = state.kept[pass.index].target;
            return target.resize(size[0], size[1]) ? Out{&target, nullptr, pass.filter} : Out{};
        };
        auto recordKept = [&](Pass const& pass, Out const& dest) {
            auto& entry = state.kept[pass.index];
            if (dest.target == &entry.target) entry.prevStep = std::nullopt;
            else {
                entry.prevStep = pass.step;
                entry.target.release();
            }
            entry.gen = pass.gen;
            entry.frame = now;
        };

        setDrawState();
        auto tail = count - 1;
        for (size_t i = 0; i < tail; i++) {
            auto const& pass = chain[i];
            auto size = passSize(pass, iw, ih);
            auto dest = prevOut(pass, now);
            if (!dest.target && isKept(pass)) dest = keptDest(pass, size);
            if (!dest.target) {
                auto pooled = pick(size);
                if (!pooled) {
                    tail = i;
                    break;
                }
                dest = {&pooled->target, pooled, pass.filter};
            }
            dest.target->bind();
            drawPass(
                pass,
                outs,
                before(i),
                before(pass.first),
                prevOut(pass, now + 1),
                size[0],
                size[1],
                transparent,
                screen
            );
            if (isKept(pass) && !dest.pooled) recordKept(pass, dest);
            outs[i] = dest;
            for (size_t k = 0; k <= i; k++) {
                if (lastRead[k] == i && outs[k].pooled) outs[k].pooled->busy = false;
            }
        }
        auto const& last = chain[tail];
        auto drawLast = [&](GLsizei lastW, GLsizei lastH) {
            drawPass(
                last,
                outs,
                before(tail),
                before(last.first),
                prevOut(last, now + 1),
                lastW,
                lastH,
                transparent,
                screen
            );
        };
        auto dest = prevOut(last, now);
        if (!dest.target && isKept(last) && copyReady()) dest = keptDest(last, {iw, ih});
        if (dest.target) {
            dest.target->bind();
            drawLast(iw, ih);
            if (isKept(last)) recordKept(last, dest);
            if (copyReady()) return publish(*dest.target);
        }
        if (routed) {
            state.output.bind();
            drawLast(iw, ih);
            return publish(state.output);
        }
        toCaller();
        drawLast(w, h);
        drawing = nullptr;
    }

    // Node
    static std::optional<Rect> nodeRect(CCNode* node, float padding) {
        std::array<GLint, 4> vp = {};
        glGetIntegerv(GL_VIEWPORT, vp.data());
        kmMat4 projection;
        kmMat4 modelview;
        kmMat4 mvp;
        kmGLGetMatrix(KM_GL_PROJECTION, &projection);
        kmGLPushMatrix();
        node->transform();
        kmGLGetMatrix(KM_GL_MODELVIEW, &modelview);
        kmGLPopMatrix();
        kmMat4Multiply(&mvp, &projection, &modelview);

        auto size = node->getContentSize();
        auto pad = padding * static_cast<float>(vp[2]) / CCDirector::get()->getWinSize().width;
        constexpr auto inf = std::numeric_limits<float>::infinity();
        std::array<float, 4> box = {inf, inf, -inf, -inf};
        for (auto point :
             {CCPoint(0.f, 0.f), CCPoint(size.width, 0.f), CCPoint(0.f, size.height), CCPoint(size)}) {
            kmVec3 local = {point.x, point.y, 0.f};
            kmVec3 clip;
            kmVec3TransformCoord(&clip, &local, &mvp);
            auto px = static_cast<float>(vp[0]) + (clip.x + 1.f) * 0.5f * static_cast<float>(vp[2]);
            auto py = static_cast<float>(vp[1]) + (clip.y + 1.f) * 0.5f * static_cast<float>(vp[3]);
            box = {
                std::min(box[0], px), std::min(box[1], py), std::max(box[2], px), std::max(box[3], py)
            };
        }
        auto x0 = static_cast<GLint>(std::floor(box[0] - pad));
        auto y0 = static_cast<GLint>(std::floor(box[1] - pad));
        auto x1 = static_cast<GLint>(std::ceil(box[2] + pad));
        auto y1 = static_cast<GLint>(std::ceil(box[3] + pad));
        if (x1 <= x0 || y1 <= y0) return std::nullopt;

        auto limit = captureSize.value_or(std::array{vp[0] + vp[2], vp[1] + vp[3]});
        x0 = std::max({x0, vp[0], 0});
        y0 = std::max({y0, vp[1], 0});
        x1 = std::min(x1, limit[0]);
        y1 = std::min(y1, limit[1]);
        return Rect{x0, y0, x1 - x0, y1 - y0};
    }

    static void visitNode(CCNode* node, Capture& state, auto&& visit) {
        auto isNode = [node](vfx::Target const& target) {
            auto entry = std::get_if<vfx::Node>(&target);
            return entry && entry->node.lock().data() == node;
        };
        auto chain = chainOf(isNode);
        if (chain.empty()) return visit();
        auto padding = 0.f;
        for (auto const& pass : chain) {
            for (auto const& target : pass.slot().targets) {
                if (isNode(target))
                    padding = std::max(padding, std::get<vfx::Node>(target).padding);
            }
        }
        auto rect = nodeRect(node, padding);
        if (!rect) {
            for (auto const& pass : chain) {
                if (pass.step == 0)
                    warnOnce(pass.slot(), "empty node target", std::string(node->getID()));
            }
            return visit();
        }
        if (rect->w <= 0 || rect->h <= 0) return visit();
        capture(state, chain, Backdrop::Transparent, rect, visit);
    }

    // Refresh
    static void toggle(Hook* hook, bool on) {
        if (!hook) return;
        auto res = on ? hook->enable() : hook->disable();
        if (res.isErr()) log::error("capture hook toggle failed: {}", res.unwrapErr());
    }

    static void releaseState(Capture& state, bool deleteNames) {
        for (auto target : {&state.target, &state.output})
            deleteNames ? target->release() : target->forget();
        for (auto& entry : state.pool)
            deleteNames ? entry.target.release() : entry.target.forget();
        state.pool.clear();
        for (auto& entry : state.kept | std::views::values)
            deleteNames ? entry.target.release() : entry.target.forget();
        state.kept.clear();
        if (deleteNames)
            dropPrevs(state, [](PrevKey const&, Prev const&) {
                return true;
            });
        state.prevs.clear();
        state.view = 0;
    }

    void refreshCapture() {
        if (queued) return;
        queued = true;
        queueInMainThread([] {
            queued = false;
            std::unordered_set<CCNode*> live;
            for (auto const& slot : slots) {
                if (!isActive(slot)) continue;
                for (auto const& target : slot.targets) {
                    auto node = std::get_if<vfx::Node>(&target);
                    if (!node) continue;
                    if (auto locked = node->node.lock()) live.insert(locked.data());
                }
            }
            std::erase_if(nodeCaptures, [&](auto& entry) {
                if (live.contains(entry.first)) return false;
                releaseState(entry.second, true);
                return true;
            });
            for (auto node : live)
                nodeCaptures.try_emplace(node);
            auto hidden = [](PrevKey const& key, Prev const& prev) {
                auto const& slot = slots[key.first];
                return slot.gen != prev.gen || !isActive(slot);
            };
            auto dropKept = [](Capture& state) {
                auto wanted = wantedOutputs(state);
                std::erase_if(state.kept, [&](auto& entry) {
                    auto const& slot = slots[entry.first];
                    auto stale = !wanted.contains(entry.first) || slot.gen != entry.second.gen ||
                        !isActive(slot);
                    if (stale) releaseKept(state, entry.second);
                    return stale;
                });
            };
            for (auto state : {&sceneCapture, &worldCapture, &hudCapture, &gameCapture}) {
                dropPrevs(*state, hidden);
                dropKept(*state);
            }
            for (auto& state : nodeCaptures | std::views::values) {
                dropPrevs(state, hidden);
                dropKept(state);
            }
            toggle(sceneHook, anyShown(holds<vfx::Scene>) || !nodeCaptures.empty());
            toggle(
                gameHook,
                anyShown(holds<vfx::Game>) || anyShown(holds<vfx::Hud>) || anyView() ||
                    worldScale != 1.f
            );
            toggle(scissorHook, !nodeCaptures.empty() || worldScale != 1.f);
            toggle(viewportHook, !nodeCaptures.empty() || worldScale != 1.f);
        });
    }

    void releaseCapture(bool deleteNames) {
        for (auto state : {&sceneCapture, &worldCapture, &hudCapture, &gameCapture})
            releaseState(*state, deleteNames);
        for (auto& state : nodeCaptures | std::views::values)
            releaseState(state, deleteNames);
        if (deleteNames && copyProgram.name) ccGLDeleteProgram(copyProgram.name);
        copyProgram = {};
        copyFailed = ssaaFailed = fsrFailed = false;
        maxTexture = 0;
        maxViewport = {};
    }

    GLuint gameViewTexture(bool hud) {
        auto const& state = hud ? gameCapture : worldCapture;
        auto now = CCDirector::get()->getTotalFrames();
        if (!state.view || now - state.viewFrame > 1 || &state == drawing) return 0;
        return state.view;
    }

    GLuint fxOutputTexture(vfx::FxOutput const& output) {
        auto source = sourceOf(output);
        if (!source) return 0;
        auto index = static_cast<size_t>(source->slot - slots.data());
        auto entry = source->state->kept.find(index);
        auto now = CCDirector::get()->getTotalFrames();
        if (entry == source->state->kept.end() || entry->second.gen != output.gen ||
            now - entry->second.frame > 1)
            return 0;
        auto const& kept = entry->second;
        if (!kept.prevStep) return kept.target.texture();
        auto prev = source->state->prevs.find({index, *kept.prevStep});
        return prev == source->state->prevs.end() ? 0 :
                                                    prev->second.targets[kept.frame % 2].texture();
    }

    static void prepare(auto& self, std::string const& name, Hook*& out, int priority) {
        auto hook = self.getHook(name);
        if (!hook) {
            log::error("capture hook not found: {}", hook.unwrapErr());
            return;
        }
        out = hook.unwrap();
        out->setAutoEnable(false);
        if (auto res = self.setHookPriority(name, priority); !res)
            log::error("capture hook priority failed: {}", res.unwrapErr());
    }
} // namespace imeslib

// Hooks
class $modify(CaptureNode, CCNode) {
    static void onModify(auto& self) {
        imeslib::prepare(self, "cocos2d::CCNode::visit", imeslib::sceneHook, Priority::VeryLatePost);
    }

    void visit() {
        if (!isVisible()) return CCNode::visit();
        if (auto node = imeslib::nodeCaptures.find(this); node != imeslib::nodeCaptures.end()) {
            return imeslib::visitNode(this, node->second, [this] {
                CCNode::visit();
            });
        }
        if (static_cast<CCNode*>(this) != CCDirector::get()->getRunningScene())
            return CCNode::visit();
        imeslib::capture(
            imeslib::sceneCapture,
            imeslib::chainOf(imeslib::holds<imeslib::vfx::Scene>),
            imeslib::Backdrop::Caller,
            std::nullopt,
            [this] {
                CCNode::visit();
            }
        );
    }
};

class $modify(CaptureGame, GJBaseGameLayer) {
    static void onModify(auto& self) {
        imeslib::prepare(self, "GJBaseGameLayer::visit", imeslib::gameHook, Priority::VeryLatePost);
    }

    void visit() {
        if (!isVisible()) return GJBaseGameLayer::visit();
        auto noHud = imeslib::chainOf(imeslib::isGame(false));
        auto hudOnly = imeslib::chainOf(imeslib::holds<imeslib::vfx::Hud>);
        auto keepWorld = imeslib::anyView(false);
        auto keepGame = imeslib::anyView(true);
        imeslib::capture(
            imeslib::gameCapture,
            imeslib::chainOf(imeslib::isGame(true)),
            imeslib::Backdrop::Black,
            std::nullopt,
            [&] {
                if (noHud.empty() && hudOnly.empty() && !keepWorld && imeslib::worldScale == 1.f)
                    return GJBaseGameLayer::visit();
                sortAllChildren();
                std::vector<Ref<CCNode>> hud;
                for (auto child : getChildrenExt()) {
                    if (child->getZOrder() > 2 && child->isVisible()) hud.emplace_back(child);
                }
                for (auto& child : hud)
                    child->setVisible(false);
                imeslib::capture(
                    imeslib::worldCapture,
                    noHud,
                    imeslib::Backdrop::Black,
                    std::nullopt,
                    [this] {
                        GJBaseGameLayer::visit();
                    },
                    keepWorld,
                    imeslib::worldScale
                );
                for (auto& child : hud)
                    child->setVisible(true);
                imeslib::capture(
                    imeslib::hudCapture, hudOnly, imeslib::Backdrop::Transparent, std::nullopt, [&] {
                        kmGLPushMatrix();
                        transform();
                        for (auto& child : hud)
                            child->visit();
                        kmGLPopMatrix();
                    }
                );
            },
            keepGame
        );
    }
};

class $modify(ScissorOffset, imeslib::ScissorView) {
    static void onModify(auto& self) {
        imeslib::prepare(self, imeslib::scissorName, imeslib::scissorHook, Priority::FirstPre);
    }

    virtual void setScissorInPoints(float x, float y, float w, float h) {
        imeslib::ScissorView::setScissorInPoints(x, y, w, h);
        if (!imeslib::active) return;
        auto [ox, oy] = imeslib::active->offset;
        auto [sx, sy] = imeslib::active->scale;
        auto scaled = sx != 1.f || sy != 1.f;
        if (!scaled && ox == 0 && oy == 0) return;
        GLint framebuffer = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
        if (static_cast<GLuint>(framebuffer) != imeslib::active->framebuffer) return;
        std::array<GLint, 4> box = {};
        glGetIntegerv(GL_SCISSOR_BOX, box.data());
        if (scaled) {
#ifdef GEODE_IS_MOBILE
            box = {
                imeslib::scaledBy(box[0], sx),
                imeslib::scaledBy(box[1], sy),
                imeslib::scaledBy(box[2], sx),
                imeslib::scaledBy(box[3], sy)
            };
#else
            auto origin = getViewPortRect().origin;
            box[0] -= imeslib::scaledBy(origin.x, 1.f - sx);
            box[1] -= imeslib::scaledBy(origin.y, 1.f - sy);
#endif
        }
        glScissor(box[0] - ox, box[1] - oy, box[2], box[3]);
    }
};

class $modify(ViewportRescale, imeslib::ScissorView) {
    static void onModify(auto& self) {
        imeslib::prepare(self, imeslib::viewportName, imeslib::viewportHook, Priority::VeryLatePost);
    }

    virtual void setViewPortInPoints(float x, float y, float w, float h) {
        imeslib::ScissorView::setViewPortInPoints(x, y, w, h);
        if (!imeslib::active) return;
        GLint framebuffer = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
        if (static_cast<GLuint>(framebuffer) != imeslib::active->framebuffer) return;
        auto const& view = imeslib::active->viewport;
        auto size = CCDirector::get()->getWinSize();
        glViewport(
            view[0] + imeslib::scaledBy(x / size.width, view[2]),
            view[1] + imeslib::scaledBy(y / size.height, view[3]),
            imeslib::scaledBy(w / size.width, view[2]),
            imeslib::scaledBy(h / size.height, view[3])
        );
    }
};

// Startup
$on_mod(Loaded) {
    auto apply = [](double value) {
        imeslib::worldScale = static_cast<float>(value);
        imeslib::refreshCapture();
    };
    apply(Mod::get()->getSettingValue<double>("render-scale"));
    listenForSettingChanges<double>("render-scale", apply);
    auto pick = [](std::string const& value) {
        imeslib::upscaler = value == "Nearest" ? imeslib::Upscaler::Nearest :
            value == "FSR 1"                   ? imeslib::Upscaler::Fsr :
                                                 imeslib::Upscaler::Bilinear;
    };
    pick(Mod::get()->getSettingValue<std::string>("upscaler"));
    listenForSettingChanges<std::string>("upscaler", pick);
    auto blend = [](double value) {
        imeslib::fsrStrength = static_cast<float>(value);
    };
    blend(Mod::get()->getSettingValue<double>("fsr-strength"));
    listenForSettingChanges<double>("fsr-strength", blend);
}
