#define GEODE_DEFINE_EVENT_EXPORTS
#include "../include/vfx.hpp"
#include "Program.hpp"

#include <Geode/cocos/platform/CCFileUtils.h>
#include <Geode/loader/Loader.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <map>
#include <set>

using namespace geode::prelude;

namespace imeslib {

    // Types
    struct Shader {
        std::string file;
        GLuint program = 0;
    };

    struct Slot {
        std::string shader;
        Mod* owner = nullptr;
        vfx::Params params;
        std::vector<vfx::Target> targets;
        bool shown = false;
        uint32_t gen = 0;
        bool alive = false;
    };

    // Registry
    static std::map<std::string, Shader> registry;
    static std::vector<Slot> slots;

    static Slot* find(vfx::Fx fx) {
        if (fx.id == 0 || fx.id > slots.size()) return nullptr;
        auto& slot = slots[fx.id - 1];
        return slot.alive && slot.gen == fx.gen ? &slot : nullptr;
    }

    static Slot* findOrWarn(vfx::Fx fx, char const* function) {
        auto slot = find(fx);
        static std::set<std::string, std::less<>> warned;
        if (!slot && warned.emplace(function).second)
            log::warn("{} called with an invalid fx", function);
        return slot;
    }

    static bool sameTarget(vfx::Target const& a, vfx::Target const& b) {
        if (a.index() != b.index()) return false;
        auto const* x = std::get_if<vfx::Node>(&a);
        return !x || x->node.lock().data() == std::get<vfx::Node>(b).node.lock().data();
    }

    // Shader loading
    static Result<GLuint> compileFile(std::string const& filename) {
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
            registry[name] = {name + ".fsh"};
        }
    }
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
    if (!program) {
        GEODE_UNWRAP_INTO(program, compileFile(filename));
    }

    auto slot = std::ranges::find(slots, false, &Slot::alive);
    if (slot == slots.end()) slot = slots.emplace(slots.end());
    *slot = {
        .shader = std::move(shader),
        .owner = caller,
        .params = std::move(params),
        .gen = slot->gen,
        .alive = true,
    };
    return Ok(Fx{static_cast<uint32_t>(slot - slots.begin() + 1), slot->gen});
}

void imeslib::vfx::detail::destroy(Fx fx) {
    if (auto slot = find(fx)) *slot = {.gen = slot->gen + 1};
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
}

void imeslib::vfx::detail::removeTarget(Fx fx, Target target) {
    auto slot = findOrWarn(fx, "removeTarget");
    if (!slot) return;
    std::erase_if(slot->targets, [&](auto const& t) {
        return sameTarget(t, target);
    });
}

void imeslib::vfx::detail::show(Fx fx, Fade) {
    if (auto slot = findOrWarn(fx, "show")) slot->shown = true;
}

void imeslib::vfx::detail::hide(Fx fx, Fade) {
    if (auto slot = findOrWarn(fx, "hide")) slot->shown = false;
}

bool imeslib::vfx::detail::isShown(Fx fx) {
    auto slot = find(fx);
    return slot && slot->shown;
}

Result<> imeslib::vfx::detail::load(Mod* caller, std::string name, File shader) {
    auto path = shader.path.string();
    GEODE_UNWRAP_INTO(auto program, compileFile(path));

    auto& entry = registry[fmt::format("{}/{}", caller->getID(), name)];
    if (entry.program) ccGLDeleteProgram(entry.program);
    entry = {path, program};
    return Ok();
}
