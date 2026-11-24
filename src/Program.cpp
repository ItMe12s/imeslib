#include "Program.hpp"

#include <Geode/Geode.hpp>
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
        "uniform float u_time;\n"
        "uniform float u_delta;\n"
        "uniform vec2 u_resolution;\n"
        "uniform vec2 u_texel;\n"
        "uniform bool u_transparent;\n"
        "varying vec2 v_uv;\n"
        "vec4 sceneAt(vec2 uv) {\n"
        "    vec4 c = texture2D(u_scene, uv);\n"
        "    return u_transparent ? vec4(c.rgb / max(c.a, 0.0001), c.a) : c;\n"
        "}\n"
        "#line 0\n";

    constexpr std::string_view fragmentMain =
        "\nvoid main() {\n"
        "    vec4 color = effect(sceneAt(v_uv), v_uv);\n"
        "    gl_FragColor = u_transparent ? vec4(color.rgb * color.a, color.a) : color;\n"
        "}\n";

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

    // Program
    Result<GLuint> compileProgram(std::string_view effect) {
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
        if (linked == GL_TRUE) return Ok(program);

        auto log = infoLog(program, false);
        ccGLDeleteProgram(program);
        return Err(log);
    }
} // namespace imeslib
