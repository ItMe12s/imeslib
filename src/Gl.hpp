#pragma once

#include <Geode/cocos/platform/CCGL.h>
#include <array>

namespace imeslib {
    class GlGuard {
    public:
        GlGuard();
        ~GlGuard();
        GlGuard(GlGuard const&) = delete;
        GlGuard& operator=(GlGuard const&) = delete;

    private:
        struct Attrib {
            GLint enabled = 0;
            GLint buffer = 0;
            GLint size = 4;
            GLint stride = 0;
            GLint type = GL_FLOAT;
            GLint normalized = 0;
            void* pointer = nullptr;
        };

        GLint m_program = 0;
        GLint m_activeTexture = GL_TEXTURE0;
        std::array<GLint, 3> m_textures = {};
        GLint m_arrayBuffer = 0;
        std::array<Attrib, 3> m_attribs = {};
        GLint m_framebuffer = 0;
        GLint m_renderbuffer = 0;
        std::array<GLint, 4> m_viewport = {};
        std::array<GLint, 4> m_scissor = {};
        std::array<GLfloat, 4> m_clearColor = {};
        GLfloat m_clearDepth = 1.f;
        GLint m_clearStencil = 0;
        std::array<GLboolean, 4> m_colorMask = {};
        GLboolean m_depthMask = GL_TRUE;
        GLint m_stencilMask = 0;
        GLint m_srcRgb = GL_ONE;
        GLint m_dstRgb = GL_ZERO;
        GLint m_srcAlpha = GL_ONE;
        GLint m_dstAlpha = GL_ZERO;
        GLint m_eqRgb = GL_FUNC_ADD;
        GLint m_eqAlpha = GL_FUNC_ADD;
        std::array<GLboolean, 5> m_enables = {};
    };

    void drawQuad();
} // namespace imeslib
