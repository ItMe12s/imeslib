#include "shader/Program.hpp"

#include "render/Gl.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <array>
#include <initializer_list>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // Platform
#ifdef GEODE_IS_MOBILE
    constexpr std::string_view version = "#version 100\n";
    constexpr std::string_view precision =
        "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
        "precision highp float;\n"
        "#else\n"
        "precision mediump float;\n"
        "#endif\n";
#else
    constexpr std::string_view version =
        "#version 110\n"
        "#define lowp\n"
        "#define mediump\n"
        "#define highp\n";
    constexpr std::string_view precision = "";
#endif

    // Shader sources
    constexpr std::string_view vertexSource = R"(
        attribute vec4 a_position;
        attribute vec2 a_texCoord;
        varying vec2 v_uv;
        void main() {
            v_uv = a_texCoord;
            gl_Position = a_position;
        }
    )";

    // GLSL ES 1.00 and 1.10 continue at line + 1 after #line, so effect and material code start at line 1 of source 0
    constexpr std::string_view fragmentHeader = R"(
        uniform sampler2D u_scene;
        uniform sampler2D u_input;
        uniform sampler2D u_prev;
        uniform float u_time;
        uniform float u_delta;
        uniform vec2 u_resolution;
        uniform vec2 u_texel;
        uniform vec2 u_sceneTexel;
        uniform bool u_transparent;
        uniform float u_intensity;
        uniform vec2 u_anchor;
        uniform float u_zoom;
        uniform float u_px;
        uniform int u_blend;
        varying vec2 v_uv;
        vec4 straightAlpha(vec4 c) {
            return u_transparent ? vec4(c.rgb / max(c.a, 0.0001), c.a) : c;
        }
        vec4 sceneAt(vec2 uv) {
            return straightAlpha(texture2D(u_scene, uv));
        }
        vec4 prevAt(vec2 uv) {
            return straightAlpha(texture2D(u_prev, uv));
        }
        #line 0 0
    )";

    constexpr std::string_view fragmentMain = R"(
        void main() {
            vec4 scene = sceneAt(v_uv);
            vec4 source = straightAlpha(texture2D(u_input, v_uv));
            vec4 color = source;
            if (u_intensity > 0.0) {
                vec4 e = effect(scene, v_uv);
                vec3 s = source.rgb;
                vec3 rgb = e.rgb;
                if (u_blend == 1) rgb = min(s + e.rgb, 1.0);
                else if (u_blend == 2) rgb = s * e.rgb;
                else if (u_blend == 3) rgb = 1.0 - (1.0 - s) * (1.0 - e.rgb);
                else if (u_blend == 4)
                    rgb = mix(2.0 * s * e.rgb, 1.0 - 2.0 * (1.0 - s) * (1.0 - e.rgb), step(0.5, s));
                else if (u_blend == 5) rgb = max(s, e.rgb);
                else if (u_blend == 6) rgb = min(s, e.rgb);
                else if (u_blend == 7) rgb = max(s - e.rgb, 0.0);
                else if (u_blend == 8) rgb = abs(s - e.rgb);
                else if (u_blend == 9) {
                    vec3 d = mix(((16.0 * s - 12.0) * s + 4.0) * s, sqrt(s), step(0.25, s));
                    vec3 dark = s - (1.0 - 2.0 * e.rgb) * s * (1.0 - s);
                    vec3 light = s + (2.0 * e.rgb - 1.0) * (d - s);
                    rgb = mix(dark, light, step(0.5, e.rgb));
                }
                else if (u_blend == 10)
                    rgb = mix(min(s / max(1.0 - e.rgb, 0.0001), 1.0), vec3(0.0), step(s, vec3(0.0)));
                else if (u_blend == 11)
                    rgb = mix(2.0 * s * e.rgb, 1.0 - 2.0 * (1.0 - s) * (1.0 - e.rgb), step(0.5, e.rgb));
                else if (u_blend == 12) {
                    vec3 w = vec3(0.3, 0.59, 0.11);
                    rgb = e.rgb + dot(s - e.rgb, w);
                    float l = dot(rgb, w);
                    float n = min(min(rgb.r, rgb.g), rgb.b);
                    float x = max(max(rgb.r, rgb.g), rgb.b);
                    if (n < 0.0) rgb = l + (rgb - l) * l / (l - n);
                    if (x > 1.0) rgb = l + (rgb - l) * (1.0 - l) / (x - l);
                }
                color = mix(source, vec4(rgb, e.a), u_intensity);
            }
            gl_FragColor = u_transparent ? vec4(color.rgb * color.a, color.a) : color;
        }
    )";

    constexpr std::string_view materialVertexSource = R"(
        attribute vec4 a_position;
        attribute vec2 a_texCoord;
        attribute vec4 a_color;
        uniform mat4 CC_MVPMatrix;
        varying vec2 v_uv;
        varying vec4 v_color;
        varying vec2 v_local;
        void main() {
            gl_Position = CC_MVPMatrix * a_position;
            v_color = a_color;
            v_uv = a_texCoord;
            v_local = a_position.xy;
        }
    )";

    constexpr std::string_view materialFragmentHeader = R"(
        uniform sampler2D CC_Texture0;
        uniform float u_time;
        uniform float u_delta;
        uniform float u_intensity;
        uniform float u_px;
        uniform vec4 u_uvRect;
        uniform vec4 u_quad;
        varying vec2 v_uv;
        varying vec4 v_color;
        varying vec2 v_local;
        #line 0 0
    )";

    constexpr std::string_view materialFragmentMain = R"(
        void main() {
            vec4 color = v_color * texture2D(CC_Texture0, v_uv);
            if (u_intensity > 0.0) color = mix(color, material(color, v_uv, v_local), u_intensity);
            gl_FragColor = color;
        }
    )";

    constexpr auto builtinUniforms = std::to_array<std::pair<std::string_view, GLint Builtins::*>>({
        {"u_scene", &Builtins::scene},
        {"u_input", &Builtins::input},
        {"u_prev", &Builtins::prev},
        {"u_time", &Builtins::time},
        {"u_delta", &Builtins::delta},
        {"u_resolution", &Builtins::resolution},
        {"u_texel", &Builtins::texel},
        {"u_sceneTexel", &Builtins::sceneTexel},
        {"u_transparent", &Builtins::transparent},
        {"u_intensity", &Builtins::intensity},
        {"u_anchor", &Builtins::anchor},
        {"u_zoom", &Builtins::zoom},
        {"u_px", &Builtins::px},
        {"u_blend", &Builtins::blend},
        {"u_uvRect", &Builtins::uvRect},
        {"u_quad", &Builtins::quad},
    });

    static bool isBuiltin(std::string_view name) {
        return std::ranges::contains(
            builtinUniforms, name, &decltype(builtinUniforms)::value_type::first
        );
    }

    // Compile helpers
    static std::string infoLog(GLuint name, bool shader) {
        GLint length = 0;
        if (shader) glGetShaderiv(name, GL_INFO_LOG_LENGTH, &length);
        else glGetProgramiv(name, GL_INFO_LOG_LENGTH, &length);
        std::string log(length, '\0');
        GLsizei written = 0;
        if (shader) glGetShaderInfoLog(name, length, &written, log.data());
        else glGetProgramInfoLog(name, length, &written, log.data());
        log.resize(written);
        return log;
    }

    static Result<GLuint> compileShader(GLenum type, std::initializer_list<std::string_view> sources) {
        std::vector<GLchar const*> data;
        std::vector<GLint> lengths;
        for (auto source : sources) {
            data.push_back(source.data());
            lengths.push_back(static_cast<GLint>(source.size()));
        }

        auto shader = glCreateShader(type);
        glShaderSource(shader, static_cast<GLsizei>(data.size()), data.data(), lengths.data());
        glCompileShader(shader);

        GLint compiled = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
        if (compiled == GL_TRUE) return Ok(shader);

        auto log = infoLog(shader, true);
        glDeleteShader(shader);
        return Err("{}: {}", type == GL_VERTEX_SHADER ? "vertex" : "fragment", log);
    }

    static std::map<std::string, Uniform, std::less<>> activeUniforms(GLuint program) {
        GLint count = 0;
        GLint maxLength = 0;
        glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &count);
        glGetProgramiv(program, GL_ACTIVE_UNIFORM_MAX_LENGTH, &maxLength);

        std::map<std::string, Uniform, std::less<>> uniforms;
        std::string name(maxLength, '\0');
        for (GLint i = 0; i < count; i++) {
            Uniform uniform;
            GLsizei written = 0;
            glGetActiveUniform(
                program, i, maxLength, &written, &uniform.size, &uniform.type, name.data()
            );
            std::string_view view(name.data(), written);
            if (view.ends_with("[0]")) view.remove_suffix(3);
            auto key = std::string(view);
            uniform.location = glGetUniformLocation(program, key.c_str());
            uniforms.emplace(std::move(key), uniform);
        }
        return uniforms;
    }

    // Limits
    struct Packed {
        int order = 6;
        int width = 1;
        int height = 1;
    };

    // GLSL ES 1.00 appendix A.7
    static constexpr bool packs(std::vector<Packed> items, int rows) {
        std::ranges::sort(items, {}, [](Packed const& p) {
            return std::pair(p.order, -p.height);
        });
        std::vector<std::array<bool, 4>> grid(rows);
        auto fits = [&](int row, int col, Packed const& p) {
            if (row < 0 || row + p.height > rows || col + p.width > 4) return false;
            for (int r = row; r < row + p.height; r++) {
                for (int c = col; c < col + p.width; c++) {
                    if (grid[r][c]) return false;
                }
            }
            return true;
        };
        auto fill = [&](int row, int col, Packed const& p) {
            for (int r = row; r < row + p.height; r++) {
                for (int c = col; c < col + p.width; c++)
                    grid[r][c] = true;
            }
        };

        int next = 0;
        for (auto const& p : items) {
            if (p.width > 1 && fits(next, 0, p)) {
                fill(next, 0, p);
                next += p.height;
                continue;
            }
            if (p.width > 2) return false;
            std::array<int, 2> best = {-1, rows + 1};
            if (p.width == 2) {
                for (int r = rows - p.height; r >= 0 && best[0] < 0; r--) {
                    for (int c = 0; c <= 2 && best[0] < 0; c++) {
                        if (fits(r, c, p)) best = {r, c};
                    }
                }
                if (best[0] < 0) return false;
                fill(best[0], best[1], p);
                continue;
            }
            int column = -1;
            for (int c = 0; c < 4; c++) {
                int free = 0;
                int first = -1;
                for (int r = 0; r < rows; r++) {
                    if (grid[r][c]) continue;
                    free++;
                    if (first < 0) first = r;
                }
                if (free < p.height || !fits(first, c, p) || free - p.height >= best[1]) continue;
                column = c;
                best = {first, free - p.height};
            }
            if (column < 0) return false;
            fill(best[0], column, p);
        }
        return true;
    }

    static_assert(packs(std::vector<Packed>(16, {2, 4, 1}), 16));
    static_assert(!packs(std::vector<Packed>(17, {2, 4, 1}), 16));
    static_assert(packs(std::vector<Packed>(64, {6, 1, 1}), 16));
    static_assert(!packs(std::vector<Packed>(65, {6, 1, 1}), 16));
    static_assert(!packs({{1, 4, 16}, {6, 1, 1}}, 16));
    static_assert(packs(
        {{2, 4, 1}, {3, 3, 3}, {5, 2, 3}, {5, 2, 2}, {5, 2, 1}, {6, 1, 3}, {6, 1, 2}, {6, 1, 1}, {6, 1, 1}},
        8
    ));
    static_assert(!packs(
        {{2, 4, 1},
         {3, 3, 3},
         {5, 2, 3},
         {5, 2, 2},
         {5, 2, 1},
         {6, 1, 3},
         {6, 1, 2},
         {6, 1, 1},
         {6, 1, 1},
         {6, 1, 1}},
        8
    ));

    static Packed shapeOf(GLenum type) {
        switch (type) {
            case GL_FLOAT_MAT4: return {0, 4, 4};
            case GL_FLOAT_MAT2: return {1, 4, 2};
            case GL_FLOAT_VEC4:
            case GL_INT_VEC4:
            case GL_BOOL_VEC4: return {2, 4, 1};
            case GL_FLOAT_MAT3: return {3, 3, 3};
            case GL_FLOAT_VEC3:
            case GL_INT_VEC3:
            case GL_BOOL_VEC3: return {4, 3, 1};
            case GL_FLOAT_VEC2:
            case GL_INT_VEC2:
            case GL_BOOL_VEC2: return {5, 2, 1};
            default: return {};
        }
    }

    static Result<> checkLimits(
        std::map<std::string, Uniform, std::less<>> const& uniforms, bool prev, bool material
    ) {
        std::vector<Packed> packed;
        GLint samplers = 0;
        for (auto const& [name, uniform] : uniforms) {
            if (name.starts_with("CC_")) continue;
            if (uniform.type == GL_SAMPLER_2D || uniform.type == GL_SAMPLER_CUBE) {
                if (!isBuiltin(name)) samplers += uniform.size;
                continue;
            }
            auto shape = shapeOf(uniform.type);
            shape.height *= uniform.size;
            packed.push_back(shape);
        }

        if (material && samplers > 0) return Err("material shaders can't take textures");
        auto units = inputUnit - prevUnit - (prev ? 1 : 0);
        if (samplers > units) return Err("{} texture samplers, the limit is {}", samplers, units);
        if (!packs(std::move(packed), 16))
            return Err("uniforms need more than the 16 vec4 GLES2 has");
        return Ok();
    }

    // Program
    Result<Program> compileProgram(std::string_view source, bool material) {
        std::string_view extension = "";
#ifdef GEODE_IS_MOBILE
        auto extensions = reinterpret_cast<char const*>(glGetString(GL_EXTENSIONS));
        if (extensions && std::string_view(extensions).contains("GL_OES_standard_derivatives")) {
            extension = "#extension GL_OES_standard_derivatives : enable\n";
        }
#endif

        GEODE_UNWRAP_INTO(
            auto vertex,
            compileShader(GL_VERTEX_SHADER, {version, material ? materialVertexSource : vertexSource})
        );
        GEODE_UNWRAP_INTO(
            auto fragment,
            compileShader(
                GL_FRAGMENT_SHADER,
                {version,
                 extension,
                 precision,
                 material ? materialFragmentHeader : fragmentHeader,
                 source,
                 material ? materialFragmentMain : fragmentMain}
            )
                .inspectErr([&](auto const&) {
                    glDeleteShader(vertex);
                })
        );

        auto program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glBindAttribLocation(program, kCCVertexAttrib_Position, "a_position");
        glBindAttribLocation(program, kCCVertexAttrib_TexCoords, "a_texCoord");
        if (material) glBindAttribLocation(program, kCCVertexAttrib_Color, "a_color");
        glLinkProgram(program);
        glDeleteShader(vertex);
        glDeleteShader(fragment);

        GLint linked = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE) {
            auto log = infoLog(program, false);
            ccGLDeleteProgram(program);
            return Err("link: {}", log);
        }

        auto uniforms = activeUniforms(program);
        Builtins builtins;
        for (auto const& [name, member] : builtinUniforms) {
            auto uniform = uniforms.find(name);
            builtins.*member = uniform == uniforms.end() ? -1 : uniform->second.location;
        }
        GEODE_UNWRAP(checkLimits(uniforms, builtins.prev != -1, material).inspectErr([&](auto const&) {
            ccGLDeleteProgram(program);
        }));
        std::erase_if(uniforms, [](auto const& entry) {
            return entry.first.starts_with("CC_") || isBuiltin(entry.first);
        });
        for (auto& [name, uniform] : uniforms) {
            if (uniform.type != GL_SAMPLER_2D) continue;
            auto rect = uniforms.find(name + "_rect");
            if (rect != uniforms.end() && rect->second.type == GL_FLOAT_VEC4 && rect->second.size == 1)
                uniform.rect = rect->second.location;
        }
        return Ok(
            Program{
                .name = program,
                .uniforms = std::move(uniforms),
                .builtins = builtins,
                .material = material,
            }
        );
    }
} // namespace imeslib
