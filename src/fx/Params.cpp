#include "fx/Params.hpp"

#include "fx/Slot.hpp"
#include "render/Capture.hpp"
#include "render/Gl.hpp"
#include "shader/Uniform.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Upload
    static void setFloats(GLint location, GLint lanes, GLsizei count, GLfloat const* data) {
        switch (lanes) {
            case 1: glUniform1fv(location, count, data); break;
            case 2: glUniform2fv(location, count, data); break;
            case 3: glUniform3fv(location, count, data); break;
            case 4: glUniform4fv(location, count, data); break;
            default: break;
        }
    }

    static void zero(Uniform const& u) {
        static std::vector<GLfloat> floats;
        static std::vector<GLint> ints;
        static std::vector<GLint> samplers;
        auto count = static_cast<size_t>(u.size);
        if (auto lanes = laneCount(u.type)) {
            if (floats.size() < count * 4) floats.resize(count * 4);
            return setFloats(u.location, lanes, u.size, floats.data());
        }
        switch (u.type) {
            case GL_BOOL:
            case GL_INT:
                if (ints.size() < count) ints.resize(count);
                glUniform1iv(u.location, u.size, ints.data());
                break;
            case GL_SAMPLER_2D:
                if (samplers.size() < count) samplers.resize(count, clearUnit);
                glUniform1iv(u.location, u.size, samplers.data());
                break;
            default: break;
        }
    }

    static bool upload(Uniform const& u, vfx::Value const& value) {
        if (!fits(u, value)) return false;
        std::visit(
            [&](auto const& v) {
                using T = std::decay_t<decltype(v)>;
                if constexpr (std::is_same_v<T, bool> || std::is_same_v<T, int>)
                    glUniform1i(u.location, v);
                else if constexpr (std::is_same_v<T, float>) glUniform1f(u.location, v);
                else if constexpr (std::is_same_v<T, CCPoint>) glUniform2f(u.location, v.x, v.y);
                else if constexpr (std::is_same_v<T, std::array<float, 3>>)
                    glUniform3fv(u.location, 1, v.data());
                else if constexpr (std::is_same_v<T, std::array<float, 4>>)
                    glUniform4fv(u.location, 1, v.data());
                else if constexpr (std::is_same_v<T, ccColor4F>)
                    glUniform4f(u.location, v.r, v.g, v.b, v.a);
                else if constexpr (std::is_same_v<T, std::vector<float>>) {
                    auto lanes = laneCount(u.type);
                    auto count = std::min(u.size, static_cast<GLint>(v.size() / lanes));
                    if (count < u.size) zero(u);
                    if (count <= 0) return;
                    setFloats(u.location, lanes, count, v.data());
                }
            },
            value
        );
        return true;
    }

    // Filters
    struct Filtered {
        GLint unit;
        std::array<GLint, 2> base;
    };

    static std::vector<Filtered> filtered;

    static void setFilter(GLint unit, std::array<GLint, 2> const& filter) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter[0]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter[1]);
        glActiveTexture(GL_TEXTURE0);
    }

    static std::array<GLint, 2> queryFilter(GLuint texture) {
        std::array<GLint, 2> filter = {};
        ccGLBindTexture2DN(0, texture);
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, &filter[0]);
        glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, &filter[1]);
        return filter;
    }

    Uniform const* uniformOf(Slot const& slot, std::string_view key) {
        auto target = paramTarget(slot, key);
        if (!target) return nullptr;
        auto const& uniforms = slot.passes[target->first].program->uniforms;
        auto uniform = uniforms.find(target->second);
        return uniform == uniforms.end() ? nullptr : &uniform->second;
    }

    void restoreFilters() {
        for (auto const& [unit, base] : filtered)
            setFilter(unit, base);
        filtered.clear();
    }

    // Textures
    void resolveTextures(Slot& slot) {
        slot.textures.clear();
        for (auto const& [key, value] : slot.params) {
            auto const* spec = std::get_if<vfx::Texture>(&value);
            if (!spec) continue;
            Ref<CCTexture2D> texture;
            std::array<float, 4> rect = {};
            std::visit(
                [&](auto const& v) {
                    using T = std::decay_t<decltype(v)>;
                    if constexpr (std::is_same_v<T, Ref<CCTexture2D>>) {
                        texture = v;
                    }
                    else if constexpr (std::is_same_v<T, vfx::File>) {
                        texture = CCTextureCache::get()->addImage(v.path.string().c_str(), false);
                        if (!texture) return warnOnce(slot, "texture not found", key);
                    }
                    else if constexpr (std::is_same_v<T, vfx::Frame>) {
                        auto frame = CCSpriteFrameCache::get()->spriteFrameByName(v.name.c_str());
                        if (!frame || frame->isUsingFallback())
                            return warnOnce(slot, "frame not found", key);
                        if (frame->isRotated()) return warnOnce(slot, "rotated frame", key);
                        texture = frame->getTexture();
                        auto r = frame->getRectInPixels();
                        auto w = static_cast<float>(texture->getPixelsWide());
                        auto h = static_cast<float>(texture->getPixelsHigh());
                        rect = {
                            r.origin.x / w,
                            (r.origin.y + r.size.height) / h,
                            r.size.width / w,
                            -r.size.height / h,
                        };
                    }
                    else if constexpr (std::is_same_v<T, vfx::GameView>)
                        slot.textures[key] = {{}, {0.f, 0.f, 1.f, 1.f}, v};
                    else if constexpr (std::is_same_v<T, vfx::FxOutput>)
                        slot.textures[key] = {{}, {0.f, 0.f, 1.f, 1.f}, {}, v};
                },
                *spec
            );
            if (!texture) continue;
            if (!std::holds_alternative<vfx::Frame>(*spec))
                rect = {0.f, texture->getMaxT(), texture->getMaxS(), -texture->getMaxT()};
            auto& sampler = slot.textures[key] = {texture, rect};
            auto uniform = uniformOf(slot, key);
            if (uniform && uniform->filter) sampler.base = queryFilter(texture->getName());
        }
        refreshCapture();
    }

    // Targets
    std::optional<std::pair<size_t, std::string_view>> paramTarget(
        Slot const& slot, std::string_view key
    ) {
        if (slot.passes.size() == 1) return std::pair{size_t{0}, key};
        auto dot = key.find('.');
        if (dot == std::string_view::npos) return std::nullopt;
        auto pass = std::ranges::find(slot.passes, key.substr(0, dot), &PassInfo::name);
        if (pass == slot.passes.end()) return std::nullopt;
        return std::pair{static_cast<size_t>(pass - slot.passes.begin()), key.substr(dot + 1)};
    }

    // Bind
    static void bindTexture(Slot const& slot, std::string const& key, Uniform const& u, GLint& unit) {
        auto sampler = slot.textures.find(key);
        GLuint texture = 0;
        if (sampler != slot.textures.end()) {
            auto const& view = sampler->second.view;
            auto const& output = sampler->second.output;
            auto self = output && output->id == handleOf(slot).id && output->gen == slot.gen;
            if (self) warnOnce(slot, "reads its own output, use u_prev for", key);
            if (view) texture = gameViewTexture(view->hud);
            else if (self) texture = 0;
            else if (output) texture = fxOutputTexture(*output);
            else texture = sampler->second.texture->getName();
        }
        if (!texture) {
            glUniform1i(u.location, clearUnit);
            return;
        }
        if (unit >= inputUnit) {
            warnOnce(slot, "no texture unit for", key);
            glUniform1i(u.location, clearUnit);
            return;
        }
        ccGLBindTexture2DN(unit, texture);
        if (u.filter) {
            auto const& cocos = sampler->second.texture;
            if (!cocos) warnOnce(slot, "filter needs a cocos texture on", key);
            else {
                auto mipmaps = cocos->hasMipmaps();
                GLint min = u.filter == GL_NEAREST ?
                    (mipmaps ? GL_NEAREST_MIPMAP_NEAREST : GL_NEAREST) :
                    (mipmaps ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR);
                std::array<GLint, 2> wanted = {min, static_cast<GLint>(u.filter)};
                if (sampler->second.base[0] && wanted != sampler->second.base) {
                    setFilter(unit, wanted);
                    filtered.push_back({unit, sampler->second.base});
                }
            }
        }
        glUniform1i(u.location, unit);
        unit++;
        glUniform4fv(u.rect, 1, sampler->second.rect.data());
    }

    GLint uploadParams(Slot const& slot, Program const& program, size_t step) {
        GLint unit = program.builtins.prev == -1 ? prevUnit : prevUnit + 1;
        if (!program.material) bindClearTexture();
        static std::vector<std::tuple<std::string_view, std::string const*, vfx::Value const*>> own;
        own.clear();
        for (auto const& [key, value] : slot.params) {
            if (slot.aliases.contains(key)) continue;
            auto target = paramTarget(slot, key);
            if (!target) warnOnce(slot, "unknown uniform", key);
            else if (target->first != step) continue;
            else if (
                std::ranges::contains(
                    slot.passes[step].inputs, target->second, &std::pair<std::string, size_t>::first
                )
            )
                warnOnce(slot, "graph input can't be set", key);
            else own.emplace_back(target->second, &key, &value);
        }
        for (auto const& [name, uniform] : program.uniforms) {
            if (!std::ranges::contains(own, name, [](auto const& p) {
                    return std::get<0>(p);
                }))
                zero(uniform);
        }
        for (auto const& [name, key, value] : own) {
            auto uniform = program.uniforms.find(name);
            if (uniform == program.uniforms.end()) warnOnce(slot, "unknown uniform", *key);
            else if (!upload(uniform->second, *value)) {
                warnOnce(slot, "type mismatch on", *key);
                zero(uniform->second);
            }
            else if (std::holds_alternative<vfx::Texture>(*value))
                bindTexture(slot, *key, uniform->second, unit);
        }
        return unit;
    }
} // namespace imeslib

// Hooks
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
