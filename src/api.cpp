#define GEODE_DEFINE_EVENT_EXPORTS
#include "../include/vfx.hpp"
#include "Program.hpp"

#include <Geode/cocos/platform/CCFileUtils.h>
#include <Geode/loader/Loader.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <map>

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
            fx.push_back(fmt::format("{} #{} ({})", slots[i].shader, i + 1, slots[i].owner->getID()));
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
    *slot = {std::move(shader), caller, std::move(params), slot->gen, true};
    return Ok(Fx{static_cast<uint32_t>(slot - slots.begin() + 1), slot->gen});
}

void imeslib::vfx::detail::destroy(Fx fx) {
    if (auto slot = find(fx)) *slot = {.gen = slot->gen + 1};
}

bool imeslib::vfx::detail::isValid(Fx fx) {
    return find(fx) != nullptr;
}

Result<> imeslib::vfx::detail::load(Mod* caller, std::string name, File shader) {
    auto path = shader.path.string();
    GEODE_UNWRAP_INTO(auto program, compileFile(path));

    auto& entry = registry[fmt::format("{}/{}", caller->getID(), name)];
    if (entry.program) ccGLDeleteProgram(entry.program);
    entry = {path, program};
    return Ok();
}
