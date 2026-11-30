#include "shader/Loader.hpp"

#include "shader/Registry.hpp"
#include "shader/Sidecar.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <cctype>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Includes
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
            auto include = directive.starts_with("#include") &&
                (directive.size() == 8 || std::string_view(" \t\"").contains(directive[8]));
            if (!include) {
                out += line;
                out += '\n';
                continue;
            }
            auto open = directive.find('"');
            auto close = open == std::string_view::npos ? open : directive.find('"', open + 1);
            if (close == std::string_view::npos) return Err("{}:{}: bad #include", path, number);
            auto name = qualify(std::string(directive.substr(open + 1, close - open - 1)), mod);
            auto full = CCFileUtils::get()->fullPathForFilename(name.c_str(), true);
            if (std::ranges::contains(files, full)) {
                out += '\n';
                continue;
            }
            auto source = file::readString(full);
            if (!source)
                return Err("{}:{}: include {}: {}", path, number, name, source.unwrapErr());
            GEODE_UNWRAP(expand(out, files, full, source.unwrap(), modOf(name)));
            out += fmt::format("#line {} {}\n", number, index);
        }
        return Ok();
    }

    // Compile
    static std::string withoutComments(std::string_view source) {
        std::string out;
        for (size_t i = 0; i < source.size();) {
            auto pair = source.substr(i, 2);
            if (pair != "//" && pair != "/*") {
                out += source[i++];
                continue;
            }
            auto end = pair == "//" ? source.find('\n', i) : source.find("*/", i + 2);
            out += ' ';
            if (end == std::string_view::npos) break;
            i = pair == "//" ? end : end + 2;
        }
        return out;
    }

    static bool definesMaterial(std::string_view source) {
        auto text = withoutComments(source);
        std::string_view view = text;
        auto isWord = [](char c) {
            return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
        };
        auto skipSpace = [&](size_t pos) {
            return std::min(view.find_first_not_of(" \t\r\n\f\v", pos), view.size());
        };
        for (auto at = view.find("vec4"); at != view.npos; at = view.find("vec4", at + 1)) {
            if (at > 0 && isWord(view[at - 1])) continue;
            auto pos = skipSpace(at + 4);
            if (pos == at + 4 || !view.substr(pos).starts_with("material")) continue;
            pos = skipSpace(pos + 8);
            if (pos < view.size() && view[pos] == '(') return true;
        }
        return false;
    }

    Result<Program> compileFile(std::string const& filename, std::string_view shader) {
        auto path = CCFileUtils::get()->fullPathForFilename(filename.c_str(), true);
        GEODE_UNWRAP_INTO(auto text, file::readString(path).mapErr([&](auto const& e) {
            return fmt::format("{}: {}", path, e);
        }));
        std::string source;
        std::vector<std::string> files;
        GEODE_UNWRAP(expand(source, files, path, text, modOf(shader)));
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
        GEODE_UNWRAP_INTO(program.defaults, readDefaults(sidecar, program).inspectErr([&](auto const&) {
            ccGLDeleteProgram(program.name);
        }));
        return Ok(std::move(program));
    }

    // Registry
    Result<Program const*> compiled(std::string const& name) {
        auto entry = registry.find(name);
        if (entry == registry.end()) return Err("unknown shader {}", name);
        auto& shader = entry->second;
        if (shader.graph) return Err("{} is a graph", name);
        if (!shader.program.name) {
            GEODE_UNWRAP_INTO(shader.program, compileFile(shader.file, name));
        }
        return Ok(&shader.program);
    }

    static void addShaders(Mod* mod) {
        if (mod != Mod::get() && !mod->depends(Mod::get()->getID())) return;
        auto files = file::readDirectory(mod->getResourcesDir());
        if (!files) return log::debug("{}: no resources read: {}", mod->getID(), files.unwrapErr());
        size_t shaders = 0;
        size_t graphs = 0;
        for (auto const& path : *files) {
            auto stem = std::string(path.stem().value_or(""));
            auto graph = path.extension() == "json" && stem.ends_with(".fx");
            if (!graph && path.extension() != "glsl") continue;
            if (graph) stem.resize(stem.size() - 3);
            auto name = fmt::format("{}/{}", mod->getID(), stem);
            auto file = name + (graph ? ".fx.json" : ".glsl");
            auto [entry, added] = registry.try_emplace(name, Shader{file, {}, graph});
            if (added) ++(graph ? graphs : shaders);
            else if (entry->second.file != file)
                log::warn("{} is already {}, ignoring {}", name, entry->second.file, file);
        }
        if (shaders || graphs)
            log::info("{}: registered {} shaders and {} graphs", mod->getID(), shaders, graphs);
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
