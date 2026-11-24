#include "Gl.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace imeslib {
    constexpr std::array<GLuint, 3> attribSlots =
        {kCCVertexAttrib_Position, kCCVertexAttrib_Color, kCCVertexAttrib_TexCoords};
    constexpr std::array<GLenum, 5> enableCaps =
        {GL_BLEND, GL_DEPTH_TEST, GL_STENCIL_TEST, GL_SCISSOR_TEST, GL_CULL_FACE};

    static void setEnabled(GLenum cap, bool on) {
        on ? glEnable(cap) : glDisable(cap);
    }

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
