#include "Gl.hpp"
#include "Registry.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCNode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <array>
#include <ranges>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // State
    struct Capture {
        RenderTarget target;
        bool capturing = false;
    };

    enum class Backdrop {
        Caller,
        Black,
        Transparent
    };

    static bool queued = false;
    static Hook* sceneHook = nullptr;
    static Hook* gameHook = nullptr;
    static Capture sceneCapture;
    static Capture worldCapture;
    static Capture hudCapture;
    static Capture gameCapture;
    static std::array<RenderTarget, 2> pings;

    // Chain
    struct Pass {
        Program const* program;
        Slot const* slot;
        size_t step;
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
                auto shader = registry.find(slot->steps[step]);
                if (shader == registry.end() || !shader->second.program.name) {
                    passes.resize(start);
                    break;
                }
                passes.push_back({&shader->second.program, slot, step});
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
        Pass const& pass, GLuint source, GLuint input, GLsizei w, GLsizei h, bool transparent
    ) {
        auto program = pass.program->name;
        auto const& builtins = pass.program->builtins;
        auto last = pass.step + 1 == pass.slot->steps.size();
        ccGLUseProgram(program);
        uploadParams(*pass.slot, *pass.program, pass.step);
        glUniform1i(builtins.scene, 0);
        if (input == source) glUniform1i(builtins.input, 0);
        else {
            ccGLBindTexture2DN(inputUnit, input);
            glUniform1i(builtins.input, inputUnit);
        }
        glUniform2f(builtins.resolution, static_cast<float>(w), static_cast<float>(h));
        glUniform2f(builtins.texel, 1.f / static_cast<float>(w), 1.f / static_cast<float>(h));
        glUniform1f(builtins.time, pass.slot->time);
        glUniform1f(builtins.delta, pass.slot->delta);
        glUniform1i(builtins.transparent, transparent);
        glUniform1f(builtins.intensity, last ? pass.slot->fade : 1.f);
        ccGLBindTexture2DN(0, source);
        drawQuad();
    }

    // Capture
    static void capture(Capture& state, std::vector<Pass> const& chain, Backdrop backdrop, auto&& visit) {
        if (state.capturing || chain.empty()) return visit();

        GlGuard guard;
        GLint framebuffer = 0;
        std::array<GLint, 4> vp = {};
        std::array<GLfloat, 4> clear = {};
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &framebuffer);
        glGetIntegerv(GL_VIEWPORT, vp.data());
        glGetFloatv(GL_COLOR_CLEAR_VALUE, clear.data());
        auto w = vp[0] + vp[2];
        auto h = vp[1] + vp[3];

        bool ready = false;
        {
            GlGuard inner;
            ready = state.target.resize(w, h);
            if (ready) {
                state.target.bind();
                state.target.clear(
                    backdrop == Backdrop::Caller ?
                        ccColor4F{clear[0], clear[1], clear[2], clear[3]} :
                        ccColor4F{0.f, 0.f, 0.f, backdrop == Backdrop::Black ? 1.f : 0.f}
                );
            }
        }
        if (!ready) return visit();

        state.target.bind();
        glViewport(vp[0], vp[1], vp[2], vp[3]);
        state.capturing = true;
        visit();
        state.capturing = false;

        bool pingReady = true;
        {
            GlGuard inner;
            if (chain.size() > 1) pingReady = pings[0].resize(w, h);
            auto passes = chain | std::views::take(chain.size() - 1);
            if (pingReady && std::ranges::any_of(passes, [](Pass const& pass) {
                    return pass.step > 0;
                }))
                pingReady = pings[1].resize(w, h);
        }
        auto count = pingReady ? chain.size() : 1;
        auto transparent = backdrop == Backdrop::Transparent;

        setDrawState();
        std::array<RenderTarget*, 3> targets = {&state.target, &pings[0], &pings[1]};
        auto source = targets[0];
        auto input = source;
        for (auto const& pass : chain | std::views::take(count - 1)) {
            if (pass.step == 0) input = source;
            auto dest = *std::ranges::find_if(targets, [&](auto target) {
                return target != source && target != input;
            });
            dest->bind();
            drawPass(pass, source->texture(), input->texture(), w, h, transparent);
            source = dest;
        }
        if (chain[count - 1].step == 0) input = source;
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glViewport(0, 0, w, h);
        if (transparent) {
            glEnable(GL_BLEND);
            ccGLBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        }
        drawPass(chain[count - 1], source->texture(), input->texture(), w, h, transparent);
    }

    // Refresh
    static void toggle(Hook* hook, bool on) {
        if (!hook) return;
        auto res = on ? hook->enable() : hook->disable();
        if (res.isErr()) log::error("capture hook toggle failed: {}", res.unwrapErr());
    }

    void refreshCapture() {
        if (queued) return;
        queued = true;
        queueInMainThread([] {
            queued = false;
            toggle(sceneHook, anyShown(holds<vfx::Scene>));
            toggle(gameHook, anyShown(holds<vfx::Game>) || anyShown(holds<vfx::Hud>));
        });
    }

    void releaseCapture(bool deleteNames) {
        for (auto target :
             {&sceneCapture.target, &worldCapture.target, &hudCapture.target, &gameCapture.target})
            deleteNames ? target->release() : target->forget();
        for (auto& ping : pings)
            deleteNames ? ping.release() : ping.forget();
    }

    static void prepare(auto& self, std::string const& name, Hook*& out) {
        auto hook = self.getHook(name);
        if (!hook) {
            log::error("capture hook not found: {}", hook.unwrapErr());
            return;
        }
        out = hook.unwrap();
        out->setAutoEnable(false);
        if (auto res = self.setHookPriorityPost(name, Priority::VeryLate); !res)
            log::error("capture hook priority failed: {}", res.unwrapErr());
    }
} // namespace imeslib

