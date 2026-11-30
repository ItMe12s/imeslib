#include "fx/Params.hpp"
#include "fx/Slot.hpp"
#include "render/CaptureState.hpp"
#include "render/Gl.hpp"
#include "shader/Loader.hpp"
#include "shader/Program.hpp"

#include <Geode/Geode.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace imeslib {

    // State
    struct Scaler {
        Program const* program = nullptr;
        bool failed = false;
    };

    static Program copyProgram;
    static bool copyFailed = false;
    static Scaler ssaa;
    static Scaler fsr;

    // Pass
    void setDrawState() {
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_STENCIL_TEST);
        glDisable(GL_CULL_FACE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        ccGLBlendFunc(GL_ONE, GL_ZERO);
        glDisable(GL_BLEND);
    }

    std::array<GLsizei, 2> passSize(Pass const& pass, GLsizei w, GLsizei h) {
        auto scaled = [&](GLsizei n) {
            return std::max(1, static_cast<GLsizei>(std::ceil(static_cast<float>(n) * pass.scale)));
        };
        return {scaled(w), scaled(h)};
    }

    static void bindOut(GLint unit, Out const& out) {
        ccGLBindTexture2DN(unit, out.target->texture());
        out.target->setFilter(out.filter, unit);
    }

    static void setBuiltins(
        Builtins const& builtins, GLsizei w, GLsizei h, std::array<GLsizei, 2> source,
        bool transparent, float intensity, int blend
    ) {
        glUniform2f(builtins.resolution, static_cast<float>(w), static_cast<float>(h));
        glUniform2f(builtins.texel, 1.f / static_cast<float>(w), 1.f / static_cast<float>(h));
        glUniform2f(
            builtins.sceneTexel,
            1.f / static_cast<float>(source[0]),
            1.f / static_cast<float>(source[1])
        );
        glUniform1i(builtins.transparent, transparent);
        glUniform1f(builtins.intensity, intensity);
        glUniform1i(builtins.blend, blend);
    }

    void drawPass(
        Pass const& pass, std::vector<Out> const& outs, Out const& source, Out const& input,
        Out const& prev, GLsizei w, GLsizei h, bool transparent, std::array<float, 4> const& screen
    ) {
        static Slot const dead;
        auto live = pass.live();
        auto const& slot = live ? pass.slot() : dead;
        auto program = pass.program->name;
        auto const& builtins = pass.program->builtins;
        ccGLUseProgram(program);
        auto unit = uploadParams(slot, *pass.program, pass.step);
        glUniform1i(builtins.scene, 0);
        if (input.target == source.target) glUniform1i(builtins.input, 0);
        else {
            bindOut(inputUnit, input);
            glUniform1i(builtins.input, inputUnit);
        }
        if (prev.target) bindOut(prevUnit, prev);
        glUniform1i(builtins.prev, prev.target ? prevUnit : clearUnit);
        if (live) {
            for (auto const& [name, step] : slot.passes[pass.step].inputs) {
                auto uniform = pass.program->uniforms.find(name);
                if (uniform == pass.program->uniforms.end()) continue;
                if (unit >= inputUnit) {
                    warnOnce(slot, "no texture unit for", name);
                    glUniform1i(uniform->second.location, clearUnit);
                    continue;
                }
                bindOut(unit, outs[pass.first + step]);
                glUniform1i(uniform->second.location, unit++);
            }
        }
        auto intensity = !live ? 0.f : pass.last ? slot.fade : 1.f;
        auto blend = pass.last ? std::to_underlying(slot.blend) : 0;
        setBuiltins(builtins, w, h, source.target->size(), transparent, intensity, blend);
        glUniform1f(builtins.time, slot.time);
        glUniform1f(builtins.delta, slot.delta);
        glUniform2f(
            builtins.anchor,
            slot.anchorUv.x * screen[2] + screen[0],
            slot.anchorUv.y * screen[3] + screen[1]
        );
        glUniform1f(builtins.zoom, slot.zoom);
        glUniform1f(builtins.px, static_cast<float>(h) * screen[3] / pxReference);
        bindOut(0, source);
        drawQuad();
        restoreFilters();
    }

    // Resolve
    bool copyReady() {
        if (copyProgram.name || copyFailed) return copyProgram.name != 0;
        auto program = compileProgram("vec4 effect(vec4 scene, vec2 uv) {\n    return scene;\n}\n");
        if (!program) log::error("copy program failed: {}", program.unwrapErr());
        copyFailed = !program;
        copyProgram = std::move(program).unwrapOrDefault();
        return copyProgram.name != 0;
    }

    static Program const& scaleProgram(char const* name, Scaler& scaler) {
        if (!scaler.failed && !(scaler.program && scaler.program->name)) {
            auto program = compiled(name);
            if (program) scaler.program = program.unwrap();
            else {
                log::error("{} program failed: {}", name, program.unwrapErr());
                scaler.failed = true;
            }
        }
        return scaler.failed ? copyProgram : *scaler.program;
    }

    static void drawWith(
        Program const& program, RenderTarget const& source, GLsizei w, GLsizei h, bool transparent
    ) {
        auto const& builtins = program.builtins;
        ccGLUseProgram(program.name);
        glUniform1i(builtins.scene, 0);
        glUniform1i(builtins.input, 0);
        setBuiltins(builtins, w, h, source.size(), transparent, 1.f, 0);
        ccGLBindTexture2DN(0, source.texture());
        drawQuad();
    }

    void drawCopy(RenderTarget const& source, GLsizei w, GLsizei h, bool transparent) {
        drawWith(copyProgram, source, w, h, transparent);
    }

    void resolve(RenderTarget& source, GLsizei w, GLsizei h, bool transparent) {
        auto [sw, sh] = source.size();
        if (sw == w && sh == h) return drawCopy(source, w, h, transparent);
        auto larger = sw >= w && sh >= h;
        auto nearest = !larger && upscaler == Upscaler::Nearest;
        Program const* program = &copyProgram;
        if (larger) program = &scaleProgram("imes.imeslib/ssaa", ssaa);
        else if (upscaler == Upscaler::Fsr) {
            program = &scaleProgram("imes.imeslib/fsr", fsr);
            if (auto strength = program->uniforms.find("strength");
                strength != program->uniforms.end()) {
                ccGLUseProgram(program->name);
                glUniform1f(strength->second.location, fsrStrength);
            }
        }
        ccGLBindTexture2DN(0, source.texture());
        source.setFilter(nearest ? GL_NEAREST : GL_LINEAR, 0);
        drawWith(*program, source, w, h, transparent);
        source.setFilter(GL_LINEAR, 0);
    }

    void releaseDraw(bool deleteNames) {
        if (deleteNames) ccGLDeleteProgram(copyProgram.name);
        copyProgram = {};
        copyFailed = false;
        ssaa = {};
        fsr = {};
    }
} // namespace imeslib
