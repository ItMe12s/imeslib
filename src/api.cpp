#define GEODE_DEFINE_EVENT_EXPORTS
#include "../include/vfx.hpp"
#include "Program.hpp"
#include "Registry.hpp"

#include <Geode/cocos/include/CCEventType.h>
#include <Geode/cocos/platform/CCFileUtils.h>
#include <Geode/cocos/support/CCNotificationCenter.h>
#include <Geode/loader/Loader.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <map>
#include <set>

using namespace geode::prelude;

namespace imeslib {

    // Helpers
    static Slot* findOrWarn(vfx::Fx fx, char const* function) {
        auto slot = find(fx);
        static std::set<std::string, std::less<>> warned;
        if (!slot && warned.emplace(function).second)
            log::warn("{} called with an invalid fx", function);
        return slot;
    }

    static void setShown(vfx::Fx fx, bool shown, char const* function) {
        auto slot = findOrWarn(fx, function);
        if (!slot) return;
        slot->shown = shown;
        refreshCapture();
    }

    static bool sameTarget(vfx::Target const& a, vfx::Target const& b) {
        if (a.index() != b.index()) return false;
        auto const* x = std::get_if<vfx::Node>(&a);
        return !x || x->node.lock().data() == std::get<vfx::Node>(b).node.lock().data();
    }

    // Shader loading
    static Result<Program> compileFile(std::string const& filename) {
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
        for (auto& [name, shader] : registry) {
            if (deleteNames && shader.program.name) ccGLDeleteProgram(shader.program.name);
            shader.program = {};
        }
    }