// Hooks
class $modify(CaptureNode, CCNode) {
    static void onModify(auto& self) {
        imeslib::prepare(self, "cocos2d::CCNode::visit", imeslib::sceneHook);
    }

    void visit() {
        if (!isVisible()) return CCNode::visit();
        auto running = static_cast<CCNode*>(this) == CCDirector::get()->getRunningScene();
        imeslib::capture(
            imeslib::sceneCapture,
            running ? imeslib::chainOf(imeslib::holds<imeslib::vfx::Scene>) :
                      std::vector<imeslib::Pass>{},
            imeslib::Backdrop::Caller,
            [this] {
                CCNode::visit();
            }
        );
    }
};

class $modify(CaptureGame, GJBaseGameLayer) {
    static void onModify(auto& self) {
        imeslib::prepare(self, "GJBaseGameLayer::visit", imeslib::gameHook);
    }

    void visit() {
        if (!isVisible()) return GJBaseGameLayer::visit();
        auto noHud = imeslib::chainOf(imeslib::isGame(false));
        auto hudOnly = imeslib::chainOf(imeslib::holds<imeslib::vfx::Hud>);
        imeslib::capture(
            imeslib::gameCapture,
            imeslib::chainOf(imeslib::isGame(true)),
            imeslib::Backdrop::Black,
            [&] {
                if (noHud.empty() && hudOnly.empty()) return GJBaseGameLayer::visit();
                sortAllChildren();
                std::vector<Ref<CCNode>> hud;
                for (auto child : getChildrenExt()) {
                    if (child->getZOrder() > 2 && child->isVisible()) hud.emplace_back(child);
                }
                for (auto& child : hud)
                    child->setVisible(false);
                imeslib::capture(imeslib::worldCapture, noHud, imeslib::Backdrop::Black, [this] {
                    GJBaseGameLayer::visit();
                });
                for (auto& child : hud)
                    child->setVisible(true);
                imeslib::capture(imeslib::hudCapture, hudOnly, imeslib::Backdrop::Transparent, [&] {
                    kmGLPushMatrix();
                    transform();
                    for (auto& child : hud)
                        child->visit();
                    kmGLPopMatrix();
                });
            }
        );
    }
};
