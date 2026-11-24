# imeslib to do list

High-level C++ API via Geode event exports.
imeslib owns all capturing and GL.

## Ideas

- Fx owned by creating mod
- Main thread only
- `Result` only on `create` and `load`, everything else logs once and no-ops
- Soft dependency, one header `include/imeslib/vfx.hpp`
- One shared capture per layer per frame, replaces per-mod `visit` hooks

## Types

```cpp
namespace imeslib::vfx {
    struct Fx { uint32_t id = 0; uint32_t gen = 0; };
    struct Frame { std::string name; };
    struct File { asp::fs::Path path; };
    using Texture = std::variant<Ref<CCTexture2D>, Frame, File, Fx>;
    using Value = std::variant<bool, int, float, CCPoint, std::array<float, 3>, std::array<float, 4>,
                               ccColor4F, std::vector<float>, Texture>;
    using Params = std::vector<std::pair<std::string, Value>>;
    enum class ZLayer { Background, Middleground, B5, B4, B3, B2, B1, T1, T2, T3, T4, Ground };
    struct Game { bool hud = false; };
    struct Layers { ZLayer from; ZLayer to; };
    struct Scene {};
    struct Node { WeakRef<CCNode> node; float padding = 0.f; };
    using Target = std::variant<Game, Layers, Scene, Node>;
    struct Fade { float time = 0.f; EasingType easing = EasingType::None; };
    struct Filter { bool self = false; bool others = false; std::vector<std::string> mods, shaders; };
}
```

## Setup

- [ ] mod.json `api` include for `include/imeslib/vfx.hpp`
- [ ] Exports via `GEODE_EVENT_EXPORT` with a hand-written `IMESLIB_ID`, not `GEODE_MOD_ID`
- [ ] Header wrappers pass the caller's `Mod*` so imeslib knows the owner
- [ ] `imeslibtester/` mod that uses every API (targets, steps, priority, suppress, context loss)

## GL base

- [ ] Compile with raw GL
- [ ] Prelude `#version 100` on mobile, `#version 120` on desktop
- [ ] `highp` when `GL_FRAGMENT_PRECISION_HIGH`, else `mediump`
- [ ] `GL_OES_standard_derivatives` enabled on mobile when present, no other extensions
- [ ] Full GL state guard ported from Better Visuals, extended with blend func, write masks, scissor box
- [ ] Bind through `ccGLUseProgram`, `ccGLBindTexture2D`, `ccGLBlendFunc`, `ccGLEnableVertexAttribs` so cocos' GL state cache stays in sync
- [ ] Raw FBO, RGBA8 with depth24 stencil8 (clip nodes need stencil), realloc only on size change
- [ ] Two-texture ping-pong per target
- [ ] Force write masks on around clears, then restore
- [ ] Failed program or target logs once and the fx is skipped, never retried per frame
- [ ] No blit, `glCopyTex*`, VAOs or sized formats (GLES2)
- [ ] Portability lint in CI (port `check_portability.py` from Better Visuals)

## Shaders

- [ ] Author writes `vec4 effect(vec4 scene, vec2 uv)`, imeslib owns `main()`
- [ ] imeslib applies the fade mix, authors never touch `intensity`
- [ ] GLSL ES 1.00 rules (`texture2D`, const loop bounds, no bit ops)
- [ ] Built-in uniforms `u_time`, `u_delta`, `u_resolution`, `u_texel`, `u_scene`
- [ ] `u_prev` is this fx's output from the last frame on the same target, texture only allocated when the shader uses it
- [ ] `#include "file.glsl"` with `#line` remap, ported from the vfxtest loader
- [ ] Stdlib `imeslib/hash`, `noise`, `sdf`, `color`, `easing`, all ES 1.00 safe
- [ ] Noise vendored from stegu webgl-noise (MIT), sdf from Inigo Quilez (MIT), both credited, no lygia
- [ ] Every `*.fsh` in a dependent mod's resources registers as `modid/name` (file name without `.fsh`)
- [ ] Optional `.json` sidecar with param defaults and ranges
- [ ] `vfx::load(name, file, params) -> Result<>` for runtime sources
- [ ] `vfx::exists(name)` / `vfx::shaders()`
- [ ] Shaders are public, any mod can create fx from `modid/name`
- [ ] Sources load through `CCFileUtils` so texture packs can replace them
- [ ] Compile error -> `Err` with GL log, file and line
- [ ] More than 16 vec4 fragment uniforms or 8 samplers (GLES2 minimums) -> `Err` on every platform

