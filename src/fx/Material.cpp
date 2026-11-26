#include "fx/Material.hpp"

#include "fx/Params.hpp"
#include "shader/Loader.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <map>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // State
    struct Binding {
        WeakRef<CCNode> node;
        vfx::Fx fx;
        Ref<CCGLProgram> original;
    };

    static std::map<std::string, std::vector<MaterialProgram>> pool;
    static std::vector<Binding> bindings;

    static void dropProgram(MaterialProgram& material, bool deleteNames);

    static void pruneBindings() {
        std::erase_if(bindings, [](Binding const& binding) {
            return !binding.node.lock();
        });
    }

    static std::vector<Binding>::iterator findBinding(CCNode* node) {
        return std::ranges::find_if(bindings, [&](Binding const& binding) {
            return binding.node.lock().data() == node;
        });
    }

    // Programs
    static MaterialProgram wrap(Program program) {
        auto cc = new CCGLProgram();
        cc->autorelease();
        cc->m_uProgram = program.name;
        cc->updateUniforms();
        return {cc, std::move(program)};
    }

    Result<MaterialProgram> takeMaterial(std::string const& shader) {
        auto& pooled = pool[shader];
        if (!pooled.empty()) {
            auto material = std::move(pooled.back());
            pooled.pop_back();
            return Ok(std::move(material));
        }
        GEODE_UNWRAP_INTO(auto program, compileFile(registry.at(shader).file, shader));
        auto material = wrap(std::move(program));
        material.loads = registry.at(shader).loads;
        return Ok(std::move(material));
    }

    // Binding
    bool applyMaterial(vfx::Fx fx, Slot& slot, CCNode* node) {
        if (!node) return false;
        pruneBindings();
        auto sprite = typeinfo_cast<CCSprite*>(node);
        if (sprite && sprite->getBatchNode()) {
            warnOnce(slot, "material can't draw a batched sprite", "node");
            return false;
        }
        auto bound = findBinding(node);
        auto previous = bound == bindings.end() ? nullptr : find(bound->fx);
        auto current = node->getShaderProgram();
        auto ours = previous && previous->material && current == previous->material->cc.data();
        auto stock =
            CCShaderCache::sharedShaderCache()->programForKey(kCCShader_PositionTextureColor);
        if (current != stock && !ours) {
            warnOnce(slot, "material needs the default sprite program on", "node");
            return false;
        }
        if (bound == bindings.end()) bindings.push_back({node, fx, current});
        else {
            if (previous && previous != &slot) {
                std::erase_if(previous->targets, [&](vfx::Target const& target) {
                    auto material = std::get_if<vfx::Material>(&target);
                    return material && material->node.lock().data() == node;
                });
                warnOnce(slot, "material replaced another fx on", "node");
            }
            bound->fx = fx;
            if (!ours) bound->original = current;
        }
        node->setShaderProgram(slot.material->cc.data());
        return true;
    }

    void restoreMaterial(vfx::Fx fx, Slot const& slot, CCNode* node) {
        auto bound = std::ranges::find_if(bindings, [&](Binding const& binding) {
            return binding.fx.id == fx.id && binding.fx.gen == fx.gen &&
                binding.node.lock().data() == node;
        });
        if (bound == bindings.end()) return;
        if (node && node->getShaderProgram() == slot.material->cc.data())
            node->setShaderProgram(bound->original.data());
        bindings.erase(bound);
    }

    void releaseMaterial(vfx::Fx fx, Slot& slot) {
        if (!slot.material) return;
        pruneBindings();
        for (auto const& target : slot.targets) {
            if (auto material = std::get_if<vfx::Material>(&target))
                restoreMaterial(fx, slot, material->node.lock().data());
        }
        if (slot.material->program.name) {
            if (slot.material->loads == registry.at(slot.steps[0]).loads)
                pool[slot.steps[0]].push_back(std::move(*slot.material));
            else dropProgram(*slot.material, true);
        }
        slot.material.reset();
    }

    // Upload
    void uploadMaterial(Slot const& slot) {
        if (!slot.material || !slot.material->program.name) return;
        auto const& program = slot.material->program;
        ccGLUseProgram(program.name);
        uploadParams(slot, program, 0);
        auto const& builtins = program.builtins;
        if (builtins.time != -1) glUniform1f(builtins.time, slot.time);
        if (builtins.delta != -1) glUniform1f(builtins.delta, slot.delta);
        if (builtins.intensity != -1)
            glUniform1f(builtins.intensity, slot.suppressed ? 0.f : slot.fade);
    }

    // Context loss
    static void dropProgram(MaterialProgram& material, bool deleteNames) {
        if (deleteNames && material.cc->m_uProgram) ccGLDeleteProgram(material.cc->m_uProgram);
        material.cc->reset();
        material.program.name = 0;
    }

    void dropMaterials(bool deleteNames) {
        for (auto& slot : slots) {
            if (slot.alive && slot.material) dropProgram(*slot.material, deleteNames);
        }
        for (auto& [shader, programs] : pool) {
            for (auto& material : programs)
                dropProgram(material, deleteNames);
        }
        pool.clear();
    }

    void flushMaterials(std::string const& shader) {
        auto found = pool.find(shader);
        if (found == pool.end()) return;
        for (auto& material : found->second)
            dropProgram(material, true);
        pool.erase(found);
    }

    void rebuildMaterials() {
        for (auto& slot : slots) {
            if (!slot.alive || !slot.material) continue;
            auto const& shader = slot.steps[0];
            auto compiled = compileFile(registry.at(shader).file, shader);
            if (!compiled) log::error("{}", compiled.unwrapErr());
            auto program = std::move(compiled).unwrapOr(Program{});
            if (program.name) {
                slot.material->cc->m_uProgram = program.name;
                slot.material->cc->updateUniforms();
                slot.material->program = std::move(program);
                slot.material->loads = registry.at(shader).loads;
                uploadMaterial(slot);
                continue;
            }
            vfx::Fx fx{static_cast<uint32_t>(&slot - slots.data()) + 1, slot.gen};
            for (auto const& target : slot.targets) {
                if (auto material = std::get_if<vfx::Material>(&target))
                    restoreMaterial(fx, slot, material->node.lock().data());
            }
        }
    }
} // namespace imeslib
