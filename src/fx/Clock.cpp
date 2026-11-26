#include "fx/Material.hpp"
#include "fx/Registry.hpp"
#include "fx/Tween.hpp"
#include "render/Capture.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <vector>

using namespace geode::prelude;

namespace imeslib {
    constexpr float maxDelta = 0.1f;
    static float gameDelta = 0.f;
    // compared only, a WeakRef would keep the layer and its get() alive into the next scene
    static GJBaseGameLayer* seenGame = nullptr;

    static WeakRef<CCNode> const* nodeOf(vfx::Target const& target) {
        if (auto node = std::get_if<vfx::Node>(&target)) return &node->node;
        if (auto material = std::get_if<vfx::Material>(&target)) return &material->node;
        return nullptr;
    }

    static bool inGame(Slot const& slot) {
        auto game = GJBaseGameLayer::get();
        if (slot.targets.empty() || !game) return false;
        return std::ranges::all_of(slot.targets, [&](vfx::Target const& target) {
            auto node = nodeOf(target);
            if (!node) return !std::holds_alternative<vfx::Scene>(target);
            auto locked = node->lock();
            return locked && locked->hasAncestor(game);
        });
    }

    static void reapTargets() {
        auto layer = GJBaseGameLayer::get();
        auto gameDied = seenGame && seenGame != layer;
        seenGame = layer;
        auto lost = false;
        std::vector<vfx::Fx> orphans;
        for (size_t i = 0; i < slots.size(); i++) {
            auto& slot = slots[i];
            if (!slot.alive) continue;
            auto count = slot.targets.size();
            std::erase_if(slot.targets, [&](vfx::Target const& target) {
                auto node = nodeOf(target);
                if (!node)
                    return gameDied && !slot.persist && !std::holds_alternative<vfx::Scene>(target);
                return !node->lock();
            });
            if (slot.targets.size() == count) continue;
            lost = true;
            if (slot.targets.empty() && !slot.persist)
                orphans.push_back({static_cast<uint32_t>(i + 1), slot.gen});
        }
        if (lost) refreshCapture();
        for (auto fx : orphans)
            destroyFx(fx);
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
            reapTargets();
            auto delta = std::min(CCDirector::get()->getDeltaTime(), maxDelta);
            auto game = std::min(gameDelta, maxDelta);
            gameDelta = 0.f;
            std::vector<vfx::Fx> expired;
            for (auto& slot : slots) {
                if (!slot.alive) continue;
                auto frozen = slot.paused || slot.suppressed;
                auto step = frozen ? 0.f : inGame(slot) ? game : delta;
                slot.delta = step;
                if (frozen) continue;
                slot.time += step;
                if (slot.lifetime && slot.time >= *slot.lifetime)
                    expired.push_back({static_cast<uint32_t>(&slot - slots.data() + 1), slot.gen});
                stepTweens(slot);
                if (!slot.fadeTween) continue;
                vfx::Value fade = slot.fade;
                auto done = stepTween(*slot.fadeTween, fade, step);
                slot.fade = std::clamp(std::get<float>(fade), 0.f, 1.f);
                if (!done) continue;
                slot.fadeTween.reset();
                if (slot.fade <= 0.f) refreshCapture();
            }
            for (auto fx : expired)
                destroyFx(fx);
            for (auto const& slot : slots) {
                if (slot.alive) uploadMaterial(slot);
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
