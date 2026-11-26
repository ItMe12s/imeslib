#include "shader/Graph.hpp"

#include "shader/Loader.hpp"
#include "shader/Sidecar.hpp"

#include <Geode/Geode.hpp>
#include <Geode/utils/file.hpp>
#include <algorithm>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Passes
    static Result<> checkFields(matjson::Value const& json, std::initializer_list<std::string_view> known) {
        for (auto const& item : json) {
            auto field = item.getKey().value_or("");
            if (!std::ranges::contains(known, field)) return Err("unknown field {}", field);
        }
        return Ok();
    }

    static Result<> readInputs(
        matjson::Value const& json, Program const& program, std::vector<std::string> const& names,
        PassInfo& info
    ) {
        if (!json.isObject()) return Err("inputs is not an object");
        for (auto const& item : json) {
            auto uniform = item.getKey().value_or("");
            auto producer = item.asString().unwrapOr("");
            auto found = program.uniforms.find(uniform);
            if (found == program.uniforms.end() || found->second.type != GL_SAMPLER_2D ||
                found->second.size != 1)
                return Err("input {} is not an active sampler2D", uniform);
            auto from = std::ranges::find(names, producer);
            if (from == names.end())
                return Err("input {} reads {}, not an earlier pass", uniform, producer);
            info.inputs.emplace_back(uniform, from - names.begin());
        }
        return Ok();
    }

    static Result<> readParams(
        matjson::Value const& json, Program const& program, PassInfo const& info, vfx::ParamInfos& infos
    ) {
        if (!json.isObject()) return Err("params is not an object");
        for (auto const& item : json) {
            auto key = item.getKey().value_or("");
            auto uniform = program.uniforms.find(key);
            if (uniform == program.uniforms.end()) return Err("{}: not an active uniform", key);
            if (std::ranges::contains(info.inputs, key, &std::pair<std::string, size_t>::first))
                return Err("{}: is a graph input", key);
            GEODE_UNWRAP_INTO(auto value, parseParam(uniform->second, item).mapErr([&](auto const& e) {
                return fmt::format("{}: {}", key, e);
            }));
            auto existing = std::ranges::find(infos, key, &vfx::ParamInfo::name);
            if (existing != infos.end()) existing->value = std::move(value);
            else infos.push_back({key, std::move(value)});
        }
        return Ok();
    }

    static Result<> readPass(
        matjson::Value const& json, size_t index, bool last, std::string const& mod, Expanded& out,
        std::vector<vfx::ParamInfos>& params
    ) {
        if (!json.isObject()) return Err("not an object");
        GEODE_UNWRAP(checkFields(json, {"name", "shader", "scale", "inputs", "params", "filter"}));
        PassInfo info{std::to_string(index)};
        if (json.contains("name")) {
            auto name = json["name"].asString().unwrapOr("");
            if (name.empty() || name.contains('.')) return Err("bad name");
            info.name = std::move(name);
        }
        std::vector<std::string> names;
        for (auto const& pass : out.passes)
            names.push_back(pass.name);
        if (std::ranges::contains(names, info.name)) return Err("duplicate pass name");
        if (!json.contains("shader") || !json["shader"].isString()) return Err("missing shader");
        auto shader = json["shader"].asString().unwrapOr("");
        if (!shader.contains('/')) shader = fmt::format("{}/{}", mod, shader);
        if (isGraph(shader)) return Err("graphs can't be passes");
        GEODE_UNWRAP_INTO(auto program, compiled(shader));
        if (program->material) return Err("material shaders can't be passes");
        if (json.contains("scale")) {
            if (!json["scale"].isNumber()) return Err("scale is not a number");
            info.scale = json["scale"].asFloat().unwrapOr(0.f);
        }
        if (!(info.scale > 0.f && info.scale <= 1.f)) return Err("scale is outside (0, 1]");
        if (last && info.scale != 1.f) return Err("last pass scale must be 1");
        if (json.contains("filter")) {
            auto filter = json["filter"].asString().unwrapOr("");
            if (filter == "nearest") info.filter = GL_NEAREST;
            else if (filter != "linear") return Err("bad filter");
        }
        if (json.contains("inputs")) {
            GEODE_UNWRAP(readInputs(json["inputs"], *program, names, info));
        }
        auto infos = program->defaults;
        if (json.contains("params")) {
            GEODE_UNWRAP(readParams(json["params"], *program, info, infos));
        }
        out.steps.push_back(std::move(shader));
        out.programs.push_back(program);
        out.passes.push_back(std::move(info));
        params.push_back(std::move(infos));
        return Ok();
    }

    // Graph
    bool isGraph(std::string const& name) {
        auto entry = registry.find(name);
        return entry != registry.end() && entry->second.graph;
    }

    Result<Expanded> expandGraph(std::string const& name, std::string const& file) {
        auto path = CCFileUtils::get()->fullPathForFilename(file.c_str(), true);
        GEODE_UNWRAP_INTO(auto json, file::readJson(path).mapErr([&](auto const& e) {
            return fmt::format("{}: {}", path, e);
        }));
        if (!json.isObject()) return Err("{}: root is not an object", path);
        if (auto fields = checkFields(json, {"passes"}); !fields)
            return Err("{}: {}", path, fields.unwrapErr());
        if (!json["passes"].isArray() || json["passes"].size() == 0)
            return Err("{}: passes is not a non-empty array", path);
        auto mod = name.substr(0, name.find('/'));
        auto count = json["passes"].size();
        Expanded out;
        std::vector<vfx::ParamInfos> params;
        size_t index = 0;
        for (auto const& pass : json["passes"]) {
            auto read = readPass(pass, index, index + 1 == count, mod, out, params);
            if (!read) {
                auto label = pass.isObject() && pass["name"].isString() ?
                    pass["name"].asString().unwrapOr("") :
                    std::to_string(index);
                return Err("{}: pass {}: {}", path, label, read.unwrapErr());
            }
            index++;
        }
        for (size_t i = 0; i < out.passes.size(); i++) {
            for (auto& info : params[i]) {
                if (count > 1) info.name = fmt::format("{}.{}", out.passes[i].name, info.name);
                out.infos.push_back(std::move(info));
            }
        }
        return Ok(std::move(out));
    }
} // namespace imeslib
