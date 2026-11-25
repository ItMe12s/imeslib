#include "Program.hpp"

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
        "#version 120\n"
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

    // GLSL ES 1.00 and 1.20 continue at line + 1 after #line, so #line 0 makes the effect start at line 1
    constexpr std::string_view fragmentHeader =
        "uniform sampler2D u_scene;\n"
        "uniform sampler2D u_input;\n"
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
        "#line 0\n";

    constexpr std::string_view fragmentMain =
        "\nvoid main() {\n"
        "    vec4 scene = sceneAt(v_uv);\n"
        "    vec4 source = texture2D(u_input, v_uv);\n"
        "    if (u_transparent) source = vec4(source.rgb / max(source.a, 0.0001), source.a);\n"
        "    vec4 color = mix(source, effect(scene, v_uv), u_intensity);\n"
        "    gl_FragColor = u_transparent ? vec4(color.rgb * color.a, color.a) : color;\n"
        "}\n";

    constexpr std::array<std::string_view, 8> builtinUniforms = {
        "u_scene",
        "u_input",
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
            .time = glGetUniformLocation(program, "u_time"),
            .delta = glGetUniformLocation(program, "u_delta"),
            .resolution = glGetUniformLocation(program, "u_resolution"),
            .texel = glGetUniformLocation(program, "u_texel"),
            .transparent = glGetUniformLocation(program, "u_transparent"),
            .intensity = glGetUniformLocation(program, "u_intensity"),
        };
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
        if (linked == GL_TRUE)
            return Ok(Program{program, activeUniforms(program), builtinLocations(program)});

        auto log = infoLog(program, false);
        ccGLDeleteProgram(program);
        return Err(log);
    }
} // namespace imeslib
