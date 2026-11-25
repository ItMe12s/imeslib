#include "render/Capture.hpp"

#include "fx/Params.hpp"
#include "fx/Registry.hpp"
#include "render/Gl.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCNode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <ranges>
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

    struct Capture {
        RenderTarget target;
        std::array<RenderTarget, 2> pings;
        std::unordered_map<size_t, Prev> prevs;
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

    enum class Backdrop {
        Caller,
        Black,
        Transparent
    };

#ifdef GEODE_IS_MOBILE
    using ScissorView = CCEGLViewProtocol;
    constexpr auto scissorName = "cocos2d::CCEGLViewProtocol::setScissorInPoints";
#else
    using ScissorView = CCEGLView;
    constexpr auto scissorName = "cocos2d::CCEGLView::setScissorInPoints";
#endif

    static bool queued = false;
    static Hook* sceneHook = nullptr;
    static Hook* gameHook = nullptr;
    static Hook* scissorHook = nullptr;
    static Capture sceneCapture;
    static Capture worldCapture;
    static Capture hudCapture;
    static Capture gameCapture;
    static std::unordered_map<CCNode*, Capture> nodeCaptures;
    static std::array<GLint, 2> scissorOffset = {};
    static std::optional<std::array<GLsizei, 2>> captureSize;
    static Program copyProgram;
    static bool copyFailed = false;
    static Capture const* drawing = nullptr;

    // Chain
    struct Pass {
        Program const* program;
        size_t index;
        uint32_t gen;
        size_t step;
        bool last;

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
        std::vector<Slot const*> found;
        for (auto const& slot : slots) {
            if (slot.alive && slot.fade > 0.f && std::ranges::any_of(slot.targets, match))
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
        std::vector<std::pair<int, Slot const*>> ranked;
        for (auto slot : found)
            ranked.emplace_back(effective(slot), slot);
        std::ranges::sort(ranked, {}, [](auto const& entry) {
            return std::pair(entry.first, entry.second->created);
        });
        std::vector<Pass> passes;
        for (auto slot : ranked | std::views::values) {
            auto start = passes.size();
            for (size_t step = 0; step < slot->steps.size(); step++) {
                auto const& program = registry.at(slot->steps[step]).program;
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
                });
            }
        }
        return passes;
    }

    static bool anyShown(auto&& match) {
        return std::ranges::any_of(slots, [&](Slot const& slot) {
            return slot.alive && (slot.shown || slot.fade > 0.f) &&
                std::ranges::any_of(slot.targets, match);
        });
    }

    static bool anyView(bool hud) {
        return std::ranges::any_of(slots, [&](Slot const& slot) {
            return slot.alive && (slot.shown || slot.fade > 0.f) &&
                std::ranges::any_of(slot.params, [&](auto const& param) {
                       auto texture = std::get_if<vfx::Texture>(&param.second);
                       auto view = texture ? std::get_if<vfx::GameView>(texture) : nullptr;
                       return view && view->hud == hud;
                   });
        });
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

    static void drawPass(
        Pass const& pass, GLuint source, GLuint input, GLuint prev, GLsizei w, GLsizei h,
        bool transparent
    ) {
        static Slot const dead;
        auto live = pass.live();
        auto const& slot = live ? pass.slot() : dead;
        auto program = pass.program->name;
        auto const& builtins = pass.program->builtins;
        ccGLUseProgram(program);
        uploadParams(slot, *pass.program, pass.step);
        glUniform1i(builtins.scene, 0);
        if (input == source) glUniform1i(builtins.input, 0);
        else {
            ccGLBindTexture2DN(inputUnit, input);
            glUniform1i(builtins.input, inputUnit);
        }
        if (builtins.prev != -1) {
            if (prev) ccGLBindTexture2DN(prevUnit, prev);
            glUniform1i(builtins.prev, prev ? prevUnit : clearUnit);
        }
        glUniform2f(builtins.resolution, static_cast<float>(w), static_cast<float>(h));
        glUniform2f(builtins.texel, 1.f / static_cast<float>(w), 1.f / static_cast<float>(h));
        glUniform1f(builtins.time, slot.time);
        glUniform1f(builtins.delta, slot.delta);
        glUniform1i(builtins.transparent, transparent);
        glUniform1f(builtins.intensity, !live ? 0.f : pass.last ? slot.fade : 1.f);
        ccGLBindTexture2DN(0, source);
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

    static void drawCopy(GLuint texture, bool transparent) {
        auto const& builtins = copyProgram.builtins;
        ccGLUseProgram(copyProgram.name);
        glUniform1i(builtins.scene, 0);
        glUniform1i(builtins.input, 0);
        glUniform1i(builtins.transparent, transparent);
        glUniform1f(builtins.intensity, 1.f);
        ccGLBindTexture2DN(0, texture);
        drawQuad();
    }

    // Prev
    static void dropPrevs(Capture& state, auto&& stale) {
        std::erase_if(state.prevs, [&](auto& entry) {
            if (!stale(entry.first, entry.second)) return false;
            for (auto& target : entry.second.targets)
                target.release();
            return true;
        });
    }

    static void preparePrevs(
        Capture& state, std::vector<Pass> const& chain, GLsizei w, GLsizei h, unsigned now
    ) {
        std::unordered_set<size_t> used;
        for (auto const& pass : chain) {
            if (pass.program->builtins.prev == -1 || !pass.live() || !used.insert(pass.index).second)
                continue;
            auto& prev = state.prevs[pass.index];
            auto stale =
                prev.gen != pass.gen || now - prev.frame > 1 || prev.size != std::array{w, h};
            prev.gen = pass.gen;
            prev.frame = now;
            prev.size = {w, h};
            if (!stale) continue;
            for (auto& target : prev.targets) {
                if (!target.resize(w, h)) break;
                target.bind();
                target.clear({0.f, 0.f, 0.f, 0.f});
            }
        }
        dropPrevs(state, [&](size_t index, Prev const&) {
            return !used.contains(index);
        });
    }

    // Capture
    static void capture(
        Capture& state, std::vector<Pass> const& chain, Backdrop backdrop, std::optional<Rect> area,
        auto&& visit, bool keep = false
    ) {
        keep = keep && copyReady();
        if (state.capturing || (chain.empty() && !keep)) return visit();

        GlGuard guard;
        GLint framebuffer = 0;
        GLint stencilRef = 0;
        std::array<GLint, 4> vp = {};
        std::array<GLint, 4> scissor = {};
        std::array<GLfloat, 4> clear = {};
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
        glGetIntegerv(GL_VIEWPORT, vp.data());
        glGetIntegerv(GL_SCISSOR_BOX, scissor.data());
        glGetFloatv(GL_COLOR_CLEAR_VALUE, clear.data());
        auto scissored = glIsEnabled(GL_SCISSOR_TEST);
        auto stenciled = glIsEnabled(GL_STENCIL_TEST);
        if (stenciled) glGetIntegerv(GL_STENCIL_REF, &stencilRef);
        auto rect = area.value_or(Rect{0, 0, vp[0] + vp[2], vp[1] + vp[3]});
        auto w = rect.w;
        auto h = rect.h;

        bool ready = false;
        {
            GlGuard inner;
            ready = state.target.resize(w, h);
            if (ready) {
                state.target.bind();
                state.target.clear(
                    backdrop == Backdrop::Caller ?
                        ccColor4F{clear[0], clear[1], clear[2], clear[3]} :
                        ccColor4F{0.f, 0.f, 0.f, backdrop == Backdrop::Black ? 1.f : 0.f},
                    stencilRef
                );
            }
        }
        if (!ready) {
            state.view = 0;
            return visit();
        }

        state.target.bind();
        glViewport(vp[0] - rect.x, vp[1] - rect.y, vp[2], vp[3]);
        if (area) glDisable(GL_SCISSOR_TEST);
        auto outerSize = std::exchange(captureSize, std::array{w, h});
        scissorOffset[0] += rect.x;
        scissorOffset[1] += rect.y;
        state.capturing = true;
        visit();
        state.capturing = false;
        drawing = &state;
        scissorOffset[0] -= rect.x;
        scissorOffset[1] -= rect.y;
        captureSize = outerSize;

        auto now = CCDirector::get()->getTotalFrames();
        auto transparent = backdrop == Backdrop::Transparent;
        auto toCaller = [&] {
            glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
            glViewport(rect.x, rect.y, w, h);
            if (area) {
                if (scissored) {
                    glEnable(GL_SCISSOR_TEST);
                    glScissor(scissor[0], scissor[1], scissor[2], scissor[3]);
                }
                if (stenciled) glEnable(GL_STENCIL_TEST);
            }
            if (transparent) {
                glEnable(GL_BLEND);
                ccGLBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
            }
        };
        auto publish = [&](RenderTarget const& target) {
            toCaller();
            drawCopy(target.texture(), transparent);
            drawing = nullptr;
            if (!keep) return;
            state.view = target.texture();
            state.viewFrame = now;
        };
        if (chain.empty()) {
            setDrawState();
            return publish(state.target);
        }

        bool pingReady = true;
        {
            GlGuard inner;
            if (chain.size() > 1) pingReady = state.pings[0].resize(w, h);
            auto passes = chain | std::views::take(chain.size() - 1);
            if (pingReady && std::ranges::any_of(passes, [](Pass const& pass) {
                    return pass.step > 0;
                }))
                pingReady = state.pings[1].resize(w, h);
            preparePrevs(state, chain, w, h, now);
            if (keep) keep = state.output.resize(w, h);
        }
        if (!keep) state.view = 0;
        auto count = pingReady ? chain.size() : 1;
        auto prevOf = [&](Pass const& pass) -> Prev* {
            auto entry = state.prevs.find(pass.index);
            if (entry == state.prevs.end()) return nullptr;
            auto& targets = entry->second.targets;
            return targets[0].texture() && targets[1].texture() ? &entry->second : nullptr;
        };
        auto prevRead = [&](Pass const& pass) {
            auto prev = prevOf(pass);
            return prev ? prev->targets[(now + 1) % 2].texture() : 0;
        };
        auto prevWrite = [&](Pass const& pass) -> RenderTarget* {
            auto prev = pass.last ? prevOf(pass) : nullptr;
            return prev ? &prev->targets[now % 2] : nullptr;
        };

        setDrawState();
        std::array<RenderTarget*, 3> targets = {&state.target, &state.pings[0], &state.pings[1]};
        auto source = targets[0];
        auto input = source;
        for (auto const& pass : chain | std::views::take(count - 1)) {
            if (pass.step == 0) input = source;
            auto dest = prevWrite(pass);
            if (!dest) {
                dest = *std::ranges::find_if(targets, [&](auto target) {
                    return target != source && target != input;
                });
            }
            dest->bind();
            drawPass(pass, source->texture(), input->texture(), prevRead(pass), w, h, transparent);
            source = dest;
        }
        auto const& last = chain[count - 1];
        if (last.step == 0) input = source;
        if (auto dest = prevWrite(last)) {
            dest->bind();
            drawPass(last, source->texture(), input->texture(), prevRead(last), w, h, transparent);
            if (copyReady()) return publish(*dest);
        }
        if (keep) {
            state.output.bind();
            drawPass(last, source->texture(), input->texture(), prevRead(last), w, h, transparent);
            return publish(state.output);
        }
        toCaller();
        drawPass(last, source->texture(), input->texture(), prevRead(last), w, h, transparent);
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
        for (auto target : {&state.target, &state.pings[0], &state.pings[1], &state.output})
            deleteNames ? target->release() : target->forget();
        if (deleteNames)
            dropPrevs(state, [](size_t, Prev const&) {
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
                if (!slot.alive || !(slot.shown || slot.fade > 0.f)) continue;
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
            auto hidden = [](size_t index, Prev const& prev) {
                if (index >= slots.size()) return true;
                auto const& slot = slots[index];
                return !slot.alive || slot.gen != prev.gen || !(slot.shown || slot.fade > 0.f);
            };
            for (auto state : {&sceneCapture, &worldCapture, &hudCapture, &gameCapture})
                dropPrevs(*state, hidden);
            for (auto& state : nodeCaptures | std::views::values)
                dropPrevs(state, hidden);
            toggle(sceneHook, anyShown(holds<vfx::Scene>) || !nodeCaptures.empty());
            toggle(
                gameHook,
                anyShown(holds<vfx::Game>) || anyShown(holds<vfx::Hud>) || anyView(false) ||
                    anyView(true)
            );
            toggle(scissorHook, !nodeCaptures.empty());
        });
    }

    void releaseCapture(bool deleteNames) {
        for (auto state : {&sceneCapture, &worldCapture, &hudCapture, &gameCapture})
            releaseState(*state, deleteNames);
        for (auto& state : nodeCaptures | std::views::values)
            releaseState(state, deleteNames);
        if (deleteNames && copyProgram.name) ccGLDeleteProgram(copyProgram.name);
        copyProgram = {};
        copyFailed = false;
    }

    GLuint gameViewTexture(bool hud) {
        auto const& state = hud ? gameCapture : worldCapture;
        auto now = CCDirector::get()->getTotalFrames();
        if (!state.view || now - state.viewFrame > 1 || &state == drawing) return 0;
        return state.view;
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
        auto running = static_cast<CCNode*>(this) == CCDirector::get()->getRunningScene();
        imeslib::capture(
            imeslib::sceneCapture,
            running ? imeslib::chainOf(imeslib::holds<imeslib::vfx::Scene>) :
                      std::vector<imeslib::Pass>{},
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
                if (noHud.empty() && hudOnly.empty() && !keepWorld) return GJBaseGameLayer::visit();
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
                    keepWorld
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
        auto [ox, oy] = imeslib::scissorOffset;
        if (ox == 0 && oy == 0) return;
        std::array<GLint, 4> box = {};
        glGetIntegerv(GL_SCISSOR_BOX, box.data());
        glScissor(box[0] - ox, box[1] - oy, box[2], box[3]);
    }
};
