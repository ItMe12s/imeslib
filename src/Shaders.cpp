#include "Gl.hpp"
#include "Registry.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/include/CCEventType.h>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Loading
    static Result<> expand(
        std::string& out, std::vector<std::string>& files, std::string const& path,
        std::string_view text, std::string_view mod
    ) {
        auto index = files.size();
        files.push_back(path);
        if (index > 0) out += fmt::format("#line 0 {}\n", index);
        size_t number = 0;
        for (auto range : std::views::split(text, '\n')) {
            number++;
            std::string_view line(range.begin(), range.end());
            auto directive = line.substr(std::min(line.find_first_not_of(" \t"), line.size()));
            if (!directive.starts_with("#include")) {
                out += line;
                out += '\n';
                continue;
            }
            auto open = directive.find('"');
            auto close = open == std::string_view::npos ? open : directive.find('"', open + 1);
            if (close == std::string_view::npos) return Err("{}:{}: bad #include", path, number);
            auto name = std::string(directive.substr(open + 1, close - open - 1));
            if (!name.contains('/')) name = fmt::format("{}/{}", mod, name);
            auto full = CCFileUtils::get()->fullPathForFilename(name.c_str(), true);
            if (std::ranges::contains(files, full)) {
                out += '\n';
                continue;
            }
            auto source = file::readString(full);
            if (!source) return Err("{}:{}: include {} not found", path, number, name);
            GEODE_UNWRAP(expand(out, files, full, source.unwrap(), name.substr(0, name.find('/'))));
            out += fmt::format("#line {} {}\n", number, index);
        }
        return Ok();
    }

    Result<Program> compileFile(std::string const& filename, std::string_view shader) {
        auto path = CCFileUtils::get()->fullPathForFilename(filename.c_str(), true);
        GEODE_UNWRAP_INTO(auto text, file::readString(path).mapErr([&](auto const& e) {
            return fmt::format("{}: {}", path, e);
        }));
        std::string source;
        std::vector<std::string> files;
        GEODE_UNWRAP(expand(source, files, path, text, shader.substr(0, shader.find('/'))));
        return compileProgram(source).mapErr([&](std::string const& error) {
            auto message = fmt::format("{}: {}", path, error);
            for (size_t i = 1; i < files.size(); i++)
                message += fmt::format("\nsource {} is {}", i, files[i]);
            return message;
        });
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
            auto program = compileFile(shader.file, name);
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
