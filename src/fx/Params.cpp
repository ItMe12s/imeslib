#include "fx/Params.hpp"

#include "fx/Registry.hpp"
#include "render/Capture.hpp"
#include "render/Gl.hpp"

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
    static GLint laneCount(GLenum type) {
        switch (type) {
            case GL_FLOAT: return 1;
            case GL_FLOAT_VEC2: return 2;
            case GL_FLOAT_VEC3: return 3;
            case GL_FLOAT_VEC4: return 4;
            default: return 0;
        }
    }

    bool fits(Uniform const& u, vfx::Value const& value) {
        return std::visit(
            [&](auto const& v) {
                using T = std::decay_t<decltype(v)>;
                if constexpr (std::is_same_v<T, std::vector<float>>) return laneCount(u.type) > 0;
                GLenum type = GL_SAMPLER_2D;
                if constexpr (std::is_same_v<T, bool>) type = GL_BOOL;
                else if constexpr (std::is_same_v<T, int>) type = GL_INT;
                else if constexpr (std::is_same_v<T, float>) type = GL_FLOAT;
                else if constexpr (std::is_same_v<T, CCPoint>) type = GL_FLOAT_VEC2;
                else if constexpr (std::is_same_v<T, std::array<float, 3>>) type = GL_FLOAT_VEC3;
                else if constexpr (std::is_same_v<T, std::array<float, 4>>) type = GL_FLOAT_VEC4;
                else if constexpr (std::is_same_v<T, ccColor4F>) type = GL_FLOAT_VEC4;
                return u.type == type && u.size == 1;
            },
            value
        );
    }

    static void zero(Uniform const& u) {
        static std::vector<GLfloat> floats;
        static std::vector<GLint> ints;
        static std::vector<GLint> samplers;
        auto count = static_cast<size_t>(u.size);
        auto lanes = [&](size_t n) {
            if (floats.size() < count * n) floats.resize(count * n);
            return floats.data();
        };
        switch (u.type) {
            case GL_FLOAT: glUniform1fv(u.location, u.size, lanes(1)); break;
            case GL_FLOAT_VEC2: glUniform2fv(u.location, u.size, lanes(2)); break;
            case GL_FLOAT_VEC3: glUniform3fv(u.location, u.size, lanes(3)); break;
            case GL_FLOAT_VEC4: glUniform4fv(u.location, u.size, lanes(4)); break;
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
                    if (lanes == 1) glUniform1fv(u.location, count, v.data());
                    else if (lanes == 2) glUniform2fv(u.location, count, v.data());
                    else if (lanes == 3) glUniform3fv(u.location, count, v.data());
                    else glUniform4fv(u.location, count, v.data());
                }
            },
            value
        );
        return true;
    }

    // Defaults
    std::optional<vfx::Value> defaultValue(Uniform const& u) {
        auto count = static_cast<size_t>(u.size);
        switch (u.type) {
            case GL_BOOL: return vfx::Value(false);
            case GL_INT: return vfx::Value(0);
            case GL_FLOAT:
                if (count == 1) return vfx::Value(0.f);
                return vfx::Value(std::vector<float>(count));
            case GL_FLOAT_VEC2:
                if (count == 1) return vfx::Value(CCPoint{});
                return vfx::Value(std::vector<float>(count * 2));
            case GL_FLOAT_VEC3:
                if (count == 1) return vfx::Value(std::array<float, 3>{});
                return vfx::Value(std::vector<float>(count * 3));
            case GL_FLOAT_VEC4:
                if (count == 1) return vfx::Value(std::array<float, 4>{});
                return vfx::Value(std::vector<float>(count * 4));
            case GL_SAMPLER_2D:
                if (count == 1) return vfx::Value(vfx::Texture{Ref<CCTexture2D>{}});
                return std::nullopt;
            default: return std::nullopt;
        }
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
                        if (!v) return;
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
            slot.textures[key] = {texture, rect};
        }
        refreshCapture();
    }

    std::optional<std::pair<size_t, std::string_view>> paramTarget(
        Slot const& slot, std::string_view key
    ) {
        if (slot.steps.size() == 1) return std::pair{size_t{0}, key};
        auto dot = key.find('.');
        if (dot == std::string_view::npos) return std::nullopt;
        auto pass = std::ranges::find(slot.passes, key.substr(0, dot), &PassInfo::name);
        if (pass == slot.passes.end()) return std::nullopt;
        return std::pair{static_cast<size_t>(pass - slot.passes.begin()), key.substr(dot + 1)};
    }

    static void bindTexture(Slot const& slot, std::string const& key, Uniform const& u, GLint& unit) {
        auto sampler = slot.textures.find(key);
        GLuint texture = 0;
        if (sampler != slot.textures.end()) {
            auto const& view = sampler->second.view;
            auto const& output = sampler->second.output;
            auto self = output && output->id == handleOf(slot).id && output->gen == slot.gen;
            if (self) warnOnce(slot, "reads its own output, use u_prev for", key);
            texture = view ? gameViewTexture(view->hud) :
                self       ? 0 :
                output     ? fxOutputTexture(*output) :
                             sampler->second.texture->getName();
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
        glUniform1i(u.location, unit);
        unit++;
        if (u.rect != -1) glUniform4fv(u.rect, 1, sampler->second.rect.data());
    }

    // Bind
    GLint uploadParams(Slot const& slot, Program const& program, size_t step) {
        GLint unit = program.builtins.prev == -1 ? prevUnit : prevUnit + 1;
        if (!program.material) bindClearTexture();
        static std::vector<std::tuple<std::string_view, std::string const*, vfx::Value const*>> own;
        own.clear();
        for (auto const& [key, value] : slot.params) {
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
