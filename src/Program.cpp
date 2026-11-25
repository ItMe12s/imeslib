#include "Program.hpp"

#include "Gl.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <array>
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
    constexpr std::string_view vertexSource =
        "attribute vec4 a_position;\n"
        "attribute vec2 a_texCoord;\n"
        "varying vec2 v_uv;\n"
        "void main() {\n"
        "    v_uv = a_texCoord;\n"
        "    gl_Position = a_position;\n"
        "}\n";

    // GLSL ES 1.00 and 1.10 continue at line + 1 after #line, so the effect starts at line 1 of source 0
    constexpr std::string_view fragmentHeader =
        "uniform sampler2D u_scene;\n"
        "uniform sampler2D u_input;\n"
        "uniform sampler2D u_prev;\n"
        "uniform float u_time;\n"
        "uniform float u_delta;\n"
        "uniform vec2 u_resolution;\n"
        "uniform vec2 u_texel;\n"
        "uniform bool u_transparent;\n"
        "uniform float u_intensity;\n"
        "varying vec2 v_uv;\n"
        "vec4 sceneAt(vec2 uv) {\n"
        "    vec4 c = texture2D(u_scene, uv);\n"
        "    return u_transparent ? vec4(c.rgb / max(c.a, 0.0001), c.a) : c;\n"
        "}\n"
        "vec4 prevAt(vec2 uv) {\n"
        "    vec4 c = texture2D(u_prev, uv);\n"
        "    return u_transparent ? vec4(c.rgb / max(c.a, 0.0001), c.a) : c;\n"
        "}\n"
        "#line 0 0\n";

    constexpr std::string_view fragmentMain =
        "\nvoid main() {\n"
        "    vec4 scene = sceneAt(v_uv);\n"
        "    vec4 source = texture2D(u_input, v_uv);\n"
        "    if (u_transparent) source = vec4(source.rgb / max(source.a, 0.0001), source.a);\n"
        "    vec4 color = source;\n"
        "    if (u_intensity > 0.0) color = mix(source, effect(scene, v_uv), u_intensity);\n"
        "    gl_FragColor = u_transparent ? vec4(color.rgb * color.a, color.a) : color;\n"
        "}\n";

    constexpr std::array<std::string_view, 9> builtinUniforms = {
        "u_scene",
        "u_input",
        "u_prev",
        "u_time",
        "u_delta",
        "u_resolution",
        "u_texel",
        "u_transparent",
        "u_intensity",
    };

    // Compile helpers
    static std::string infoLog(GLuint name, bool shader) {
        GLint length = 0;
        shader ? glGetShaderiv(name, GL_INFO_LOG_LENGTH, &length) :
                 glGetProgramiv(name, GL_INFO_LOG_LENGTH, &length);
        std::string log(length, '\0');
        GLsizei written = 0;
        shader ? glGetShaderInfoLog(name, length, &written, log.data()) :
                 glGetProgramInfoLog(name, length, &written, log.data());
        log.resize(written);
        return log;
    }

    static Result<GLuint> compileShader(GLenum type, std::vector<std::string_view> const& sources) {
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
        return Err(log);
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
            if (std::ranges::contains(builtinUniforms, view)) continue;
            auto key = std::string(view);
            uniform.location = glGetUniformLocation(program, key.c_str());
            uniforms.emplace(std::move(key), uniform);
        }
        return uniforms;
    }

    static Builtins builtinLocations(GLuint program) {
        return {
            .scene = glGetUniformLocation(program, "u_scene"),
            .input = glGetUniformLocation(program, "u_input"),
            .prev = glGetUniformLocation(program, "u_prev"),
            .time = glGetUniformLocation(program, "u_time"),
            .delta = glGetUniformLocation(program, "u_delta"),
            .resolution = glGetUniformLocation(program, "u_resolution"),
            .texel = glGetUniformLocation(program, "u_texel"),
            .transparent = glGetUniformLocation(program, "u_transparent"),
            .intensity = glGetUniformLocation(program, "u_intensity"),
        };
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

    static Result<> checkLimits(GLuint program, bool prev) {
        GLint count = 0;
        GLint maxLength = 0;
        glGetProgramiv(program, GL_ACTIVE_UNIFORMS, &count);
        glGetProgramiv(program, GL_ACTIVE_UNIFORM_MAX_LENGTH, &maxLength);

        std::vector<Packed> packed;
        GLint samplers = 0;
        std::string name(maxLength, '\0');
        for (GLint i = 0; i < count; i++) {
            GLint size = 0;
            GLenum type = 0;
            GLsizei written = 0;
            glGetActiveUniform(program, i, maxLength, &written, &size, &type, name.data());
            std::string_view view(name.data(), written);
            if (type == GL_SAMPLER_2D || type == GL_SAMPLER_CUBE) {
                if (!std::ranges::contains(builtinUniforms, view)) samplers += size;
                continue;
            }
            auto shape = shapeOf(type);
            shape.height *= size;
            packed.push_back(shape);
        }

        auto units = inputUnit - prevUnit - (prev ? 1 : 0);
        if (samplers > units) return Err("{} texture samplers, the limit is {}", samplers, units);
        if (!packs(std::move(packed), 16))
            return Err("uniforms need more than the 16 vec4 GLES2 has");
        return Ok();
    }

    // Program
    Result<Program> compileProgram(std::string_view effect) {
        std::string_view extension = "";
#ifdef GEODE_IS_MOBILE
        auto extensions = reinterpret_cast<char const*>(glGetString(GL_EXTENSIONS));
        if (extensions && std::string_view(extensions).contains("GL_OES_standard_derivatives")) {
            extension = "#extension GL_OES_standard_derivatives : enable\n";
        }
#endif

        GEODE_UNWRAP_INTO(auto vertex, compileShader(GL_VERTEX_SHADER, {version, vertexSource}));
        auto fragment = compileShader(
            GL_FRAGMENT_SHADER, {version, extension, precision, fragmentHeader, effect, fragmentMain}
        );
        if (fragment.isErr()) {
            glDeleteShader(vertex);
            return Err(fragment.unwrapErr());
        }

        auto program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment.unwrap());
        glBindAttribLocation(program, kCCVertexAttrib_Position, "a_position");
        glBindAttribLocation(program, kCCVertexAttrib_TexCoords, "a_texCoord");
        glLinkProgram(program);
        glDeleteShader(vertex);
        glDeleteShader(fragment.unwrap());

        GLint linked = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE) {
            auto log = infoLog(program, false);
            ccGLDeleteProgram(program);
            return Err(log);
        }

        auto builtins = builtinLocations(program);
        if (auto limits = checkLimits(program, builtins.prev != -1); !limits) {
            ccGLDeleteProgram(program);
            return Err(limits.unwrapErr());
        }
        return Ok(Program{program, activeUniforms(program), builtins});
    }
} // namespace imeslib
