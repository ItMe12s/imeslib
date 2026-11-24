# imeslib to do list

High-level C++ API via Geode event exports.
imeslib owns all capturing and GL.

## Ideas

- Fx owned by creating mod
- Main thread only, calls from other threads log once and no-op
- `Result` only on `create` and `load`, everything else logs once and no-ops
- Soft dependency, one header `include/vfx.hpp`, consumers include `<imes.imeslib/vfx.hpp>`
- One shared capture per layer per frame, replaces per-mod `visit` hooks
- Header types are frozen within a major version, semver for every change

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
    struct Game { bool hud = false; };
    struct Scene {};
    struct Node { WeakRef<CCNode> node; float padding = 0.f; };
    using Target = std::variant<Game, Scene, Node>;
    struct Fade { float time = 0.f; EasingType easing = EasingType::None; };
    struct Filter { bool self = false; bool others = false; std::vector<std::string> mods, shaders; };
    enum class State { Shown, Hidden, Paused, Resumed, Suppressed, Released, Destroyed };
}
```

## Setup

- [ ] mod.json `"api": {"include": ["include/vfx.hpp"]}`
- [ ] Header does `#define MY_MOD_ID "imes.imeslib"` before including `<Geode/loader/EventExport.hpp>`, one `.cpp` defines `GEODE_DEFINE_EVENT_EXPORTS`
- [ ] Exports are free functions taking `Fx` by value, `Fx` methods are inline forwarders (exports can't be const members)
- [ ] Exported signatures only use comma-free aliases (`Params`, `Value`, `Target`)
- [ ] Wrappers take `Mod* caller = Mod::get()` as a default argument so imeslib knows the owner
- [ ] `vfx::isAvailable()` / `vfx::apiVersion()` exports
- [ ] Document no calls before `GameEvent::ModsLoaded`, an early failed call caches the missing export forever
- [ ] `imeslibtester/` mod with imeslib as an optional dependency, uses every API (targets, steps, priority, suppress, context loss)

## GL base

- [ ] Compile with raw GL
- [ ] Prelude `#version 100` on mobile, `#version 120` on desktop
- [ ] `highp` when `GL_FRAGMENT_PRECISION_HIGH`, else `mediump`
- [ ] `GL_OES_standard_derivatives` enabled on mobile when present, no other extensions
- [ ] Full GL state guard ported from Better Visuals, extended with blend func, write masks, scissor box
- [ ] Bind, restore and delete through `ccGLUseProgram`, `ccGLBindTexture2DN`, `ccGLBlendFunc`, `ccGLEnableVertexAttribs`, `ccGLDeleteProgram`, `ccGLDeleteTextureN` so cocos' GL state cache stays in sync
- [ ] Reset the active texture unit to 0 after multi-sampler passes
- [ ] Never call `ccGLInvalidateStateCache` mid-frame, it also frees the matrix stacks
- [ ] Color targets are unsized `GL_RGBA` / `GL_UNSIGNED_BYTE` textures
- [ ] Stencil is `DEPTH24_STENCIL8_OES` when `OES_packed_depth_stencil` is present, else `GL_STENCIL_INDEX8`
- [ ] Realloc targets only on size change
- [ ] Two-texture ping-pong per target
- [ ] Clears run with scissor off and write masks forced on, then restore
- [ ] Failed program or target logs once and the fx is skipped, never retried per frame
- [ ] No blit, `glCopyTex*`, VAOs or sized color formats (GLES2)
- [ ] Portability lint in CI (port `check_portability.py` from Better Visuals)

## Shaders

- [ ] Author writes `vec4 effect(vec4 scene, vec2 uv)`, imeslib owns `main()`
- [ ] imeslib applies the fade mix, authors never touch `intensity`
- [ ] GLSL ES 1.00 rules (`texture2D`, const loop bounds, no bit ops)
- [ ] Built-in uniforms `u_time`, `u_delta`, `u_resolution`, `u_texel`, `u_scene`
- [ ] `u_prev` is this fx's output from the last frame on the same target, texture only allocated when the shader uses it
- [ ] `#include "file.glsl"` with `#line` remap, ported from the vfxtest loader
- [ ] Stdlib `imeslib/hash`, `noise`, `sdf`, `color`, `easing`, all ES 1.00 safe
- [ ] Noise vendored from stegu webgl-noise, sdf from Inigo Quilez, check both licenses, keep license headers in the files and credit in `about.md`, no lygia
- [ ] Find dependent mods with `DependencyLoadedEvent`, register every `*.fsh` in their resources as `modid/name` (file name without `.fsh`)
- [ ] `resources.files` copies flat, shader file names must be unique per mod
- [ ] Optional `.json` sidecar with param defaults and ranges
- [ ] `vfx::load(name, file, params) -> Result<>` for runtime sources
- [ ] `vfx::exists(name)` / `vfx::shaders()`
- [ ] Shaders are public, any mod can create fx from `modid/name`
- [ ] Sources load through `CCFileUtils::fullPathForFilename("modid/name.fsh", true)` so texture packs can replace them
- [ ] Compile error -> `Err` with GL log, file and line
- [ ] More than 16 vec4 fragment uniforms or 8 samplers (GLES2 minimums) -> `Err` on every platform

## Capture

- [ ] `GJBaseGameLayer::visit` and scene `CCNode::visit` hooks at `Priority::VeryLate`, registered disabled and toggled on only while some fx uses that target kind
- [ ] Re-entrancy guard per target kind, `Game` nests inside `Scene`
- [ ] Read caller FBO and viewport at visit time, last fx writes straight back to them
- [ ] Capture FBO covers the whole caller framebuffer (viewport origin and size), GD's viewport and scissor calls stay untouched, no viewport or scissor hooks
- [ ] Re-set the viewport after nested `CCRenderTexture`s (GD's ShaderLayer), their `end()` resets it to the full default
- [ ] Skip a layer's capture when it has no shown fx
- [ ] `Game` captures `GJBaseGameLayer`, PlayLayer and editor incl. playtest, after GD's shader triggers
- [ ] `Game` captures clear to opaque black like GD's default framebuffer
- [ ] HUD is the game layer's children with z above 2 (UILayer, `EditorUI`, progress bar, labels)
- [ ] `Game{.hud = false}` hides the HUD during the capture and draws it after the fx with `kmGLPushMatrix`, `transform()`, `visit()`
- [ ] `Scene` captures the running scene incl. popups, Geode notifications and the FPS label stay outside
- [ ] `Node{node, padding}` renders the node subtree into a target sized to its bounds and `padding`, fx runs, result draws in place
- [ ] Node capture through the same `CCNode::visit` hook, enabled while node fx exist, one set lookup per call
- [ ] Children of a `CCSpriteBatchNode` can't be targets, batch nodes draw them without `visit`
- [ ] Node targets clear to transparent, additive and non-premultiplied content gets slightly dim edges like GD's ShaderLayer
- [ ] Node targets composite premultiplied (`GL_ONE, GL_ONE_MINUS_SRC_ALPHA`)
- [ ] Node targets render with scissor off, scissor-clipped descendants (GD scroll lists) don't clip inside them
- [ ] Poll every `WeakRef` each frame, else the node is never freed

## Fx

- [ ] `Fx::create(shader, params) -> Result<Fx>`
- [ ] `Fx::create({shaderA, shaderB}, params)` runs the steps in order, each reads the previous output
- [ ] Steps show, hide, fade and suppress as one fx
- [ ] Fade mixes the last step's output with the first step's input
- [ ] `fx.addTarget(target)` / `fx.removeTarget(target)`, adding one it already has does nothing
- [ ] One fx on several targets renders once per target with shared params and clock, ping-pong textures reused
- [ ] `fx.setPriority(Priority::VeryLate)` with `geode::Priority` values, default `Normal`, lower runs first
- [ ] Equal priority runs in creation order
- [ ] `fx.setPriorityAfter("mod.id")` / `fx.setPriorityBefore("mod.id")` orders against all fx of that mod on the same target, no-op when the mod is absent
- [ ] Fx on one target chain by priority, each reads the previous output, re-sorted on create and destroy
- [ ] `fx.show(fade)` / `fx.hide(fade)`
- [ ] `fx.pause()` / `fx.resume()` freeze and unfreeze its clock and tweens
- [ ] `fx.setPersist(true)` keeps the fx alive when its targets die
- [ ] `fx.destroy()`
- [ ] `fx.isValid()` / `fx.isShown()` / `fx.isPaused()`
- [ ] `vfx::StateEvent` as `Event<StateEvent, bool(State), void(uint64_t fx)>`, sent from the main thread only
- [ ] `fx.onState(geode::Function) -> ListenerHandle` is a one-line wrapper over it
- [ ] `vfx::play(shader or steps, target, params, duration)` one-shot, auto destroy

## Params

- [ ] `fx.param("key") -> Param`, store it to skip the name lookup
- [ ] `param = value` / `Value v = param`, with overloads so `param = 0.5` works
- [ ] In a multi-step fx, params are `shader.key` (`"pixelate.size"`)
- [ ] `fx.set(params)` batch
- [ ] Type checked against the uniform from GL introspection, mismatch logs once
- [ ] `std::vector<float>` fills `float[N]` or `vec4[N]` uniforms
- [ ] `File` textures load through `CCTextureCache`, `Frame` through `CCSpriteFrameCache`
- [ ] An fx used as a texture keeps its own output texture from its first target, readers earlier in the frame get last frame's
- [ ] `param.tween(to, time, easing)` runs a cocos `CCActionTween` on an imeslib node that overrides `updateTweenAction(float, const char*)`
- [ ] imeslib steps each fx's actions with the fx clock, not the global action manager, so tweens follow pause and time warp
- [ ] New tween on a param replaces the old one, vec and color tween per component
- [ ] `EasingType` maps by hand to the `CCEase*` actions

## Lifetime

- [ ] `Game` targets are removed on level exit, node targets with the node
- [ ] Level exit via a `GJBaseGameLayer` destructor hook and a `WeakRef` poll of the game layer, never `PlayLayer::onExit` (pause calls it)
- [ ] Fx dies when its last target dies, unless persisted
- [ ] `removeTarget` never kills the fx, an fx with no targets just idles
- [ ] Clock runs on game time when every target is in the game layer, else real time
- [ ] Game time is the change of `m_gameState.m_totalTime` around a `GJBaseGameLayer::update` hook, so pause, editor playtest pause and time warp apply
- [ ] Real time is `CCDirector::getDeltaTime()`, not scheduler dt (time warp scales that)

## Suppression

- [ ] `vfx::suppress(filter, reason) -> Suppression`, released when the token drops
- [ ] Suppressed fx are hidden with a frozen clock, resume where they were
- [ ] Tokens stack, fx stays suppressed while any token matches
- [ ] `{.self = true}` replaces `stopAll` / `resumeAll`

## Context loss

- [ ] GL generation counter, every GL object stamped, stale stamp rebuilds lazily on next draw
- [ ] Never `glDelete*` a stale name, the new context reuses the integers
- [ ] Teardown in a `GameManager::reloadAllStep2` pre-hook when `m_switchModes`, old context still current
- [ ] Bump the generation there unconditionally, a no-op toggle only costs a rebuild
- [ ] Drop held `CCTexture2D` refs there too, re-resolve `Frame` and `File` textures on `GameEvent::TexturesLoaded`
- [ ] Mobile bumps on `EVENT_COME_TO_FOREGROUND`, with a per-frame `eglGetCurrentContext` compare on Android as fallback
- [ ] `WindowResizeEvent` is only a hint, it carries the design size in points, size targets from the viewport
- [ ] Fx handles and params survive all of it, no restart popup

## Debugging

- [ ] `vfx::list()`
- [ ] `vfx::reload(name)` keeps running fx and params

## Release

- [ ] `about.md` with credits, `logo.png`, `support.md`, changelog in index format, `issues` in mod.json
- [ ] Modder docs with the shader format, targets, the no-calls-before-`ModsLoaded` rule and a short example per feature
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
- [ ] Render scale and quality as Geode settings, Geode v6 already rescales scissor by `GL_VIEWPORT` on win and mac (`CCRenderTextureScissorFix`), add only the origin and android and ios
- [ ] Accessibility Geode settings for intensity, reduce flashes, disable all
- [ ] Debug node registered with `devtools::registerNode` (optional `geode.devtools`, no page API), per-fx GPU timings
- [ ] Hot reload by polling `asp::fs::metadata` mtime in dev builds, Geode v6 has no file watcher
- [ ] Move LuauAPI's `CCViewportFrame` (`src/render3d/viewport`) into imeslib
- [ ] Luau binding
