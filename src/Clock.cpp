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
                slot.delta = delta;
                slot.time += delta;
                stepTweens(slot);
            }
        }
    };
} // namespace imeslib

$on_mod(Loaded) {
    CCScheduler::get()->scheduleUpdateForTarget(imeslib::Clock::create(), 0, false);
}
