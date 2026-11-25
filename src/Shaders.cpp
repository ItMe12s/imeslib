#include "Gl.hpp"
#include "Registry.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/include/CCEventType.h>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>

using namespace geode::prelude;

namespace imeslib {

    // Loading
    Result<Program> compileFile(std::string const& filename) {
        auto path = CCFileUtils::get()->fullPathForFilename(filename.c_str(), true);
        auto where = [&](std::string error) {
            return fmt::format("{}: {}", path, error);
        };
        GEODE_UNWRAP_INTO(auto source, file::readString(path).mapErr([&](auto const& e) {
            return where(e);
        }));
        return compileProgram(source).mapErr(where);
    }

    static void addShaders(Mod* mod) {
        if (!mod->depends(Mod::get()->getID())) return;
        auto files = file::readDirectory(mod->getResourcesDir());
        if (!files) return;
        for (auto const& path : *files) {
            if (path.extension() != "fsh") continue;
            auto name = fmt::format("{}/{}", mod->getID(), *path.stem());
            registry.try_emplace(name, Shader{name + ".fsh"});
        }
    }

    // Context loss
    static void dropGl(bool deleteNames) {
        releaseCapture(deleteNames);
        releaseClearTexture(deleteNames);
        for (auto& [name, shader] : registry) {
            if (deleteNames && shader.program.name) ccGLDeleteProgram(shader.program.name);
            shader.program = {};
        }
    }

    static void rebuildGl() {
        for (auto& [name, shader] : registry) {
            auto used = std::ranges::any_of(slots, [&](Slot const& slot) {
                return slot.alive && std::ranges::contains(slot.steps, name);
            });
            if (!used) continue;
            auto program = compileFile(shader.file);
            if (!program) log::error("{}", program.unwrapErr());
            shader.program = std::move(program).unwrapOr(Program{});
        }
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
    for (auto mod : Loader::get()->getAllMods()) {
        if (mod->isLoaded()) imeslib::addShaders(mod);
    }
    ModStateEvent()
        .listen([](ModEventType type, Mod* mod) {
            if (type == ModEventType::Loaded) imeslib::addShaders(mod);
        })
        .leak();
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
        if (m_switchModes) imeslib::dropGl(true);
        GameManager::reloadAllStep2();
    }

    void reloadAllStep5() {
        GameManager::reloadAllStep5();
        if (m_switchModes) imeslib::rebuildGl();
    }
};

// Texture reload
$on_game(TexturesUnloaded) {
    for (auto& slot : imeslib::slots) {
        slot.textures.clear();
        for (auto& param : slot.params) {
            auto texture = std::get_if<imeslib::vfx::Texture>(&param.second);
            if (auto raw = texture ? std::get_if<Ref<CCTexture2D>>(texture) : nullptr)
                *raw = Ref<CCTexture2D>();
        }
    }
}

$on_game(TexturesLoaded) {
    for (auto& slot : imeslib::slots) {
        if (slot.alive) imeslib::resolveTextures(slot);
    }
}
