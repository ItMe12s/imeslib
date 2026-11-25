#include "Gl.hpp"
#include "Registry.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/include/CCEventType.h>
#include <Geode/loader/ModEvent.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <array>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Sidecar
    static Result<vfx::Value> parseDefault(std::string const& type, matjson::Value const& json) {
        auto invalid = fmt::format("default is not a valid {}", type);
        if (type == "bool") {
            if (!json.isBool()) return Err(invalid);
            return Ok(vfx::Value(json.asBool().unwrapOr(false)));
        }
        if (type == "int") {
            auto valid = json.isExactlyInt() ?
                std::in_range<int>(json.asInt().unwrapOr(0)) :
                json.isExactlyUInt() && std::in_range<int>(json.asUInt().unwrapOr(0));
            if (!valid) return Err(invalid);
            return Ok(vfx::Value(static_cast<int>(json.asInt().unwrapOr(0))));
        }
        if (type == "float") {
            if (!json.isNumber()) return Err(invalid);
            return Ok(vfx::Value(json.asFloat().unwrapOr(0.f)));
        }
        if (type == "texture") {
            if (!json.isObject() || json.size() != 1) return Err(invalid);
            if (auto name = json["frame"].asString())
                return Ok(vfx::Value(vfx::Texture(vfx::Frame{*name})));
            if (auto path = json["file"].asString())
                return Ok(vfx::Value(vfx::Texture(vfx::File{*path})));
            return Err(invalid);
        }
        size_t count = 0;
        if (type == "vec2") count = 2;
        else if (type == "vec3") count = 3;
        else if (type == "vec4" || type == "color") count = 4;
        else if (type != "floats") return Err("unknown type {}", type);
        if (!json.isArray() || (count && json.size() != count)) return Err(invalid);
        std::vector<float> v;
        for (auto const& item : json) {
            if (!item.isNumber()) return Err(invalid);
            v.push_back(item.asFloat().unwrapOr(0.f));
        }
        if (type == "vec2") return Ok(vfx::Value(CCPoint{v[0], v[1]}));
        if (type == "vec3") return Ok(vfx::Value(std::array{v[0], v[1], v[2]}));
        if (type == "vec4") return Ok(vfx::Value(std::array{v[0], v[1], v[2], v[3]}));
        if (type == "color") return Ok(vfx::Value(ccColor4F{v[0], v[1], v[2], v[3]}));
        return Ok(vfx::Value(std::move(v)));
    }

    static Result<vfx::ParamInfo> readEntry(
        std::string const& name, matjson::Value const& entry, Program const& program
    ) {
        if (!entry.isObject()) return Err("entry is not an object");
        for (auto const& item : entry) {
            auto field = item.getKey().value_or("");
            if (field != "type" && field != "default" && field != "min" && field != "max")
                return Err("unknown field {}", field);
        }
        if (!entry.contains("type")) return Err("missing type");
        if (!entry.contains("default")) return Err("missing default");
        if (!entry["type"].isString()) return Err("type is not a string");
        auto type = entry["type"].asString().unwrapOr("");
        GEODE_UNWRAP_INTO(auto value, parseDefault(type, entry["default"]));
        auto uniform = program.uniforms.find(name);
        if (uniform == program.uniforms.end()) return Err("not an active uniform");
        if (!fits(uniform->second, value)) return Err("type {} does not match the uniform", type);
        vfx::ParamInfo info{name, std::move(value)};
        for (auto [field, bound] : {std::pair{"min", &info.min}, std::pair{"max", &info.max}}) {
            if (!entry.contains(field)) continue;
            if (type == "bool" || type == "texture") return Err("{} on a {}", field, type);
            if (!entry[field].isNumber()) return Err("{} is not a number", field);
            *bound = entry[field].asFloat().unwrapOr(0.f);
        }
        if (info.min && info.max && *info.min > *info.max) return Err("min is greater than max");
        return Ok(std::move(info));
    }

    static Result<vfx::ParamInfos> readDefaults(std::string const& path, Program const& program) {
        GEODE_UNWRAP_INTO(auto json, file::readJson(path).mapErr([&](auto const& e) {
            return fmt::format("{}: {}", path, e);
        }));
        if (!json.isObject()) return Err("{}: root is not an object", path);
        vfx::ParamInfos infos;
        for (auto const& item : json) {
            auto name = item.getKey().value_or("");
            if (std::ranges::contains(infos, name, &vfx::ParamInfo::name))
                return Err("{}: {}: duplicate key", path, name);
            auto info = readEntry(name, item, program);
            if (!info) return Err("{}: {}: {}", path, name, info.unwrapErr());
            infos.push_back(std::move(info).unwrap());
        }
        return Ok(std::move(infos));
    }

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
        GEODE_UNWRAP_INTO(auto program, compileProgram(source).mapErr([&](std::string const& error) {
            auto message = fmt::format("{}: {}", path, error);
            for (size_t i = 1; i < files.size(); i++)
                message += fmt::format("\nsource {} is {}", i, files[i]);
            return message;
        }));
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

    static void addShaders(Mod* mod) {
        if (!mod->depends(Mod::get()->getID())) return;
        auto files = file::readDirectory(mod->getResourcesDir());
        if (!files) return;
        for (auto const& path : *files) {
            if (path.extension() != "glsl") continue;
            auto name = fmt::format("{}/{}", mod->getID(), *path.stem());
            registry.try_emplace(name, Shader{name + ".glsl"});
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
