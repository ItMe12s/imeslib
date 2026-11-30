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
            if (deleteNames) ccGLDeleteProgram(shader.program.name);
            shader.program = {};
        }
        dropMaterials(deleteNames);
    }

    static void rebuildGl() {
        size_t rebuilt = 0;
        for (auto& [name, shader] : registry) {
            auto used = std::ranges::any_of(slots, [&](Slot const& slot) {
                return std::ranges::contains(slot.passes, name, &PassInfo::shader);
            });
            if (!used) continue;
            auto program = compileFile(shader.file, name);
            if (program) rebuilt++;
            else log::error("rebuild of {} failed: {}", name, program.unwrapErr());
            shader.program = std::move(program).unwrapOrDefault();
        }
        rebuildMaterials();
        log::info("GL context rebuilt, {} programs recompiled", rebuilt);
    }

#ifdef GEODE_IS_ANDROID
    class ContextObserver : public CCObject {
    public:
        void onForeground(CCObject*) {
            dropGl(false);
            rebuildGl();
        }
    };
#endif
} // namespace imeslib

// Startup
#ifdef GEODE_IS_ANDROID
$on_mod(Loaded) {
    CCNotificationCenter::sharedNotificationCenter()->addObserver(
        new imeslib::ContextObserver(),
        callfuncO_selector(imeslib::ContextObserver::onForeground),
        EVENT_COME_TO_FOREGROUND,
        nullptr
    );
}
#endif

// Hooks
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
