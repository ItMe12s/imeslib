#pragma once

#include <Geode/cocos/include/ccTypes.h>
#include <Geode/cocos/platform/CCGL.h>
#include <array>

namespace imeslib {

    // Constants
    constexpr GLint textureUnits = 8;
    constexpr GLint clearUnit = textureUnits - 1;
    constexpr GLint inputUnit = clearUnit - 1;
    constexpr GLint prevUnit = 1;

    // State guard
    class GlGuard {
    public:
        GlGuard();
        ~GlGuard();
        GlGuard(GlGuard const&) = delete;
        GlGuard& operator=(GlGuard const&) = delete;
        void restore() const;
        bool enabled(GLenum cap) const;

        GLint framebuffer() const {
            return m_framebuffer;
        }

        std::array<GLint, 4> const& viewport() const {
            return m_viewport;
        }

        std::array<GLint, 4> const& scissor() const {
            return m_scissor;
        }

        std::array<GLfloat, 4> const& clearColor() const {
            return m_clearColor;
        }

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
        std::array<GLint, textureUnits> m_textures = {};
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

    // Render target
    class RenderTarget {
    public:
        RenderTarget() = default;
        RenderTarget(RenderTarget const&) = delete;
        RenderTarget& operator=(RenderTarget const&) = delete;
        RenderTarget(RenderTarget&&) noexcept = default;
        RenderTarget& operator=(RenderTarget&&) noexcept = default;
        bool resize(GLsizei width, GLsizei height, bool stencil = false);
        void bind();
        void clear(cocos2d::ccColor4F color, GLint stencil = 0);

        GLuint texture() const {
            return m_texture;
        }

        GLuint framebuffer() const {
            return m_framebuffer;
        }

        std::array<GLsizei, 2> size() const {
            return {m_width, m_height};
        }

        void setFilter(GLenum filter, GLint unit);
        void release(bool deleteNames = true);

    private:
        GLuint m_texture = 0;
        GLuint m_framebuffer = 0;
        GLuint m_stencil = 0;
        GLenum m_filter = GL_LINEAR;
        GLsizei m_width = 0;
        GLsizei m_height = 0;
        std::array<GLsizei, 2> m_failed = {};
    };

    // Clear texture
    void bindClearTexture();
    void releaseClearTexture(bool deleteNames);

    // Quad
    void drawQuad();
} // namespace imeslib
