#define GEODE_DEFINE_EVENT_EXPORTS
#include "fx/Material.hpp"
#include "fx/Params.hpp"
#include "fx/Slot.hpp"
#include "fx/Tween.hpp"
#include "render/Capture.hpp"
#include "render/Context.hpp"
#include "shader/Graph.hpp"
#include "shader/Loader.hpp"
#include "shader/Registry.hpp"
#include "shader/Uniform.hpp"
#include "vfx.hpp"

#include <algorithm>
#include <functional>
#include <ranges>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

using namespace geode::prelude;

namespace imeslib {

    // Helpers
    static bool firstTime(std::string_view scope, std::string_view a, std::string_view b = {}) {
        static std::set<std::tuple<std::string, std::string, std::string>, std::less<>> seen;
        if (seen.contains(std::tuple{scope, a, b})) return false;
        seen.emplace(scope, a, b);
        return true;
    }

    static Slot* findOrWarn(vfx::Fx fx, char const* function) {
        auto slot = find(fx);
        if (!slot && firstTime(fmt::format("#{} gen {}", fx.id, fx.gen), function))
            log::warn("{} called with an invalid fx #{} gen {}", function, fx.id, fx.gen);
        return slot;
    }

    static Slot* paramSlot(vfx::Param param, char const* function) {
        auto slot = findOrWarn(param.fx, function);
        return slot && param.index > 0 && param.index <= slot->params.size() ? slot : nullptr;
    }

    static std::vector<uint32_t> aliasTargets(Slot const& slot, uint32_t index) {
        std::vector<uint32_t> targets;
        auto alias = slot.aliases.find(slot.params[index - 1].first);
        if (alias == slot.aliases.end()) return targets;
        for (auto const& key : alias->second) {
            auto found = std::ranges::find(slot.params, key, &vfx::Params::value_type::first);
            targets.push_back(static_cast<uint32_t>(found - slot.params.begin() + 1));
        }
        return targets;
    }

    void warnOnce(Slot const& slot, std::string_view what, std::string_view key) {
        auto scope = fmt::format(
            "{} ({})", slot.passes | std::views::transform(&PassInfo::shader), slot.owner->getID()
        );
        if (firstTime(scope, what, key)) log::warn("{}: {} {}", scope, what, key);
    }

    static void sendState(vfx::Fx fx, vfx::State state) {
        vfx::StateEvent(vfx::detail::key(fx)).send(state);
    }

    void destroyFx(vfx::Fx fx) {
        auto slot = find(fx);
        if (!slot) return;
        releaseMaterial(fx, *slot);
        *slot = {.gen = slot->gen + 1};
        refreshCapture();
        sendState(fx, vfx::State::Destroyed);
    }

    static void setShown(vfx::Fx fx, bool shown, vfx::TweenInfo info, char const* function) {
        auto slot = findOrWarn(fx, function);
        if (!slot) return;
        auto changed = slot->shown != shown;
        slot->shown = shown;
        vfx::Value fade = slot->fade;
        slot->fadeTween = makeTween(fade, shown ? 1.f : 0.f, info);
        slot->fade = std::get<float>(fade);
        uploadMaterial(*slot);
        refreshCapture();
        if (changed) sendState(fx, shown ? vfx::State::Shown : vfx::State::Hidden);
    }

    static bool sameTarget(vfx::Target const& a, vfx::Target const& b) {
        if (a.index() != b.index()) return false;
        auto node = nodeOf(a);
        return !node || node->lock().data() == nodeOf(b)->lock().data();
    }

    // Suppression
    static std::map<uint64_t, std::pair<Mod*, vfx::Filter>> suppressions;
    static uint64_t suppressionCounter = 0;

    static bool matches(Slot const& slot, Mod* caller, vfx::Filter const& filter) {
        return (filter.self && slot.owner == caller) || (filter.others && slot.owner != caller) ||
            std::ranges::contains(filter.mods, slot.owner->getID().view()) ||
            (!slot.graph.empty() && std::ranges::contains(filter.shaders, slot.graph)) ||
            std::ranges::any_of(slot.passes, [&](PassInfo const& pass) {
                   return std::ranges::contains(filter.shaders, pass.shader);
               });
    }