## Capture

- [ ] `GJBaseGameLayer::visit` and scene `CCNode::visit` hooks at `Priority::VeryLate`, re-entrancy guard
- [ ] Read caller FBO and viewport at visit time, last fx writes straight back to them
- [ ] Capture FBO covers the whole caller framebuffer (viewport origin and size), GD's viewport and scissor calls stay untouched, no viewport or scissor hooks
- [ ] Skip a layer's capture when it has no shown fx
- [ ] `Game` captures `GJBaseGameLayer`, PlayLayer and editor incl. playtest
- [ ] `Game{.hud = false}` draws the PlayLayer HUD and `EditorUI` after the fx, `true` includes them
- [ ] `Scene` captures the running scene incl. popups
- [ ] Check in the decomp that each z layer's batch nodes draw together, glow batches sit at z -1000
- [ ] `Layers{from, to}` captures a contiguous z range mid-visit, start before the first batch node of the range, end after the last
- [ ] `Background` is `m_background` (z -60), `Middleground` is `m_middleground` (z -41), `Ground` is ground and ceiling (z 40) after T4
- [ ] A range with no middleground in the level skips that part, `flashNode` (z 0) draws inside ranges that span it
- [ ] Ranges in one frame nest or don't overlap, a partial overlap skips the later fx and logs once
- [ ] Skip a range's capture when its layers have nothing visible, if the check is cheap
- [ ] `Node{node, padding}` renders the node subtree into a target sized to its bounds and `padding`, fx runs, result draws in place
- [ ] Node targets clear to transparent and composite premultiplied (`GL_ONE, GL_ONE_MINUS_SRC_ALPHA`)

## Fx

- [ ] `Fx::create(shader, params) -> Result<Fx>`
- [ ] `Fx::create({shaderA, shaderB}, params)` runs the steps in order, each reads the previous output
- [ ] Steps show, hide, fade and suppress as one fx
- [ ] Fade mixes the last step's output with the first step's input
- [ ] `fx.addTarget(target)` / `fx.removeTarget(target)`, adding one it already has does nothing
- [ ] One fx on several targets renders once per target with shared params and clock, ping-pong textures reused
- [ ] `fx.setPriority(Priority::VeryLate)` with `geode::Priority` values, default `Normal`, lower runs first
- [ ] Equal priority runs in creation order
- [ ] `fx.setPriorityAfter("mod.id")` / `fx.setPriorityBefore("mod.id")` like Geode hooks
- [ ] Fx on one target chain by priority, each reads the previous output
- [ ] `fx.show(fade)` / `fx.hide(fade)`
- [ ] `fx.pause()` / `fx.resume()` freeze and unfreeze its clock and tweens through the cocos action manager
- [ ] `fx.setPersist(true)` keeps the fx alive when its targets die
- [ ] `fx.destroy()`
- [ ] `fx.isValid()` / `fx.isShown()` / `fx.isPaused()`
- [ ] `vfx::StateEvent` Geode event on shown, hidden, paused, resumed, suppressed, released, destroyed
- [ ] `fx.onState(callback) -> ListenerHandle` is a one-line wrapper over it
- [ ] `vfx::play(shader or steps, target, params, duration)` one-shot, auto destroy

## Params

