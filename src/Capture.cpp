#include "Gl.hpp"
#include "Registry.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCNode.hpp>
#include <algorithm>
#include <array>
#include <ranges>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // State
    static Hook* captureHook = nullptr;
    static bool queued = false;
    static bool capturing = false;
    static RenderTarget sceneTarget;
    static RenderTarget pingTarget;

    // Slots
    struct Pass {
        GLuint program;
        float time;
        float delta;
    };

    static std::vector<Pass> sceneChain() {
        std::vector<Slot const*> found;
        for (auto const& slot : slots) {
            if (slot.alive && slot.shown && std::ranges::any_of(slot.targets, [](auto const& t) {
                    return std::holds_alternative<vfx::Scene>(t);
                }))
                found.push_back(&slot);
        }
        std::ranges::sort(found, {}, &Slot::created);
        std::vector<Pass> passes;
        for (auto slot : found) {
            auto shader = registry.find(slot->shader);
            if (shader != registry.end() && shader->second.program)
                passes.push_back({shader->second.program, slot->time, slot->delta});
        }
        return passes;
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

    static void drawPass(Pass const& pass, GLuint source, GLsizei w, GLsizei h) {
        auto program = pass.program;
        ccGLUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "u_scene"), 0);
        glUniform2f(
            glGetUniformLocation(program, "u_resolution"), static_cast<float>(w), static_cast<float>(h)
        );
        glUniform2f(
            glGetUniformLocation(program, "u_texel"),
            1.f / static_cast<float>(w),
            1.f / static_cast<float>(h)
        );
        glUniform1f(glGetUniformLocation(program, "u_time"), pass.time);
        glUniform1f(glGetUniformLocation(program, "u_delta"), pass.delta);
        ccGLBindTexture2DN(0, source);
        drawQuad();
    }

    // Refresh
    void refreshCapture() {
        if (queued) return;
        queued = true;
        queueInMainThread([] {
            queued = false;
            if (!captureHook) return;
            auto res = !sceneChain().empty() ? captureHook->enable() : captureHook->disable();
            if (res.isErr()) log::error("capture hook toggle failed: {}", res.unwrapErr());
        });
    }
} // namespace imeslib

// Hook
class $modify(CaptureNode, CCNode) {
    static void onModify(auto& self) {
        auto hook = self.getHook("cocos2d::CCNode::visit");
        if (!hook) {
            log::error("capture hook not found: {}", hook.unwrapErr());
            return;
        }
        imeslib::captureHook = hook.unwrap();
        imeslib::captureHook->setAutoEnable(false);
        if (auto res = self.setHookPriorityPost("cocos2d::CCNode::visit", Priority::VeryLate); !res)
            log::error("capture hook priority failed: {}", res.unwrapErr());
    }

    void visit() {
        auto chain = imeslib::capturing ||
                static_cast<CCNode*>(this) != CCDirector::get()->getRunningScene() ?
            std::vector<imeslib::Pass>{} :
            imeslib::sceneChain();
        if (chain.empty()) return CCNode::visit();

        imeslib::GlGuard guard;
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
            imeslib::GlGuard inner;
            ready = imeslib::sceneTarget.resize(w, h);
            if (ready) {
                imeslib::sceneTarget.bind();
                imeslib::sceneTarget.clear({clear[0], clear[1], clear[2], clear[3]});
            }
        }
        if (!ready) return CCNode::visit();

        imeslib::sceneTarget.bind();
        glViewport(vp[0], vp[1], vp[2], vp[3]);
        imeslib::capturing = true;
        CCNode::visit();
        imeslib::capturing = false;

        bool pingReady = false;
        if (chain.size() > 1) {
            imeslib::GlGuard inner;
            pingReady = imeslib::pingTarget.resize(w, h);
        }
        auto count = pingReady ? chain.size() : 1;

        imeslib::setDrawState();
        auto source = &imeslib::sceneTarget;
        auto dest = &imeslib::pingTarget;
        for (auto const& pass : chain | std::views::take(count - 1)) {
            dest->bind();
            imeslib::drawPass(pass, source->texture(), w, h);
            std::swap(source, dest);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glViewport(0, 0, w, h);
        imeslib::drawPass(chain[count - 1], source->texture(), w, h);
    }
};
