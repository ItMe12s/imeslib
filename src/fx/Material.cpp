#include "fx/Material.hpp"

#include "fx/Params.hpp"
#include "shader/Loader.hpp"
#include "shader/Registry.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <array>
#include <map>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // State
    struct Binding {
        WeakRef<CCNode> node;
        vfx::Fx fx;
    };

    static std::map<std::string, std::vector<MaterialProgram>> pool;
    static std::vector<Binding> bindings;

    static void pruneBindings() {
        std::erase_if(bindings, [](Binding const& binding) {
            return !binding.node.lock();
        });
    }

    // Programs
    static void dropProgram(MaterialProgram& material, bool deleteNames) {
        if (deleteNames && material.cc->m_uProgram) ccGLDeleteProgram(material.cc->m_uProgram);
        material.cc->reset();
        material.program.name = 0;
    }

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
        auto const& entry = registry.at(shader);
        GEODE_UNWRAP_INTO(auto program, compileFile(entry.file, shader));
        auto material = wrap(std::move(program));
        material.loads = entry.loads;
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
        auto bound = std::ranges::find_if(bindings, [&](Binding const& binding) {
            return binding.node.lock().data() == node;
        });
        auto previous = bound == bindings.end() ? nullptr : find(bound->fx);
        auto current = node->getShaderProgram();
        auto ours = previous && previous->material && current == previous->material->cc.data();
        auto stock =
            CCShaderCache::sharedShaderCache()->programForKey(kCCShader_PositionTextureColor);
        if (current != stock && !ours) {
            warnOnce(slot, "material needs the default sprite program on", "node");
            return false;
        }
        if (bound == bindings.end()) bindings.push_back({node, fx});
        else {
            if (previous && previous != &slot) {
                std::erase_if(previous->targets, [&](vfx::Target const& target) {
                    auto other = nodeOf(target);
                    return other && other->lock().data() == node;
                });
                warnOnce(slot, "material replaced another fx on", "node");
            }
            bound->fx = fx;
        }
        node->setShaderProgram(slot.material->cc.data());
        return true;
    }

    void restoreMaterial(vfx::Fx fx, Slot const& slot, CCNode* node) {
        auto bound = std::ranges::find_if(bindings, [&](Binding const& binding) {
            return binding.fx == fx && binding.node.lock().data() == node;
        });
        if (bound == bindings.end()) return;
        if (node && node->getShaderProgram() == slot.material->cc.data())
            node->setShaderProgram(
                CCShaderCache::sharedShaderCache()->programForKey(kCCShader_PositionTextureColor)
            );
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
            if (slot.material->loads == registry.at(slot.passes[0].shader).loads)
                pool[slot.passes[0].shader].push_back(std::move(*slot.material));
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
        glUniform1f(builtins.time, slot.time);
        glUniform1f(builtins.delta, slot.delta);
        glUniform1f(builtins.intensity, slot.suppressed ? 0.f : slot.fade);
        glUniform1f(builtins.px, CCDirector::get()->getOpenGLView()->getFrameSize().height / 1080.f);
        std::array<float, 4> uvRect = {0.f, 0.f, 1.f, 1.f};
        auto quad = uvRect;
        for (auto const& target : slot.targets) {
            auto material = std::get_if<vfx::Material>(&target);
            if (!material) continue;
            auto node = material->node.lock();
            auto sprite = typeinfo_cast<CCSprite*>(node.data());
            if (!sprite) continue;
            auto q = sprite->getQuad();
            uvRect = {
                q.bl.texCoords.u,
                q.bl.texCoords.v,
                q.tr.texCoords.u - q.bl.texCoords.u,
                q.tr.texCoords.v - q.bl.texCoords.v,
            };
            quad = {
                q.bl.vertices.x,
                q.bl.vertices.y,
                q.tr.vertices.x - q.bl.vertices.x,
                q.tr.vertices.y - q.bl.vertices.y,
            };
            if (sprite->isTextureRectRotated()) warnOnce(slot, "rotated frame", "u_uvRect");
            break;
        }
        glUniform4fv(builtins.uvRect, 1, uvRect.data());
        glUniform4fv(builtins.quad, 1, quad.data());
    }

    // Context loss
    void dropMaterials(bool deleteNames) {
        for (auto& slot : slots) {
            if (slot.material) dropProgram(*slot.material, deleteNames);
        }
        for (auto& [shader, programs] : pool) {
            for (auto& material : programs)
                dropProgram(material, deleteNames);
        }
        pool.clear();
    }

    void flushMaterials(std::string const& shader) {
        if (auto node = pool.extract(shader)) {
            for (auto& material : node.mapped())
                dropProgram(material, true);
        }
    }

    void rebuildMaterials() {
        for (auto& slot : slots) {
            if (!slot.material) continue;
            auto const& shader = slot.passes[0].shader;
            auto compiled = compileFile(registry.at(shader).file, shader);
            if (compiled) {
                slot.material->program = std::move(compiled).unwrap();
                slot.material->cc->m_uProgram = slot.material->program.name;
                slot.material->cc->updateUniforms();
                slot.material->loads = registry.at(shader).loads;
                uploadMaterial(slot);
                continue;
            }
            log::error("{}", compiled.unwrapErr());
            auto fx = handleOf(slot);
            for (auto const& target : slot.targets) {
                if (auto material = std::get_if<vfx::Material>(&target))
                    restoreMaterial(fx, slot, material->node.lock().data());
            }
        }
    }
} // namespace imeslib
