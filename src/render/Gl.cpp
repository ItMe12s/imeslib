#include "render/Gl.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>

using namespace geode::prelude;

namespace imeslib {

    // Constants
    constexpr std::array<GLuint, 3> attribSlots =
        {kCCVertexAttrib_Position, kCCVertexAttrib_Color, kCCVertexAttrib_TexCoords};
    constexpr std::array<GLenum, 5> enableCaps =
        {GL_BLEND, GL_DEPTH_TEST, GL_STENCIL_TEST, GL_SCISSOR_TEST, GL_CULL_FACE};

    // Helpers
    static void setEnabled(GLenum cap, bool on) {
        on ? glEnable(cap) : glDisable(cap);
    }

    // State guard
    GlGuard::GlGuard() {
        glGetIntegerv(GL_CURRENT_PROGRAM, &m_program);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &m_activeTexture);
        for (size_t i = 0; i < m_textures.size(); ++i) {
            glActiveTexture(GL_TEXTURE0 + i);
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &m_textures[i]);
        }
        glActiveTexture(m_activeTexture);

        glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &m_arrayBuffer);
        for (size_t i = 0; i < attribSlots.size(); ++i) {
            auto slot = attribSlots[i];
            auto& a = m_attribs[i];
            glGetVertexAttribiv(slot, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &a.enabled);
            glGetVertexAttribiv(slot, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &a.buffer);
            glGetVertexAttribiv(slot, GL_VERTEX_ATTRIB_ARRAY_SIZE, &a.size);
            glGetVertexAttribiv(slot, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &a.stride);
            glGetVertexAttribiv(slot, GL_VERTEX_ATTRIB_ARRAY_TYPE, &a.type);
            glGetVertexAttribiv(slot, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &a.normalized);
            glGetVertexAttribPointerv(slot, GL_VERTEX_ATTRIB_ARRAY_POINTER, &a.pointer);
        }

        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &m_framebuffer);
        glGetIntegerv(GL_RENDERBUFFER_BINDING, &m_renderbuffer);
        glGetIntegerv(GL_VIEWPORT, m_viewport.data());
        glGetIntegerv(GL_SCISSOR_BOX, m_scissor.data());
        glGetFloatv(GL_COLOR_CLEAR_VALUE, m_clearColor.data());
        glGetFloatv(GL_DEPTH_CLEAR_VALUE, &m_clearDepth);
        glGetIntegerv(GL_STENCIL_CLEAR_VALUE, &m_clearStencil);
        glGetBooleanv(GL_COLOR_WRITEMASK, m_colorMask.data());
        glGetBooleanv(GL_DEPTH_WRITEMASK, &m_depthMask);
        glGetIntegerv(GL_STENCIL_WRITEMASK, &m_stencilMask);
        glGetIntegerv(GL_BLEND_SRC_RGB, &m_srcRgb);
        glGetIntegerv(GL_BLEND_DST_RGB, &m_dstRgb);
        glGetIntegerv(GL_BLEND_SRC_ALPHA, &m_srcAlpha);
        glGetIntegerv(GL_BLEND_DST_ALPHA, &m_dstAlpha);
        glGetIntegerv(GL_BLEND_EQUATION_RGB, &m_eqRgb);
        glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &m_eqAlpha);
        for (size_t i = 0; i < enableCaps.size(); ++i) {
            m_enables[i] = glIsEnabled(enableCaps[i]);
        }
    }

    GlGuard::~GlGuard() {
        restore();
    }

    bool GlGuard::enabled(GLenum cap) const {
        auto entry = std::ranges::find(enableCaps, cap);
        return entry != enableCaps.end() && m_enables[entry - enableCaps.begin()];
    }

    void GlGuard::restore() const {
        ccGLUseProgram(m_program);
        glUseProgram(m_program);

        for (size_t i = 0; i < m_textures.size(); ++i) {
            ccGLBindTexture2DN(i, m_textures[i]);
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, m_textures[i]);
        }
        glActiveTexture(m_activeTexture);

        unsigned int flags = 0;
        constexpr std::array<unsigned int, 3> flagBits = {
            kCCVertexAttribFlag_Position, kCCVertexAttribFlag_Color, kCCVertexAttribFlag_TexCoords
        };
        for (size_t i = 0; i < m_attribs.size(); ++i) {
            if (m_attribs[i].enabled) flags |= flagBits[i];
        }
        ccGLEnableVertexAttribs(flags);
        for (size_t i = 0; i < m_attribs.size(); ++i) {
            auto slot = attribSlots[i];
            auto const& a = m_attribs[i];
            a.enabled ? glEnableVertexAttribArray(slot) : glDisableVertexAttribArray(slot);
            glBindBuffer(GL_ARRAY_BUFFER, a.buffer);
            glVertexAttribPointer(slot, a.size, a.type, a.normalized, a.stride, a.pointer);
        }
        glBindBuffer(GL_ARRAY_BUFFER, m_arrayBuffer);

        glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
        glBindRenderbuffer(GL_RENDERBUFFER, m_renderbuffer);
        glViewport(m_viewport[0], m_viewport[1], m_viewport[2], m_viewport[3]);
        glScissor(m_scissor[0], m_scissor[1], m_scissor[2], m_scissor[3]);
        glClearColor(m_clearColor[0], m_clearColor[1], m_clearColor[2], m_clearColor[3]);
        glClearDepth(m_clearDepth);
        glClearStencil(m_clearStencil);
        glColorMask(m_colorMask[0], m_colorMask[1], m_colorMask[2], m_colorMask[3]);
        glDepthMask(m_depthMask);
        glStencilMask(m_stencilMask);

        ccGLBlendFunc(m_srcRgb, m_dstRgb);
        glBlendFuncSeparate(m_srcRgb, m_dstRgb, m_srcAlpha, m_dstAlpha);
        glBlendEquationSeparate(m_eqRgb, m_eqAlpha);
        for (size_t i = 0; i < enableCaps.size(); ++i) {
            setEnabled(enableCaps[i], m_enables[i]);
        }
    }

    // Render target
    bool RenderTarget::resize(GLsizei width, GLsizei height, bool stencil) {
        if (width <= 0 || height <= 0 || m_failed == std::array{width, height}) return false;
        if (m_texture && width == m_width && height == m_height) return true;
        if (!m_texture) {
            glGenTextures(1, &m_texture);
            glGenFramebuffers(1, &m_framebuffer);
            if (stencil) glGenRenderbuffers(1, &m_stencil);
        }

        ccGLBindTexture2DN(0, m_texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        m_filter = GL_LINEAR;

        glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_texture, 0);
        if (stencil) {
            glBindRenderbuffer(GL_RENDERBUFFER, m_stencil);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, m_stencil);
            glFramebufferRenderbuffer(
                GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_stencil
            );
        }
        auto status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (stencil && status != GL_FRAMEBUFFER_COMPLETE) {
            glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, 0);
            glRenderbufferStorage(GL_RENDERBUFFER, GL_STENCIL_INDEX8, width, height);
            glFramebufferRenderbuffer(
                GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_stencil
            );
            status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        }
        if (status != GL_FRAMEBUFFER_COMPLETE) {
            log::error("RenderTarget incomplete: status 0x{:X}, size {}x{}", status, width, height);
            release();
            m_failed = {width, height};
            return false;
        }
        m_width = width;
        m_height = height;
        return true;
    }

    void RenderTarget::bind() {
        glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer);
        glViewport(0, 0, m_width, m_height);
    }

    void RenderTarget::clear(cocos2d::ccColor4F color, GLint stencil) {
        glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glStencilMask(0xFF);
        glClearColor(color.r, color.g, color.b, color.a);
        glClearDepth(1);
        glClearStencil(stencil);
        glClear(GL_COLOR_BUFFER_BIT | (m_stencil ? GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT : 0));
    }

    GLuint RenderTarget::texture() const {
        return m_texture;
    }

    void RenderTarget::setFilter(GLenum filter, GLint unit) {
        if (filter == m_filter) return;
        m_filter = filter;
        glActiveTexture(GL_TEXTURE0 + unit);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
        glActiveTexture(GL_TEXTURE0);
    }

    void RenderTarget::release() {
        if (m_texture) ccGLDeleteTextureN(0, m_texture);
        glDeleteFramebuffers(1, &m_framebuffer);
        glDeleteRenderbuffers(1, &m_stencil);
        forget();
    }

    void RenderTarget::forget() {
        m_texture = m_framebuffer = m_stencil = 0;
        m_width = m_height = 0;
        m_filter = GL_LINEAR;
        m_failed = {};
    }

    // Clear texture
    static GLuint clearTexture = 0;

    void bindClearTexture() {
        if (clearTexture) return ccGLBindTexture2DN(clearUnit, clearTexture);
        constexpr std::array<GLubyte, 4> pixel = {};
        glGenTextures(1, &clearTexture);
        ccGLBindTexture2DN(clearUnit, clearTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
    }

    void releaseClearTexture(bool deleteNames) {
        if (deleteNames && clearTexture) ccGLDeleteTextureN(clearUnit, clearTexture);
        clearTexture = 0;
    }

    // Quad
    struct QuadVertex {
        GLfloat x, y, u, v;
    };

    void drawQuad() {
        static constexpr std::array<QuadVertex, 4> verts = {{
            {-1.f, -1.f, 0.f, 0.f},
            {1.f, -1.f, 1.f, 0.f},
            {-1.f, 1.f, 0.f, 1.f},
            {1.f, 1.f, 1.f, 1.f},
        }};
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position | kCCVertexAttribFlag_TexCoords);
        glVertexAttribPointer(
            kCCVertexAttrib_Position, 2, GL_FLOAT, GL_FALSE, sizeof(QuadVertex), &verts[0].x
        );
        glVertexAttribPointer(
            kCCVertexAttrib_TexCoords, 2, GL_FLOAT, GL_FALSE, sizeof(QuadVertex), &verts[0].u
        );
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
} // namespace imeslib
