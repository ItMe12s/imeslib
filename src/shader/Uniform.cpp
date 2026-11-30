#include "shader/Uniform.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <array>
#include <optional>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Types
    struct UniformType {
        GLenum type;
        std::string_view one;
        std::string_view many;
        GLint lanes;
    };

    static constexpr std::array<UniformType, 7> uniformTypes = {{
        {GL_BOOL, "bool", "", 0},
        {GL_INT, "int", "", 0},
        {GL_FLOAT, "float", "floats", 1},
        {GL_FLOAT_VEC2, "vec2", "floats", 2},
        {GL_FLOAT_VEC3, "vec3", "floats", 3},
        {GL_FLOAT_VEC4, "vec4", "floats", 4},
        {GL_SAMPLER_2D, "texture", "", 0},
    }};

    GLint laneCount(GLenum type) {
        auto found = std::ranges::find(uniformTypes, type, &UniformType::type);
        return found == uniformTypes.end() ? 0 : found->lanes;
    }

    std::string_view typeName(Uniform const& u) {
        auto found = std::ranges::find(uniformTypes, u.type, &UniformType::type);
        if (found == uniformTypes.end()) return "";
        return u.size == 1 ? found->one : found->many;
    }

    // Values
    bool fits(Uniform const& u, vfx::Value const& value) {
        return std::visit(
            [&](auto const& v) {
                using T = std::decay_t<decltype(v)>;
                if constexpr (std::is_same_v<T, std::vector<float>>) return laneCount(u.type) > 0;
                else {
                    GLenum type = 0;
                    if constexpr (std::is_same_v<T, bool>) type = GL_BOOL;
                    else if constexpr (std::is_same_v<T, int>) type = GL_INT;
                    else if constexpr (std::is_same_v<T, float>) type = GL_FLOAT;
                    else if constexpr (std::is_same_v<T, CCPoint>) type = GL_FLOAT_VEC2;
                    else if constexpr (std::is_same_v<T, std::array<float, 3>>)
                        type = GL_FLOAT_VEC3;
                    else if constexpr (std::is_same_v<T, std::array<float, 4>>)
                        type = GL_FLOAT_VEC4;
                    else if constexpr (std::is_same_v<T, ccColor4F>) type = GL_FLOAT_VEC4;
                    else if constexpr (std::is_same_v<T, vfx::Texture>) type = GL_SAMPLER_2D;
                    else static_assert(!std::is_same_v<T, T>, "fits: unhandled vfx::Value type");
                    return u.type == type && u.size == 1;
                }
            },
            value
        );
    }

    std::optional<vfx::Value> defaultValue(Uniform const& u) {
        auto count = static_cast<size_t>(u.size);
        if (count > 1) {
            auto lanes = laneCount(u.type);
            if (!lanes) return std::nullopt;
            return vfx::Value(std::vector<float>(count * lanes));
        }
        switch (u.type) {
            case GL_BOOL: return vfx::Value(false);
            case GL_INT: return vfx::Value(0);
            case GL_FLOAT: return vfx::Value(0.f);
            case GL_FLOAT_VEC2: return vfx::Value(CCPoint{});
            case GL_FLOAT_VEC3: return vfx::Value(std::array<float, 3>{});
            case GL_FLOAT_VEC4: return vfx::Value(std::array<float, 4>{});
            case GL_SAMPLER_2D: return vfx::Value(vfx::Texture{Ref<CCTexture2D>{}});
            default: return std::nullopt;
        }
    }
} // namespace imeslib
