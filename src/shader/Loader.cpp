#include "shader/Loader.hpp"

#include "fx/Registry.hpp"
#include "shader/Sidecar.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <ranges>
#include <regex>
#include <string>
#include <string_view>
#include <utility>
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

    static bool definesMaterial(std::string_view source) {
        static std::regex const pattern(R"(\bvec4\s+material\s*\()");
        return std::regex_search(source.begin(), source.end(), pattern);
    }

    Result<Program> compileFile(std::string const& filename, std::string_view shader) {
        auto path = CCFileUtils::get()->fullPathForFilename(filename.c_str(), true);
        GEODE_UNWRAP_INTO(auto text, file::readString(path).mapErr([&](auto const& e) {
            return fmt::format("{}: {}", path, e);
        }));
        std::string source;
        std::vector<std::string> files;
        GEODE_UNWRAP(expand(source, files, path, text, shader.substr(0, shader.find('/'))));
        GEODE_UNWRAP_INTO(
            auto program,
            compileProgram(source, definesMaterial(source)).mapErr([&](std::string const& error) {
                auto message = fmt::format("{}: {}", path, error);
                for (size_t i = 1; i < files.size(); i++)
                    message += fmt::format("\nsource {} is {}", i, files[i]);
                return message;
            })
        );
        auto sidecar = CCFileUtils::get()->fullPathForFilename((filename + ".json").c_str(), true);
        if (!CCFileUtils::get()->isFileExist(sidecar)) return Ok(std::move(program));
        auto defaults = readDefaults(sidecar, program);
        if (!defaults) {
            ccGLDeleteProgram(program.name);
            return Err(defaults.unwrapErr());
        }
        program.defaults = std::move(defaults).unwrap();
        return Ok(std::move(program));
    }

    Result<Program const*> compiled(std::string const& name) {
        auto entry = registry.find(name);
        if (entry == registry.end()) return Err("unknown shader {}", name);
        auto& shader = entry->second;
        if (!shader.program.name) {
            GEODE_UNWRAP_INTO(shader.program, compileFile(shader.file, name));
        }
        return Ok(&shader.program);
    }

    static void addShaders(Mod* mod) {
        if (mod != Mod::get() && !mod->depends(Mod::get()->getID())) return;
        auto files = file::readDirectory(mod->getResourcesDir());
        if (!files) return;
        for (auto const& path : *files) {
            auto stem = std::string(path.stem().value_or(""));
            auto graph = path.extension() == "json" && stem.ends_with(".fx");
            if (!graph && path.extension() != "glsl") continue;
            if (graph) stem.resize(stem.size() - 3);
            auto name = fmt::format("{}/{}", mod->getID(), stem);
            auto file = name + (graph ? ".fx.json" : ".glsl");
            auto [entry, added] = registry.try_emplace(name, Shader{file, {}, graph});
            if (!added && entry->second.file != file)
                log::warn("{} is already {}, ignoring {}", name, entry->second.file, file);
        }
    }
} // namespace imeslib

// Startup
$on_mod(Loaded) {
    for (auto mod : Loader::get()->getAllMods()) {
        if (mod->isLoaded() || mod == Mod::get()) imeslib::addShaders(mod);
    }
    ModStateEvent()
        .listen([](ModEventType type, Mod* mod) {
            if (type == ModEventType::Loaded) imeslib::addShaders(mod);
        })
        .leak();
}
