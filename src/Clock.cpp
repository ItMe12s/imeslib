#include "Registry.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>

using namespace geode::prelude;

namespace imeslib {
    constexpr float maxDelta = 0.1f;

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
            for (auto& slot : slots) {
                if (!slot.alive) continue;
                slot.delta = slot.paused ? 0.f : delta;
                if (slot.paused) continue;
                slot.time += delta;
                stepTweens(slot);
                if (!slot.fadeTween) continue;
                vfx::Value fade = slot.fade;
                auto done = stepTween(*slot.fadeTween, fade, delta);
                slot.fade = std::clamp(std::get<float>(fade), 0.f, 1.f);
                if (!done) continue;
                slot.fadeTween.reset();
                if (slot.fade <= 0.f) refreshCapture();
            }
        }
    };
} // namespace imeslib

$on_mod(Loaded) {
    CCScheduler::get()->scheduleUpdateForTarget(imeslib::Clock::create(), 0, false);
}