    static void refreshSuppression() {
        std::vector<std::pair<vfx::Fx, bool>> changes;
        for (auto& slot : slots) {
            if (!slot.alive) continue;
            auto suppressed = std::ranges::any_of(suppressions, [&](auto const& entry) {
                return matches(slot, entry.second.first, entry.second.second);
            });
            if (suppressed == slot.suppressed) continue;
            slot.suppressed = suppressed;
            uploadMaterial(slot);
            changes.push_back({handleOf(slot), suppressed});
        }
        if (changes.empty()) return;
        refreshCapture();
        for (auto [fx, suppressed] : changes)
            sendState(fx, suppressed ? vfx::State::Suppressed : vfx::State::Released);
    }

    // Slots
    static Result<vfx::Fx> makeSlot(
        Mod* caller, std::vector<PassInfo> passes, std::string graphName, vfx::ParamInfos infos,
        std::map<std::string, std::vector<std::string>> aliases, vfx::Params params
    ) {
        vfx::Params defaults;
        for (auto& info : infos)
            defaults.emplace_back(std::move(info.name), std::move(info.value));
        std::optional<MaterialProgram> material;
        if (passes[0].program->material) {
            GEODE_UNWRAP_INTO(material, takeMaterial(passes[0].shader));
        }

        static uint64_t counter = 0;
        auto slot = std::ranges::find(slots, false, &Slot::alive);
        if (slot == slots.end()) slot = slots.emplace(slots.end());
        *slot = {
            .passes = std::move(passes),
            .graph = std::move(graphName),
            .owner = caller,
            .params = std::move(defaults),
            .aliases = std::move(aliases),
            .gen = slot->gen,
            .alive = true,
            .created = ++counter,
            .material = std::move(material),
        };
        resolveTextures(*slot);
        auto fx = handleOf(*slot);
        refreshSuppression();
        vfx::detail::set(fx, std::move(params));
        return Ok(fx);
    }

    static Result<vfx::Fx> startPlay(float duration, auto&& create, vfx::Target target) {
        if (!(duration > 0.f)) return Err("play duration must be positive");
        GEODE_UNWRAP_INTO(auto fx, create());
        auto slot = find(fx);
        if (std::holds_alternative<vfx::Material>(target) != slot->material.has_value()) {
            destroyFx(fx);
            return Err("target doesn't match the shader kind");
        }
        slot->lifetime = duration;
        vfx::detail::addTarget(fx, std::move(target));
        vfx::detail::show(fx, {.time = 0.f});
        return Ok(fx);
    }
} // namespace imeslib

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

imeslib::vfx::ParamInfos imeslib::vfx::info(std::string shader) {
    if (reloading) return {};
    auto infos = isGraph(shader) ?
        expandGraph(shader, registry.at(shader).file).map([](Expanded graph) {
            for (auto const& [name, targets] : graph.aliases) {
                auto info = *std::ranges::find(graph.infos, targets[0], &vfx::ParamInfo::name);
                info.name = name;
                graph.infos.push_back(std::move(info));
            }
            return std::move(graph.infos);
        }) :
        compiled(shader).map([](Program const* program) {
            return program->defaults;
        });
    if (!infos && firstTime("info", shader)) log::warn("info {}: {}", shader, infos.unwrapErr());
    return std::move(infos).unwrapOrDefault();
}

