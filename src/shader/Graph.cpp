#include "shader/Graph.hpp"

#include "shader/Loader.hpp"
#include "shader/Registry.hpp"
#include "shader/Sidecar.hpp"
#include "shader/Uniform.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Passes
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
        if (isGraph(shader)) return Err("graphs can't be passes");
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
    static Result<vfx::Pass> readJsonPass(matjson::Value const& json, std::string const& mod) {
        if (!json.isObject()) return Err("not an object");
        GEODE_UNWRAP(
            checkFields(json, {"name", "shader", "scale", "inputs", "params", "filter", "prev"})
        );
        vfx::Pass pass;
        if (json.contains("name")) {
            pass.name = json["name"].asString().unwrapOr("");
            if (pass.name.empty()) return Err("bad name");
        }
        if (!json.contains("shader") || !json["shader"].isString()) return Err("missing shader");
        pass.shader = json["shader"].asString().unwrapOr("");
        if (json.contains("scale")) {
            if (!json["scale"].isNumber()) return Err("scale is not a number");
            pass.scale = json["scale"].asFloat().unwrapOr(0.f);
        }
        if (json.contains("filter")) {
            auto filter = json["filter"].asString().unwrapOr("");
            if (filter == "nearest") pass.nearest = true;
            else if (filter != "linear") return Err("bad filter");
        }
        if (json.contains("prev")) {
            pass.prev = json["prev"].asString().unwrapOr("");
            if (pass.prev.empty()) return Err("bad prev");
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
                if (std::ranges::contains(pass.inputs, key, &std::pair<std::string, std::string>::first))
                    return Err("{}: is a graph input", key);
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
            if (std::ranges::contains(graph.infos, name, &vfx::ParamInfo::name) ||
                graph.aliases.contains(name))
                return Err("alias {}: name is already a param or alias", name);
            if (!item.isArray() || item.size() == 0)
                return Err("alias {}: not a non-empty array", name);
            std::vector<std::string> targets;
            for (auto const& target : item) {
                auto key = target.asString().unwrapOr("");
                auto info = std::ranges::find(graph.infos, key, &vfx::ParamInfo::name);
                if (info == graph.infos.end()) return Err("alias {}: {} is not a param", name, key);
                auto first = std::ranges::find(
                    graph.infos, targets.empty() ? key : targets[0], &vfx::ParamInfo::name
                );
                if (info->value.index() != first->value.index())
                    return Err("alias {}: {} has a different type", name, key);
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

    static Result<Expanded> readGraph(std::string const& name, std::string const& file) {
        auto path = CCFileUtils::get()->fullPathForFilename(file.c_str(), true);
        GEODE_UNWRAP_INTO(auto json, readJsonFile(path));
        if (!json.isObject()) return Err("{}: root is not an object", path);
        if (auto fields = checkFields(json, {"passes", "aliases"}); !fields)
            return Err("{}: {}", path, fields.unwrapErr());
        if (!json["passes"].isArray() || json["passes"].size() == 0)
            return Err("{}: passes is not a non-empty array", path);
        auto mod = std::string(modOf(name));
        std::vector<vfx::Pass> passes;
        for (auto const& item : json["passes"]) {
            auto pass = readJsonPass(item, mod);
            if (!pass) {
                auto label = item.isObject() && item["name"].isString() ?
                    item["name"].asString().unwrapOr("") :
                    std::to_string(passes.size());
                return Err("{}: pass {}: {}", path, label, pass.unwrapErr());
            }
            passes.push_back(std::move(pass).unwrap());
        }
        GEODE_UNWRAP_INTO(auto graph, expandPasses(passes, mod).mapErr([&](auto const& e) {
            return fmt::format("{}: {}", path, e);
        }));
        if (json.contains("aliases")) {
            GEODE_UNWRAP(readAliases(json["aliases"], graph).mapErr([&](auto const& e) {
                return fmt::format("{}: {}", path, e);
            }));
        }
        return Ok(std::move(graph));
    }

    Result<Expanded> expandGraph(std::string const& name, std::string const& file) {
        auto cached = graphCache.find(name);
        if (cached != graphCache.end()) {
            for (auto const& pass : cached->second.passes) {
                if (pass.program->name == 0) GEODE_UNWRAP(compiled(pass.shader));
            }
            return Ok(cached->second);
        }
        GEODE_UNWRAP_INTO(auto graph, readGraph(name, file));
        graphCache[name] = graph;
        return Ok(std::move(graph));
    }

    Result<Expanded> expandPasses(std::vector<vfx::Pass> const& passes, std::string const& mod) {
        if (passes.empty()) return Err("no passes");
        Expanded out;
        auto fail = [&](size_t i, std::string const& why) {
            auto label = passes[i].name.empty() ? std::to_string(i) : passes[i].name;
            return fmt::format("pass {}: {}", label, why);
        };
        for (size_t i = 0; i < passes.size(); i++) {
            auto read = readPass(passes[i], i, passes.size(), mod, out);
            if (!read) return Err(fail(i, read.unwrapErr()));
        }
        for (size_t i = 0; i < passes.size(); i++) {
            auto read = readPrev(passes[i], out.passes, i);
            if (!read) return Err(fail(i, read.unwrapErr()));
        }
        return Ok(std::move(out));
    }
} // namespace imeslib
