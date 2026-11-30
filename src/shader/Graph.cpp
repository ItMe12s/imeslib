#include "shader/Graph.hpp"

#include "shader/Loader.hpp"
#include "shader/Registry.hpp"
#include "shader/Sidecar.hpp"
#include "shader/Uniform.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Passes
    static std::string passLabel(std::string_view name, size_t index) {
        return name.empty() ? std::to_string(index) : std::string(name);
    }

    static Result<> readInputs(
        std::vector<std::pair<std::string, std::string>> const& inputs, Program const& program,
        std::vector<PassInfo> const& done, PassInfo& info
    ) {
        for (auto const& [uniform, producer] : inputs) {
            auto found = program.uniforms.find(uniform);
            if (found == program.uniforms.end() || found->second.type != GL_SAMPLER_2D ||
                found->second.size != 1)
                return Err("input {} is not an active sampler2D", uniform);
            auto from = std::ranges::find(done, producer, &PassInfo::name);
            if (from == done.end())
                return Err("input {} reads {}, not an earlier pass", uniform, producer);
            info.inputs.emplace_back(uniform, from - done.begin());
        }
        return Ok();
    }

    static Result<> readParams(
        vfx::Params const& params, Program const& program, PassInfo const& info, vfx::ParamInfos& infos
    ) {
        for (auto const& [key, value] : params) {
            auto uniform = program.uniforms.find(key);
            if (uniform == program.uniforms.end()) return Err("{}: not an active uniform", key);
            if (std::ranges::contains(info.inputs, key, &std::pair<std::string, size_t>::first))
                return Err("{}: is a graph input", key);
            if (!fits(uniform->second, value))
                return Err("{}: type does not match the uniform", key);
            auto existing = std::ranges::find(infos, key, &vfx::ParamInfo::name);
            if (existing != infos.end()) existing->value = value;
            else infos.push_back({key, value});
        }
        return Ok();
    }

    static Result<> readPass(
        vfx::Pass const& pass, size_t index, size_t count, std::string const& mod, Expanded& out
    ) {
        PassInfo info{.name = std::to_string(index), .prev = index};
        if (!pass.name.empty()) {
            if (pass.name.contains('.')) return Err("bad name");
            info.name = pass.name;
        }
        if (std::ranges::contains(out.passes, info.name, &PassInfo::name))
            return Err("duplicate pass name");
        if (pass.shader.empty()) return Err("missing shader");
        auto shader = qualify(pass.shader, mod);
        GEODE_UNWRAP_INTO(auto program, compiled(shader));
        if (program->material) return Err("material shaders can't be passes");
        info.scale = pass.scale;
        if (!(info.scale > 0.f && info.scale <= 1.f)) return Err("scale is outside (0, 1]");
        if (index + 1 == count && info.scale != 1.f) return Err("last pass scale must be 1");
        if (pass.nearest) info.filter = GL_NEAREST;
        GEODE_UNWRAP(readInputs(pass.inputs, *program, out.passes, info));
        auto infos = program->defaults;
        GEODE_UNWRAP(readParams(pass.params, *program, info, infos));
        for (auto& param : infos) {
            if (count > 1) param.name = fmt::format("{}.{}", info.name, param.name);
            out.infos.push_back(std::move(param));
        }
        info.shader = std::move(shader);
        info.program = program;
        out.passes.push_back(std::move(info));
        return Ok();
    }

    static Result<> readPrev(vfx::Pass const& pass, std::vector<PassInfo>& all, size_t index) {
        if (pass.prev.empty()) return Ok();
        auto& info = all[index];
        auto from = std::ranges::find(all, pass.prev, &PassInfo::name);
        if (from == all.end()) return Err("prev {} is not a pass", pass.prev);
        if (info.program->builtins.prev == -1) return Err("prev needs u_prev");
        if (from->scale != info.scale) return Err("prev {} has a different scale", pass.prev);
        info.prev = from - all.begin();
        return Ok();
    }

    // Json
    static Result<std::string> readName(matjson::Value const& json, std::string_view key) {
        auto name = json[key].asString().unwrapOr("");
        if (name.empty()) return Err("bad {}", key);
        return Ok(std::move(name));
    }

    static Result<vfx::Pass> readJsonPass(matjson::Value const& json, std::string const& mod) {
        if (!json.isObject()) return Err("not an object");
        GEODE_UNWRAP(
            checkFields(json, {"name", "shader", "scale", "inputs", "params", "filter", "prev"})
        );
        vfx::Pass pass;
        if (json.contains("name")) {
            GEODE_UNWRAP_INTO(pass.name, readName(json, "name"));
        }
        if (!json["shader"].isString()) return Err("missing shader");
        pass.shader = json["shader"].asString().unwrapOr("");
        if (json.contains("scale")) {
            if (!json["scale"].isNumber()) return Err("scale is not a number");
            pass.scale = json["scale"].asFloat().unwrapOr(0.f);
        }
        if (json.contains("filter")) {
            GEODE_UNWRAP_INTO(auto filter, readFilter(json["filter"]));
            pass.nearest = filter == GL_NEAREST;
        }
        if (json.contains("prev")) {
            GEODE_UNWRAP_INTO(pass.prev, readName(json, "prev"));
        }
        if (json.contains("inputs")) {
            if (!json["inputs"].isObject()) return Err("inputs is not an object");
            for (auto const& item : json["inputs"]) {
                auto key = item.getKey().value_or("");
                if (!item.isString()) return Err("input {} is not a string", key);
                pass.inputs.emplace_back(std::move(key), item.asString().unwrapOr(""));
            }
        }
        if (json.contains("params")) {
            if (!json["params"].isObject()) return Err("params is not an object");
            auto shader = qualify(pass.shader, mod);
            if (isGraph(shader)) return Ok(std::move(pass));
            GEODE_UNWRAP_INTO(auto program, compiled(shader));
            for (auto const& item : json["params"]) {
                auto key = item.getKey().value_or("");
                auto uniform = program->uniforms.find(key);
                if (uniform == program->uniforms.end())
                    return Err("{}: not an active uniform", key);
                GEODE_UNWRAP_INTO(
                    auto value, parseParam(uniform->second, item).mapErr([&](auto const& e) {
                        return fmt::format("{}: {}", key, e);
                    })
                );
                pass.params.emplace_back(key, std::move(value));
            }
        }
        return Ok(std::move(pass));
    }

    // Aliases
    static Result<> readAliases(matjson::Value const& json, Expanded& graph) {
        if (!json.isObject()) return Err("aliases is not an object");
        for (auto const& item : json) {
            auto name = item.getKey().value_or("");
            if (std::ranges::contains(graph.infos, name, &vfx::ParamInfo::name))
                return Err("alias {}: name is already a param", name);
            if (!item.isArray() || item.size() == 0)
                return Err("alias {}: not a non-empty array", name);
            std::vector<std::string> targets;
            std::optional<size_t> type;
            for (auto const& target : item) {
                auto key = target.asString().unwrapOr("");
                auto info = std::ranges::find(graph.infos, key, &vfx::ParamInfo::name);
                if (info == graph.infos.end()) return Err("alias {}: {} is not a param", name, key);
                if (type && info->value.index() != *type)
                    return Err("alias {}: {} has a different type", name, key);
                type = info->value.index();
                targets.push_back(std::move(key));
            }
            graph.aliases.emplace(name, std::move(targets));
        }
        return Ok();
    }

    // Graph
    static std::map<std::string, Expanded> graphCache;

    void clearGraphCache() {
        graphCache.clear();
    }

    static Result<Expanded> parseGraph(matjson::Value const& json, std::string const& mod) {
        if (!json.isObject()) return Err("root is not an object");
        GEODE_UNWRAP(checkFields(json, {"passes", "aliases"}));
        if (!json["passes"].isArray()) return Err("passes is not an array");
        std::vector<vfx::Pass> passes;
        for (auto const& item : json["passes"]) {
            auto label = passLabel(item["name"].asString().unwrapOr(""), passes.size());
            GEODE_UNWRAP_INTO(auto pass, readJsonPass(item, mod).mapErr([&](auto const& e) {
                return fmt::format("pass {}: {}", label, e);
            }));
            passes.push_back(std::move(pass));
        }
        GEODE_UNWRAP_INTO(auto graph, expandPasses(passes, mod));
        if (json.contains("aliases")) GEODE_UNWRAP(readAliases(json["aliases"], graph));
        return Ok(std::move(graph));
    }

    static Result<Expanded> readGraph(std::string const& name, std::string const& file) {
        auto path = CCFileUtils::get()->fullPathForFilename(file.c_str(), true);
        GEODE_UNWRAP_INTO(auto json, readJsonFile(path));
        return parseGraph(json, std::string(modOf(name))).mapErr([&](auto const& e) {
            return fmt::format("{}: {}", path, e);
        });
    }

    Result<Expanded> expandGraph(std::string const& name, std::string const& file) {
        auto cached = graphCache.find(name);
        if (cached != graphCache.end()) {
            for (auto const& pass : cached->second.passes) {
                GEODE_UNWRAP(compiled(pass.shader));
            }
            return Ok(cached->second);
        }
        GEODE_UNWRAP_INTO(auto graph, readGraph(name, file));
        return Ok(graphCache.emplace(name, std::move(graph)).first->second);
    }

    Result<Expanded> expandPasses(std::vector<vfx::Pass> const& passes, std::string const& mod) {
        if (passes.empty()) return Err("no passes");
        Expanded out;
        for (size_t i = 0; i < passes.size(); i++) {
            GEODE_UNWRAP(readPass(passes[i], i, passes.size(), mod, out).mapErr([&](auto const& e) {
                return fmt::format("pass {}: {}", passLabel(passes[i].name, i), e);
            }));
        }
        for (size_t i = 0; i < passes.size(); i++) {
            GEODE_UNWRAP(readPrev(passes[i], out.passes, i).mapErr([&](auto const& e) {
                return fmt::format("pass {}: {}", passLabel(passes[i].name, i), e);
            }));
        }
        return Ok(std::move(out));
    }
} // namespace imeslib
