#include "render/Context.hpp"

#include "fx/Material.hpp"
#include "fx/Slot.hpp"
#include "render/Capture.hpp"
#include "render/Gl.hpp"
#include "shader/Graph.hpp"
#include "shader/Loader.hpp"
#include "shader/Registry.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/include/CCEventType.h>
#include <Geode/modify/GameManager.hpp>
#include <algorithm>
#include <utility>

using namespace geode::prelude;

namespace imeslib {

    // Context loss
    bool reloading = false;

    static void dropGl(bool deleteNames) {
        clearGraphCache();
        releaseCapture(deleteNames);
        releaseClearTexture(deleteNames);
        for (auto& [name, shader] : registry) {
            if (deleteNames && shader.program.name) ccGLDeleteProgram(shader.program.name);
            shader.program = {};
        }
        dropMaterials(deleteNames);
    }

    static void rebuildGl() {
        for (auto& [name, shader] : registry) {
            auto used = std::ranges::any_of(slots, [&](Slot const& slot) {
                return slot.alive && std::ranges::contains(slot.passes, name, &PassInfo::shader);
            });
            if (!used) continue;
            auto program = compileFile(shader.file, name);
            if (!program) log::error("{}", program.unwrapErr());
            shader.program = std::move(program).unwrapOr(Program{});
        }
        rebuildMaterials();
    }

    class ContextObserver : public CCObject {
    public:
        static ContextObserver* create() {
            auto ret = new ContextObserver();
            ret->autorelease();
            return ret;
        }

        void onForeground(CCObject*) {
            dropGl(false);
            rebuildGl();
        }
    };
} // namespace imeslib

// Startup
$on_mod(Loaded) {
    static Ref<imeslib::ContextObserver> observer = imeslib::ContextObserver::create();
    CCNotificationCenter::sharedNotificationCenter()->addObserver(
        observer,
        callfuncO_selector(imeslib::ContextObserver::onForeground),
        EVENT_COME_TO_FOREGROUND,
        nullptr
    );
}

// Context hooks
class $modify(ContextManager, GameManager) {
    void reloadAllStep2() {
        if (m_switchModes) {
            imeslib::reloading = true;
            imeslib::dropGl(true);
        }
        GameManager::reloadAllStep2();
    }

    void reloadAllStep5() {
        GameManager::reloadAllStep5();
        if (!m_switchModes) return;
        imeslib::rebuildGl();
        imeslib::reloading = false;
    }
};
