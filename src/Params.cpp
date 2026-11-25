#include "Gl.hpp"
#include "Registry.hpp"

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
    static bool upload(Uniform const& u, vfx::Value const& value) {
        return std::visit(
            [&](auto const& v) {
                using T = std::decay_t<decltype(v)>;
                if constexpr (std::is_same_v<T, bool>) {
                    if (u.type != GL_BOOL || u.size != 1) return false;
                    glUniform1i(u.location, v);
                    return true;
                }
                else if constexpr (std::is_same_v<T, int>) {
                    if (u.type != GL_INT || u.size != 1) return false;
                    glUniform1i(u.location, v);
                    return true;
                }
                else if constexpr (std::is_same_v<T, float>) {
                    if (u.type != GL_FLOAT || u.size != 1) return false;
                    glUniform1f(u.location, v);
                    return true;
                }
                else if constexpr (std::is_same_v<T, CCPoint>) {
                    if (u.type != GL_FLOAT_VEC2 || u.size != 1) return false;
                    glUniform2f(u.location, v.x, v.y);
                    return true;
                }
                else if constexpr (std::is_same_v<T, std::array<float, 3>>) {
                    if (u.type != GL_FLOAT_VEC3 || u.size != 1) return false;
                    glUniform3fv(u.location, 1, v.data());
                    return true;
                }
                else if constexpr (std::is_same_v<T, std::array<float, 4>>) {
                    if (u.type != GL_FLOAT_VEC4 || u.size != 1) return false;
                    glUniform4fv(u.location, 1, v.data());
                    return true;
                }
                else if constexpr (std::is_same_v<T, ccColor4F>) {
                    if (u.type != GL_FLOAT_VEC4 || u.size != 1) return false;
                    glUniform4f(u.location, v.r, v.g, v.b, v.a);
                    return true;
                }
                else if constexpr (std::is_same_v<T, std::vector<float>>) {
                    if (u.type == GL_FLOAT) {
                        auto count = std::min(u.size, static_cast<GLint>(v.size()));
                        if (count > 0) glUniform1fv(u.location, count, v.data());
                        return true;
                    }
                    if (u.type == GL_FLOAT_VEC4) {
                        auto count = std::min(u.size, static_cast<GLint>(v.size() / 4));
                        if (count > 0) glUniform4fv(u.location, count, v.data());
                        return true;
                    }
                    return false;
                }
                else {
                    return u.type == GL_SAMPLER_2D && u.size == 1;
                }
            },
            value
        );
    }

    static void zero(Uniform const& u) {
        static std::vector<GLfloat> floats;
        static std::vector<GLint> ints;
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
                glUniform1iv(u.location, u.size, std::vector<GLint>(count, clearUnit).data());
                break;
            default: break;
        }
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
            case GL_FLOAT_VEC2: return vfx::Value(CCPoint{});
            case GL_FLOAT_VEC3: return vfx::Value(std::array<float, 3>{});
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
                    else {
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
                },
                *spec
            );
            if (!texture) continue;
            if (!std::holds_alternative<vfx::Frame>(*spec))
                rect = {0.f, texture->getMaxT(), texture->getMaxS(), -texture->getMaxT()};
            slot.textures[key] = {texture, rect};
        }
    }

    std::optional<std::pair<size_t, std::string_view>> paramTarget(
        Slot const& slot, std::string_view key
    ) {
        if (slot.steps.size() == 1) return std::pair{size_t{0}, key};
        auto dot = key.find('.');
        if (dot == std::string_view::npos) return std::nullopt;
        auto index = numFromString<size_t>(key.substr(0, dot)).unwrapOr(slot.steps.size());
        if (index >= slot.steps.size()) return std::nullopt;
        return std::pair{index, key.substr(dot + 1)};
    }

    static void bindTexture(
        Slot const& slot, Program const& program, std::string const& key, std::string_view name,
        Uniform const& u, GLint& unit
    ) {
        auto sampler = slot.textures.find(key);
        if (sampler == slot.textures.end()) {
            glUniform1i(u.location, clearUnit);
            return;
        }
        if (unit >= inputUnit) {
            warnOnce(slot, "no texture unit for", key);
            glUniform1i(u.location, clearUnit);
            return;
        }
        ccGLBindTexture2DN(unit, sampler->second.texture->getName());
        glUniform1i(u.location, unit);
        unit++;
        auto rect = program.uniforms.find(std::string(name) + "_rect");
        if (rect != program.uniforms.end() && rect->second.type == GL_FLOAT_VEC4 &&
            rect->second.size == 1)
            glUniform4fv(rect->second.location, 1, sampler->second.rect.data());
    }

    // Bind
    void uploadParams(Slot const& slot, Program const& program, size_t step) {
        GLint unit = program.builtins.prev == -1 ? prevUnit : prevUnit + 1;
        bindClearTexture();
        std::vector<std::tuple<std::string_view, std::string const*, vfx::Value const*>> own;
        for (auto const& [key, value] : slot.params) {
            auto target = paramTarget(slot, key);
            if (!target) warnOnce(slot, "unknown uniform", key);
            else if (target->first == step) own.emplace_back(target->second, &key, &value);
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
                bindTexture(slot, program, *key, name, uniform->second, unit);
        }
    }
} // namespace imeslib