std::vector<std::string> imeslib::vfx::list() {
    std::vector<std::string> fx;
    for (size_t i = 0; i < slots.size(); i++) {
        if (slots[i].alive)
            fx.push_back(
                fmt::format(
                    "{} #{} ({}) {} targets {}",
                    slots[i].passes | std::views::transform(&PassInfo::shader),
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
    if (reloading) return Err("GL context is reloading");
    if (isGraph(shader)) {
        GEODE_UNWRAP_INTO(auto graph, expandGraph(shader, registry.at(shader).file));
        return imeslib::makeSlot(
            caller,
            std::move(graph.passes),
            shader,
            std::move(graph.infos),
            std::move(graph.aliases),
            std::move(params)
        );
    }
    GEODE_UNWRAP_INTO(auto program, compiled(shader));
    return imeslib::makeSlot(
        caller,
        {PassInfo{.shader = std::move(shader), .program = program, .name = "0"}},
        {},
        program->defaults,
        {},
        std::move(params)
    );
}

Result<imeslib::vfx::Fx> imeslib::vfx::detail::createGraph(
    Mod* caller, std::vector<Pass> passes, Params params
) {
    if (reloading) return Err("GL context is reloading");
    GEODE_UNWRAP_INTO(auto graph, expandPasses(passes, caller->getID()));
    return imeslib::makeSlot(
        caller, std::move(graph.passes), {}, std::move(graph.infos), {}, std::move(params)
    );
}

Result<imeslib::vfx::Fx> imeslib::vfx::detail::play(
    Mod* caller, std::string shader, Target target, Params params, float duration
) {
    return imeslib::startPlay(
        duration,
        [&] {
            return create(caller, std::move(shader), std::move(params));
        },
        std::move(target)
    );
}

Result<imeslib::vfx::Fx> imeslib::vfx::detail::playGraph(
    Mod* caller, std::vector<Pass> passes, Target target, Params params, float duration
) {
    return imeslib::startPlay(
        duration,
        [&] {
            return createGraph(caller, std::move(passes), std::move(params));
        },
        std::move(target)
    );
}

void imeslib::vfx::detail::destroy(Fx fx) {
    imeslib::destroyFx(fx);
}

bool imeslib::vfx::detail::isValid(Fx fx) {
    return find(fx) != nullptr;
}

void imeslib::vfx::detail::addTarget(Fx fx, Target target) {
    auto slot = findOrWarn(fx, "addTarget");
    if (!slot) return;
    auto material = std::get_if<Material>(&target);
    if ((material != nullptr) != slot->material.has_value()) {
        imeslib::warnOnce(*slot, "target doesn't match the shader kind", "addTarget");
        return;
    }
    if (material && !applyMaterial(fx, *slot, material->node.lock().data())) return;
    auto match = std::ranges::find_if(slot->targets, [&](auto const& t) {
        return sameTarget(t, target);
    });
    if (match == slot->targets.end()) slot->targets.push_back(std::move(target));
    else *match = std::move(target);
    imeslib::refreshCapture();
}

void imeslib::vfx::detail::removeTarget(Fx fx, Target target) {
    auto slot = findOrWarn(fx, "removeTarget");
    if (!slot) return;
    if (auto material = std::get_if<Material>(&target); material && slot->material)
        restoreMaterial(fx, *slot, material->node.lock().data());
    std::erase_if(slot->targets, [&](auto const& t) {
        return sameTarget(t, target);
    });
    imeslib::refreshCapture();
}

void imeslib::vfx::detail::show(Fx fx, TweenInfo fade) {
    setShown(fx, true, fade, "show");
}

void imeslib::vfx::detail::hide(Fx fx, TweenInfo fade) {
    setShown(fx, false, fade, "hide");
}

bool imeslib::vfx::detail::isShown(Fx fx) {
    auto slot = find(fx);
    return slot && slot->shown;
}

void imeslib::vfx::detail::pause(Fx fx) {
    auto slot = findOrWarn(fx, "pause");
    if (!slot || slot->paused) return;
    slot->paused = true;
    sendState(fx, State::Paused);
}

void imeslib::vfx::detail::resume(Fx fx) {
    auto slot = findOrWarn(fx, "resume");
    if (!slot || !slot->paused) return;
    slot->paused = false;
    sendState(fx, State::Resumed);
}

bool imeslib::vfx::detail::isPaused(Fx fx) {
    auto slot = find(fx);
    return slot && slot->paused;
}

bool imeslib::vfx::detail::isSuppressed(Fx fx) {
    auto slot = find(fx);
    return slot && slot->suppressed;
}

void imeslib::vfx::detail::setPersist(Fx fx, bool persist) {
    if (auto slot = findOrWarn(fx, "setPersist")) slot->persist = persist;
}

void imeslib::vfx::detail::setAnchor(Fx fx, WeakRef<GameObject> obj) {
    if (auto slot = findOrWarn(fx, "setAnchor")) slot->anchor = std::move(obj);
}

void imeslib::vfx::detail::setBlend(Fx fx, Blend blend) {
    if (auto slot = findOrWarn(fx, "setBlend")) slot->blend = blend;
}

void imeslib::vfx::detail::setPriority(Fx fx, int priority) {
    if (auto slot = findOrWarn(fx, "setPriority")) slot->priority = priority;
}

void imeslib::vfx::detail::setPriorityAfter(Fx fx, std::string id) {
    if (auto slot = findOrWarn(fx, "setPriorityAfter")) {
        slot->after = std::move(id);
        slot->before.clear();
    }
}

void imeslib::vfx::detail::setPriorityBefore(Fx fx, std::string id) {
    if (auto slot = findOrWarn(fx, "setPriorityBefore")) {
        slot->before = std::move(id);
        slot->after.clear();
    }
}

imeslib::vfx::Param imeslib::vfx::detail::param(Fx fx, std::string key) {
    auto slot = findOrWarn(fx, "param");
    if (!slot) return {};
    auto existing = std::ranges::find(slot->params, key, &vfx::Params::value_type::first);
    if (existing != slot->params.end())
        return {fx, static_cast<uint32_t>(existing - slot->params.begin() + 1)};
    if (slot->aliases.contains(key)) {
        slot->params.emplace_back(std::move(key), Value{});
        return {fx, static_cast<uint32_t>(slot->params.size())};
    }
    auto target = imeslib::paramTarget(*slot, key);
    if (!target) {
        imeslib::warnOnce(*slot, "unknown uniform", key);
        return {};
    }
    auto const& uniforms = slot->passes[target->first].program->uniforms;
    auto uniform = uniforms.find(target->second);
    if (uniform == uniforms.end()) {
        imeslib::warnOnce(*slot, "unknown uniform", key);
        return {};
    }
    auto value = imeslib::defaultValue(uniform->second);
    if (!value) {
        imeslib::warnOnce(*slot, "unsupported uniform", key);
        return {};
    }
    slot->params.emplace_back(std::move(key), *std::move(value));
    return {fx, static_cast<uint32_t>(slot->params.size())};
}

void imeslib::vfx::detail::setParam(Param param, Value value) {
    auto slot = paramSlot(param, "setParam");
    if (!slot) return;
    if (auto targets = imeslib::aliasTargets(*slot, param.index); !targets.empty()) {
        for (auto target : targets)
            setParam({param.fx, target}, value);
        return;
    }
    slot->tweens.erase(param.index);
    auto& current = slot->params[param.index - 1].second;
    auto texture = std::holds_alternative<Texture>(current) || std::holds_alternative<Texture>(value);
    current = std::move(value);
    if (texture) imeslib::resolveTextures(*slot);
    uploadMaterial(*slot);
}

imeslib::vfx::Value imeslib::vfx::detail::getParam(Param param) {
    auto slot = paramSlot(param, "getParam");
    if (!slot) return {};
    auto targets = imeslib::aliasTargets(*slot, param.index);
    return slot->params[(targets.empty() ? param.index : targets[0]) - 1].second;
}

void imeslib::vfx::detail::tween(Param param, Value to, TweenInfo info) {
    auto slot = paramSlot(param, "tween");
    if (!slot) return;
    auto targets = imeslib::aliasTargets(*slot, param.index);
    if (targets.empty()) targets.push_back(param.index);
    for (auto target : targets)
        imeslib::startTween(*slot, target, to, info);
}

void imeslib::vfx::detail::set(Fx fx, Params params) {
    auto slot = findOrWarn(fx, "set");
    if (!slot) return;
    auto texture = false;
    for (auto& [key, value] : params) {
        if (auto alias = slot->aliases.find(key); alias != slot->aliases.end()) {
            Params targets;
            for (auto const& target : alias->second)
                targets.emplace_back(target, value);
            set(fx, std::move(targets));
            continue;
        }
        texture |= std::holds_alternative<Texture>(value);
        auto existing = std::ranges::find(slot->params, key, &vfx::Params::value_type::first);
        if (existing != slot->params.end()) {
            texture |= std::holds_alternative<Texture>(existing->second);
            slot->tweens.erase(static_cast<uint32_t>(existing - slot->params.begin() + 1));
            existing->second = std::move(value);
        }
        else slot->params.emplace_back(std::move(key), std::move(value));
    }
    if (texture) imeslib::resolveTextures(*slot);
    uploadMaterial(*slot);
}

Result<> imeslib::vfx::detail::load(Mod* caller, std::string name, File shader) {
    if (reloading) return Err("GL context is reloading");
    clearGraphCache();
    auto path = shader.path.string();
    auto key = fmt::format("{}/{}", caller->getID(), name);
    auto graph = path.ends_with(".fx.json");
    Program program;
    if (graph) {
        GEODE_UNWRAP(expandGraph(key, path));
    }
    else {
        GEODE_UNWRAP_INTO(program, compileFile(path, key));
    }

    flushMaterials(key);
    auto& entry = registry[key];
    if (entry.program.name) ccGLDeleteProgram(entry.program.name);
    entry = {path, std::move(program), graph, entry.loads + 1};
    return Ok();
}

uint64_t imeslib::vfx::detail::suppress(Mod* caller, Filter filter) {
    auto id = ++imeslib::suppressionCounter;
    imeslib::suppressions.emplace(id, std::pair{caller, std::move(filter)});
    imeslib::refreshSuppression();
    return id;
}

void imeslib::vfx::detail::unsuppress(uint64_t id) {
    if (!imeslib::suppressions.erase(id)) return;
    imeslib::refreshSuppression();
}
