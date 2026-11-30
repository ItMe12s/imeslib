#include "fx/Material.hpp"
#include "fx/Slot.hpp"
#include "fx/Tween.hpp"
#include "render/Capture.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // State
    constexpr float maxDelta = 0.1f;
    static float gameDelta = 0.f;
    // compared only, a WeakRef would keep the layer and its get() alive into the next scene
    static GJBaseGameLayer* seenGame = nullptr;

    // Targets
    static bool inGame(Slot const& slot, GJBaseGameLayer* game) {
        if (slot.targets.empty() || !game) return false;
        return std::ranges::all_of(slot.targets, [&](vfx::Target const& target) {
            auto node = nodeOf(target);
            if (!node) return !std::holds_alternative<vfx::Scene>(target);
            auto locked = node->lock();
            return locked && locked->hasAncestor(game);
        });
    }

    // Anchors
    static void updateAnchor(Slot& slot, GJBaseGameLayer* game, CCSize const& size) {
        slot.anchorUv = CCPoint(0.5f, 0.5f);
        slot.zoom = 1.f;
        auto object = slot.anchor.lock();
        if (!object || !game) return;
        auto center = CCPoint(size) * 0.5f;
        auto space = object->getParent() ? object->getParent() : game->m_objectLayer;
        auto point = space->convertToWorldSpace(object->getPosition());
        auto radians = CC_DEGREES_TO_RADIANS(game->m_gameState.m_cameraAngle);
        slot.anchorUv = point.rotateByAngle(center, -radians) / CCPoint(size);
        slot.zoom = std::abs(game->m_objectLayer->getScaleY());
    }

    // Reaping
    static void reapTargets() {
        auto layer = GJBaseGameLayer::get();
        auto gameDied = seenGame && seenGame != layer;
        seenGame = layer;
        auto lost = false;
        std::vector<vfx::Fx> orphans;
        for (auto& slot : slots) {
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
            if (slot.targets.empty() && !slot.persist) orphans.push_back(handleOf(slot));
        }
        if (lost) refreshCapture();
        for (auto fx : orphans)
            destroyFx(fx);
    }

    // Clock
    static void tick() {
        reapTargets();
        auto delta = std::min(CCDirector::get()->getDeltaTime(), maxDelta);
        auto game = std::min(gameDelta, maxDelta);
        gameDelta = 0.f;
        auto layer = GJBaseGameLayer::get();
        auto size = CCDirector::get()->getWinSize();
        std::vector<vfx::Fx> expired;
        for (auto& slot : slots) {
            if (!slot.alive) continue;
            updateAnchor(slot, layer, size);
            auto frozen = slot.paused || slot.suppressed;
            auto step = frozen ? 0.f : inGame(slot, layer) ? game : delta;
            slot.delta = step;
            if (frozen) continue;
            slot.time += step;
            if (slot.lifetime && slot.time >= *slot.lifetime) expired.push_back(handleOf(slot));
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
        for (auto const& slot : slots)
            uploadMaterial(slot);
    }
} // namespace imeslib

// Hooks
class $modify(ClockGame, GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);
        if (this != GJBaseGameLayer::get()) return;
        // dt is scaled by time warp, the director delta is not
        imeslib::gameDelta += dt;
    }
};

// Runs after all scheduled work.
// The editor calls GJBaseGameLayer::update from a timer (LevelEditorLayer::updateEditor),
// and scheduleUpdate entries run before timers
class $modify(ClockTick, CCScheduler) {
    void update(float dt) {
        CCScheduler::update(dt);
        if (this == CCDirector::get()->getScheduler()) imeslib::tick();
    }
};
