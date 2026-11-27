#include "render/Capture.hpp"
#include "render/CaptureState.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCNode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <array>
#include <string>
#include <vector>

#ifdef GEODE_IS_MOBILE
    #include <Geode/modify/CCEGLViewProtocol.hpp>
#else
    #include <Geode/modify/CCEGLView.hpp>
#endif

using namespace geode::prelude;

namespace imeslib {

    // Platform
#ifdef GEODE_IS_MOBILE
    using ScissorView = CCEGLViewProtocol;
    constexpr auto scissorName = "cocos2d::CCEGLViewProtocol::setScissorInPoints";
    constexpr auto viewportName = "cocos2d::CCEGLViewProtocol::setViewPortInPoints";
#else
    using ScissorView = CCEGLView;
    constexpr auto scissorName = "cocos2d::CCEGLView::setScissorInPoints";
    constexpr auto viewportName = "cocos2d::CCEGLView::setViewPortInPoints";
#endif

    // Hook setup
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
        if (!imeslib::nodeCaptures.empty()) {
            if (auto node = imeslib::nodeCaptures.find(this); node != imeslib::nodeCaptures.end()) {
                return imeslib::visitNode(this, node->second, [this] {
                    CCNode::visit();
                });
            }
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
