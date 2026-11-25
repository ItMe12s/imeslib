#include "Registry.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>

using namespace geode::prelude;

namespace imeslib {
    constexpr float maxDelta = 0.1f;
    static float gameDelta = 0.f;

    static bool inGame(Slot const& slot) {
        auto game = GJBaseGameLayer::get();
        if (slot.targets.empty() || !game) return false;
        return std::ranges::all_of(slot.targets, [&](vfx::Target const& target) {
            auto node = std::get_if<vfx::Node>(&target);
            if (!node) return !std::holds_alternative<vfx::Scene>(target);
            auto locked = node->node.lock();
            return locked && locked->hasAncestor(game);
        });
    }

    class Clock : public CCObject {
    public:
        static Clock* create() {
            auto ret = new Clock();
            ret->autorelease();
            return ret;
        }

        // dt is scaled by time warp, the director delta is not
        void update(float) override {
            auto delta = std::min(CCDirector::get()->getDeltaTime(), maxDelta);
            auto game = std::min(gameDelta, maxDelta);
            gameDelta = 0.f;
            for (auto& slot : slots) {
                if (!slot.alive) continue;
                auto step = slot.paused ? 0.f : inGame(slot) ? game : delta;
                slot.delta = step;
                if (slot.paused) continue;
                slot.time += step;
                stepTweens(slot);
                if (!slot.fadeTween) continue;
                vfx::Value fade = slot.fade;
                auto done = stepTween(*slot.fadeTween, fade, step);
                slot.fade = std::clamp(std::get<float>(fade), 0.f, 1.f);
                if (!done) continue;
                slot.fadeTween.reset();
                if (slot.fade <= 0.f) refreshCapture();
            }
        }
    };
} // namespace imeslib

class $modify(ClockGame, GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);
        if (this == GJBaseGameLayer::get()) imeslib::gameDelta += dt;
    }
};

$on_mod(Loaded) {
    CCScheduler::get()->scheduleUpdateForTarget(imeslib::Clock::create(), 0, false);
}