    static void rebuildGl() {
        for (auto& [name, shader] : registry) {
            auto used = std::ranges::any_of(slots, [&](Slot const& slot) {
                return slot.alive && slot.shader == name;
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
$execute {
    for (auto mod : Loader::get()->getAllMods()) {
        if (mod->isLoaded()) imeslib::addShaders(mod);
    }
    ModStateEvent()
        .listen([](ModEventType type, Mod* mod) {
            if (type == ModEventType::Loaded) imeslib::addShaders(mod);
        })
        .leak();
}

// Exports
int imeslib::vfx::apiVersion() {
    return 1;
}

std::vector<std::string> imeslib::vfx::shaders() {
    std::vector<std::string> names;
    for (auto const& [name, shader] : registry)
        names.push_back(name);
    return names;
}

std::vector<std::string> imeslib::vfx::list() {
    std::vector<std::string> fx;
    for (size_t i = 0; i < slots.size(); i++) {
        if (slots[i].alive)
            fx.push_back(
                fmt::format(
                    "{} #{} ({}) {} targets {}",
                    slots[i].shader,
                    i + 1,
                    slots[i].owner->getID(),
                    slots[i].shown ? "shown" : "hidden",
                    slots[i].targets.size()
                )
            );
    }
    return fx;
}

Result<imeslib::vfx::Fx> imeslib::vfx::detail::create(Mod* caller, std::string shader, Params params) {
    auto entry = registry.find(shader);
    if (entry == registry.end()) return Err("unknown shader {}", shader);
    auto& [filename, program] = entry->second;
    if (!program.name) {
        GEODE_UNWRAP_INTO(program, compileFile(filename));
    }

    static uint64_t counter = 0;
    auto slot = std::ranges::find(slots, false, &Slot::alive);
    if (slot == slots.end()) slot = slots.emplace(slots.end());
    *slot = {
        .shader = std::move(shader),
        .owner = caller,
        .params = std::move(params),
        .gen = slot->gen,
        .alive = true,
        .created = ++counter,
    };
    imeslib::resolveTextures(*slot);
    return Ok(Fx{static_cast<uint32_t>(slot - slots.begin() + 1), slot->gen});
}

void imeslib::vfx::detail::destroy(Fx fx) {
    auto slot = find(fx);
    if (!slot) return;
    *slot = {.gen = slot->gen + 1};
    imeslib::refreshCapture();
}

bool imeslib::vfx::detail::isValid(Fx fx) {
    return find(fx) != nullptr;
}

void imeslib::vfx::detail::addTarget(Fx fx, Target target) {
    auto slot = findOrWarn(fx, "addTarget");
    if (!slot) return;
    auto match = std::ranges::find_if(slot->targets, [&](auto const& t) {
        return sameTarget(t, target);
    });
    if (match == slot->targets.end()) slot->targets.push_back(std::move(target));
    else *match = std::move(target);
    imeslib::refreshCapture();
}

void imeslib::vfx::detail::removeTarget(Fx fx, Target target) {
    auto slot = findOrWarn(fx, "removeTarget");
    if (!slot) return;
    std::erase_if(slot->targets, [&](auto const& t) {
        return sameTarget(t, target);
    });
    imeslib::refreshCapture();
}

void imeslib::vfx::detail::show(Fx fx, TweenInfo) {
    setShown(fx, true, "show");
}

void imeslib::vfx::detail::hide(Fx fx, TweenInfo) {
    setShown(fx, false, "hide");
}

bool imeslib::vfx::detail::isShown(Fx fx) {
    auto slot = find(fx);
    return slot && slot->shown;
}

imeslib::vfx::Param imeslib::vfx::detail::param(Fx fx, std::string key) {
    auto slot = findOrWarn(fx, "param");
    if (!slot) return {};
    auto existing = std::ranges::find(slot->params, key, &vfx::Params::value_type::first);
    if (existing != slot->params.end())
        return {fx, static_cast<uint32_t>(existing - slot->params.begin() + 1)};
    auto entry = registry.find(slot->shader);
    if (entry == registry.end()) return {};
    auto const& uniforms = entry->second.program.uniforms;
    auto uniform = uniforms.find(key);
    if (uniform == uniforms.end()) {
        imeslib::warnOnce(*slot, "unknown uniform", key);
        return {};
    }
    auto value = imeslib::defaultValue(uniform->second);
    if (!value) {
        imeslib::warnOnce(*slot, "unsupported uniform", key);
        return {};
    }
    slot->params.emplace_back(std::move(key), *std::move(value));
    return {fx, static_cast<uint32_t>(slot->params.size())};
}

void imeslib::vfx::detail::setParam(Param param, Value value) {
    auto slot = findOrWarn(param.fx, "setParam");
    if (!slot || param.index == 0 || param.index > slot->params.size()) return;
    slot->tweens.erase(param.index);
    auto& current = slot->params[param.index - 1].second;
    auto texture = std::holds_alternative<Texture>(current) || std::holds_alternative<Texture>(value);
    current = std::move(value);
    if (texture) imeslib::resolveTextures(*slot);
}

imeslib::vfx::Value imeslib::vfx::detail::getParam(Param param) {
    auto slot = findOrWarn(param.fx, "getParam");
    if (!slot || param.index == 0 || param.index > slot->params.size()) return {};
    return slot->params[param.index - 1].second;
}

void imeslib::vfx::detail::tween(Param param, Value to, TweenInfo info) {
    auto slot = findOrWarn(param.fx, "tween");
    if (!slot || param.index == 0 || param.index > slot->params.size()) return;
    imeslib::startTween(*slot, param.index, std::move(to), info);
}

void imeslib::vfx::detail::set(Fx fx, Params params) {
    auto slot = findOrWarn(fx, "set");
    if (!slot) return;
    for (auto& [key, value] : params) {
        auto existing = std::ranges::find(slot->params, key, &vfx::Params::value_type::first);
        if (existing != slot->params.end()) {
            slot->tweens.erase(static_cast<uint32_t>(existing - slot->params.begin() + 1));
            existing->second = std::move(value);
        }
        else slot->params.emplace_back(std::move(key), std::move(value));
    }
    imeslib::resolveTextures(*slot);
}

Result<> imeslib::vfx::detail::load(Mod* caller, std::string name, File shader) {
    auto path = shader.path.string();
    GEODE_UNWRAP_INTO(auto program, compileFile(path));

    auto& entry = registry[fmt::format("{}/{}", caller->getID(), name)];
    if (entry.program.name) ccGLDeleteProgram(entry.program.name);
    entry = {path, std::move(program)};
    return Ok();
}

// Context hooks
$on_mod(Loaded) {
    static Ref<imeslib::ContextObserver> observer = imeslib::ContextObserver::create();
    CCNotificationCenter::sharedNotificationCenter()->addObserver(
        observer,
        callfuncO_selector(imeslib::ContextObserver::onForeground),
        EVENT_COME_TO_FOREGROUND,
        nullptr
    );
}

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
