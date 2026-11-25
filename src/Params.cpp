#include "Registry.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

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
                    return u.type == GL_SAMPLER_2D;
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
            default: break;
        }
    }

    void uploadParams(Slot const& slot, Program const& program) {
        static std::set<std::pair<uint64_t, std::string>> warned;
        auto const& id = slot.owner->getID();
        for (auto const& [name, uniform] : program.uniforms) {
            if (!std::ranges::contains(slot.params, name, &vfx::Params::value_type::first))
                zero(uniform);
        }
        for (auto const& [key, value] : slot.params) {
            auto uniform = program.uniforms.find(key);
            if (uniform == program.uniforms.end()) {
                if (warned.emplace(slot.created, key).second)
                    log::warn("{} ({}): unknown uniform {}", slot.shader, id, key);
            }
            else if (!upload(uniform->second, value)) {
                if (warned.emplace(slot.created, key).second)
                    log::warn("{} ({}): type mismatch on {}", slot.shader, id, key);
            }
        }
    }
} // namespace imeslib
