#include "shader/Sidecar.hpp"

#include "shader/Uniform.hpp"

#include <Geode/Geode.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <array>
#include <functional>
#include <initializer_list>
#include <matjson/std.hpp>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Json
    Result<> checkFields(matjson::Value const& json, std::initializer_list<std::string_view> known) {
        for (auto const& item : json) {
            auto field = item.getKey().value_or("");
            if (!std::ranges::contains(known, field)) return Err("unknown field {}", field);
        }
        return Ok();
    }

    Result<matjson::Value> readJsonFile(std::string const& path) {
        return file::readJson(path).mapErr([&](auto const& e) {
            return fmt::format("{}: {}", path, e);
        });
    }

    // Parsing
    template <class T, class F = std::identity>
    static Result<vfx::Value> parse(matjson::Value const& json, std::string const& invalid, F make = {}) {
        GEODE_UNWRAP_INTO(auto value, json.as<T>().mapErr([&](auto&&) {
            return invalid;
        }));
        return Ok(vfx::Value(make(std::move(value))));
    }

    static Result<vfx::Value> parseDefault(std::string_view type, matjson::Value const& json) {
        auto invalid = fmt::format("default is not a valid {}", type);
        if (type == "bool") return parse<bool>(json, invalid);
        if (type == "int") {
            auto valid = json.isExactlyInt() ?
                std::in_range<int>(json.asInt().unwrapOr(0)) :
                json.isExactlyUInt() && std::in_range<int>(json.asUInt().unwrapOr(0));
            if (!valid) return Err(invalid);
            return Ok(vfx::Value(static_cast<int>(json.asInt().unwrapOr(0))));
        }
        if (type == "float") return parse<float>(json, invalid);
        if (type == "texture") {
            if (!json.isObject() || json.size() != 1) return Err(invalid);
            if (auto name = json["frame"].asString())
                return Ok(vfx::Value(vfx::Texture(vfx::Frame{*name})));
            if (auto path = json["file"].asString())
                return Ok(vfx::Value(vfx::Texture(vfx::File{*path})));
            if (auto hud = json["view"].asBool())
                return Ok(vfx::Value(vfx::Texture(vfx::GameView{*hud})));
            return Err(invalid);
        }
        if (type == "vec2") {
            return parse<std::array<float, 2>>(json, invalid, [](auto v) {
                return CCPoint{v[0], v[1]};
            });
        }
        if (type == "vec3") return parse<std::array<float, 3>>(json, invalid);
        if (type == "vec4") return parse<std::array<float, 4>>(json, invalid);
        if (type == "color") {
            return parse<std::array<float, 4>>(json, invalid, [](auto v) {
                return ccColor4F{v[0], v[1], v[2], v[3]};
            });
        }
        if (type == "floats") return parse<std::vector<float>>(json, invalid);
        return Err("unknown type {}", type);
    }

    Result<vfx::Value> parseParam(Uniform const& u, matjson::Value const& json) {
        auto type = typeName(u);
        if (type.empty()) return Err("unsupported uniform type");
        GEODE_UNWRAP_INTO(auto value, parseDefault(type, json));
        if (!fits(u, value)) return Err("type {} does not match the uniform", type);
        return Ok(std::move(value));
    }

    // Defaults
    static Result<vfx::ParamInfo> readEntry(
        std::string const& name, matjson::Value const& entry, Program& program
    ) {
        if (!entry.isObject()) return Err("entry is not an object");
        GEODE_UNWRAP(checkFields(entry, {"type", "default", "min", "max", "filter"}));
        if (!entry.contains("type")) return Err("missing type");
        if (!entry.contains("default")) return Err("missing default");
        if (!entry["type"].isString()) return Err("type is not a string");
        auto type = entry["type"].asString().unwrapOr("");
        GEODE_UNWRAP_INTO(auto value, parseDefault(type, entry["default"]));
        auto uniform = program.uniforms.find(name);
        if (uniform == program.uniforms.end()) return Err("not an active uniform");
        if (!fits(uniform->second, value)) return Err("type {} does not match the uniform", type);
        if (entry.contains("filter")) {
            if (type != "texture") return Err("filter on a {}", type);
            auto filter = entry["filter"].asString().unwrapOr("");
            if (filter != "nearest" && filter != "linear") return Err("unknown filter {}", filter);
            uniform->second.filter = filter == "nearest" ? GL_NEAREST : GL_LINEAR;
        }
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

    Result<vfx::ParamInfos> readDefaults(std::string const& path, Program& program) {
        GEODE_UNWRAP_INTO(auto json, readJsonFile(path));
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
} // namespace imeslib