- [ ] `fx.param("key") -> Param`, store it to skip the name lookup
- [ ] `param = value` / `Value v = param`
- [ ] In a multi-step fx, params are `shader.key` (`"pixelate.size"`)
- [ ] `fx.set(params)` batch
- [ ] Type checked against the uniform from GL introspection, mismatch logs once
- [ ] `std::vector<float>` fills `float[N]` or `vec4[N]` uniforms
- [ ] `File` textures load through `CCTextureCache`, `Frame` through `CCSpriteFrameCache`
- [ ] An fx used as a texture keeps its own output texture from its first target, readers earlier in the frame get last frame's
- [ ] `param.tween(to, time, easing)` runs a cocos `CCActionTween`, new tween replaces old, vec and color tween per component

## Lifetime

- [ ] `Game` and `Layers` targets are removed on level exit, node targets with the node
- [ ] Fx dies when its last target dies, unless persisted
- [ ] `removeTarget` never kills the fx, an fx with no targets just idles
- [ ] Clock runs on game time when every target is in the game layer, else real time
- [ ] Game time uses GD's game step delta, so pause, time warp and speedhack all apply

## Suppression

- [ ] `vfx::suppress(filter, reason) -> Suppression`, released when the token drops
- [ ] Suppressed fx are hidden with a frozen clock, resume where they were
- [ ] Tokens stack, fx stays suppressed while any token matches
- [ ] `{.self = true}` replaces `stopAll` / `resumeAll`

## Context loss

- [ ] GL generation counter, every GL object stamped, stale stamp rebuilds lazily on next draw
- [ ] Never `glDelete*` a stale name, the new context reuses the integers
- [ ] Teardown in a `GameManager::reloadAllStep2` pre-hook when `m_switchModes`, old context still current
- [ ] Drop held `CCTexture2D` refs there too, re-resolve `Frame` and `File` textures after
- [ ] Bump the generation after `CCEGLView::toggleFullScreen` when `getWindow()` changed
- [ ] Mobile bumps on `EVENT_COME_TO_FOREGROUND`, nothing on background
- [ ] `WindowResizeEvent` only resizes screen-sized targets
- [ ] Fx handles and params survive all of it, no restart popup

## Debugging

- [ ] `vfx::list()`
- [ ] `vfx::reload(name)` keeps running fx and params

## Release

- [ ] `about.md`, logo, `support.md`, changelog in index format
- [ ] Modder docs with the shader format, targets and a short example per feature
- [ ] Index checklist from the vault (`Index Publishing`, `Index Review Standards`)

## More features

- [ ] Auto uniforms `u_anchor`, `u_zoom`
- [ ] Anchor to `GameObject` / `PlayerObject`
- [ ] Music time mode
- [ ] Blend modes
- [ ] Pass graphs, steps with optional `input` (scene or an earlier step) and `scale` for bloom, blur, god rays
- [ ] Merge consecutive steps that only use their `scene` argument into one program, fewer passes
- [ ] Built-in pack with bloom, flash, vignette, chromatic, shake, zoom blur, impact frames, god rays, beam, glint, etc.
- [ ] Own versions of GD's shader trigger effects (radial blur, grayscale, sepia, invert, hue, shockwave, bulge, pinch, glitch, motion blur) for any target, written from scratch, never GD's GLSL
- [ ] Sequences through `CCSequence` / `CCDelayTime` / `CCCallFunc` of param tweens, no custom keyframe system
- [ ] Render scale and quality as Geode settings, scales viewport and scissor in one place incl. origin, hooks the win `CCEGLView::setScissorInPoints` override and `CCEGLViewProtocol` elsewhere
- [ ] Accessibility Geode settings for intensity, reduce flashes, disable all
- [ ] DevTools page via the `geode.devtools` API, hot reload (Geode v6 has no file watcher, poll mtime in dev builds), per-fx GPU timings
- [ ] Move LuauAPI's `CCViewportFrame` (`src/render3d/viewport`) into imeslib
- [ ] Luau binding
