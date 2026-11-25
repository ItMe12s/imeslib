# imeslib to do list

High-level C++ API via Geode event exports.
imeslib owns all capturing and GL.

## Ideas

- Fx owned by creating mod
- `Result` only on `create` and `load`, everything else logs once and no-ops
- Soft dependency, one header `include/vfx.hpp`, consumers include `<imes.imeslib/vfx.hpp>`
- One shared capture per target per frame, replaces per-mod `visit` hooks
- Header types are frozen within a major version, semver for every change

## Types

```cpp
namespace imeslib::vfx {
    struct Fx { uint32_t id = 0; uint32_t gen = 0; };
    struct Frame { std::string name; };
    struct File { asp::fs::Path path; };
    using Texture = std::variant<Ref<CCTexture2D>, Frame, File>;
    using Value = std::variant<bool, int, float, CCPoint, std::array<float, 3>, std::array<float, 4>,
                               ccColor4F, std::vector<float>, Texture>;
    using Params = std::vector<std::pair<std::string, Value>>;
    struct Game { bool hud = false; };
    struct Scene {};
    struct Node { WeakRef<CCNode> node; float padding = 0.f; };
    struct Hud {};
    using Target = std::variant<Game, Scene, Node, Hud>;
    enum class EasingStyle { Linear, Sine, Back, Quad, Quart, Quint, Bounce, Elastic, Exponential, Circular, Cubic };
    enum class EasingDirection { In, Out, InOut };
    struct TweenInfo { float time = 1.f; EasingStyle style = EasingStyle::Quad;
                       EasingDirection direction = EasingDirection::Out;
                       int repeatCount = 0; bool reverses = false; float delay = 0.f; };
    struct Filter { bool self = false; bool others = false; std::vector<std::string> mods, shaders; };
    enum class State { Shown, Hidden, Paused, Resumed, Suppressed, Released, Destroyed };
}
```

## Setup

- [x] mod.json `"api": {"include": ["include/vfx.hpp"]}`
- [x] Header does `#define MY_MOD_ID "imes.imeslib"` before including `<Geode/loader/EventExport.hpp>`, one `.cpp` defines `GEODE_DEFINE_EVENT_EXPORTS`
- [x] Exports are free functions taking `Fx` by value, `Fx` methods are inline forwarders (exports can't be const members)
- [x] Exported signatures only use comma-free aliases (`Params`, `Value`, `Target`)
- [x] Wrappers take `Mod* caller = Mod::get()` as a default argument so imeslib knows the owner
- [x] `vfx::apiVersion()` export, returns 0 when imeslib is missing
- [ ] `imeslibtester/` mod with imeslib as an optional dependency, uses every API (targets, steps, priority, suppress, context loss)

## GL base

- [x] Compile with raw GL
- [x] Prelude `#version 100` on mobile, `#version 120` on desktop
- [x] `highp` when `GL_FRAGMENT_PRECISION_HIGH`, else `mediump`
- [x] `GL_OES_standard_derivatives` enabled on mobile when present, no other extensions
- [x] Full GL state guard ported from Better Visuals, extended with blend func, write masks, scissor box, active texture unit
- [x] Bind, restore and delete through `ccGLUseProgram`, `ccGLBindTexture2DN`, `ccGLBlendFunc`, `ccGLEnableVertexAttribs`, `ccGLDeleteProgram`, `ccGLDeleteTextureN` so cocos' GL state cache stays in sync, never `ccGLInvalidateStateCache` mid-frame
- [x] Color targets are unsized `GL_RGBA` / `GL_UNSIGNED_BYTE` textures
- [x] Stencil is packed `GL_DEPTH24_STENCIL8` when the FBO accepts it, else `GL_STENCIL_INDEX8`
- [x] Realloc targets only on size change
- [x] Two-texture ping-pong per target
- [x] Clears run with scissor off and write masks forced on, then restore
- [x] Failed program or target logs once and the fx is skipped, never retried per frame
- [x] No blit, `glCopyTex*`, VAOs or sized color formats (GLES2)
- [x] Portability lint in CI (port `check_portability.py` from Better Visuals)

## Shaders

- [x] Author writes `vec4 effect(vec4 scene, vec2 uv)`, imeslib owns `main()`
- [x] Transparent targets (`Node`, `Hud`) un-premultiply before `effect()` and re-premultiply after in `main()`, authors never handle alpha
- [x] `sceneAt(uv)` samples `u_scene` un-premultiplied, use it over `texture2D(u_scene, uv)`
- [x] `main()` mixes input and effect output by the reserved `u_intensity`, authors never touch it
- [ ] Multi-step fx mix the last step's output with the first step's input
- [ ] GLSL ES 1.00 rules (`texture2D`, const loop bounds, no bit ops)
- [x] Built-in uniforms `u_time`, `u_delta`, `u_resolution`, `u_texel`, `u_scene`
- [ ] `u_prev` is this fx's output from the last frame on the same target, texture only allocated when the shader uses it
- [ ] `#include "file.glsl"` with `#line` remap, ported from the vfxtest loader
- [ ] Stdlib `imeslib/hash`, `noise`, `sdf`, `color`, `easing`, all ES 1.00 safe
- [ ] Noise vendored from stegu webgl-noise, sdf from Inigo Quilez, check both licenses, keep license headers in the files and credit in `about.md`, no lygia
- [x] Find dependent mods with a scan of loaded mods at startup and `ModStateEvent` after, register every `*.fsh` in their resources as `modid/name` (file name without `.fsh`)
- [ ] `resources.files` copies flat, shader file names must be unique per mod
- [ ] Optional `.json` sidecar with param defaults and ranges
- [x] `vfx::load(name, file) -> Result<>` for runtime sources
- [ ] `vfx::load` takes default params
- [x] `vfx::shaders()`
- [x] Shaders are public, any mod can create fx from `modid/name`
- [x] Sources load through `CCFileUtils::fullPathForFilename("modid/name.fsh", true)` so texture packs can replace them
- [x] Compile error -> `Err` with GL log, file and line
- [ ] More than 16 vec4 fragment uniforms or 8 samplers (GLES2 minimums) -> `Err` on every platform

## Capture

- [x] `GJBaseGameLayer::visit` and scene `CCNode::visit` hooks at `Priority::VeryLate`, registered disabled and toggled on only while some fx uses that target kind
- [x] Re-entrancy guard per target kind, `Game` nests inside `Scene`
- [x] Read caller FBO and viewport at visit time, last fx writes straight back to them
- [x] Capture FBO covers the whole caller framebuffer (viewport origin and size), GD's viewport and scissor calls stay untouched, no viewport or scissor hooks
- [ ] Re-set the viewport after nested `CCRenderTexture`s (GD's ShaderLayer), their `end()` resets it to the full default
- [x] Skip a target's capture when it has no shown fx
- [ ] `Game` captures `GJBaseGameLayer`, PlayLayer and editor incl. playtest, after GD's shader triggers
- [x] `Game` captures clear to opaque black like GD's default framebuffer
- [x] HUD is the game layer's children with z above 2 (UILayer, `EditorUI`, progress bar, labels)
- [x] `Game{.hud = false}` hides the HUD during the capture and draws it after the fx with `kmGLPushMatrix`, `transform()`, `visit()`
- [x] `Hud{}` runs on the HUD only, between `hud = false` and `hud = true` Game fx, an fx with both `Game{}` and `Hud{}` runs once on each
- [x] HUD-only capture clears to transparent and composites premultiplied, same path as node targets
- [x] `Scene` captures the running scene incl. popups, Geode notifications and the FPS label stay outside
- [ ] `Node{node, padding}` renders the node subtree into a target sized to its bounds and `padding`, fx runs, result draws in place
- [ ] Node capture through the same `CCNode::visit` hook, enabled while node fx exist, one set lookup per call
- [ ] Children of a `CCSpriteBatchNode` can't be targets, batch nodes draw them without `visit`
- [ ] Node targets clear to transparent, additive and non-premultiplied content gets slightly dim edges like GD's ShaderLayer
- [ ] Node targets composite premultiplied (`GL_ONE, GL_ONE_MINUS_SRC_ALPHA`)
- [ ] Node targets render with scissor off, scissor-clipped descendants (GD scroll lists) don't clip inside them
- [x] Poll every `WeakRef` each frame, else the node is never freed

## Fx

- [x] `Fx::create(shader, params) -> Result<Fx>`
- [ ] `Fx::create({shaderA, shaderB}, params)` runs the steps in order, each reads the previous output
- [ ] Steps show, hide, fade and suppress as one fx
- [x] `fx.addTarget(target)` / `fx.removeTarget(target)`, adding one it already has updates it in place
- [ ] One fx on several targets renders once per target with shared params and clock, ping-pong textures reused
- [ ] Fx on one target chain by priority, each reads the previous output
- [ ] `fx.setPriority(Priority::VeryLate)` with `geode::Priority` values, default `Normal`, lower runs first, equal runs in creation order
- [ ] `fx.setPriorityAfter("mod.id")` / `fx.setPriorityBefore("mod.id")` orders against all fx of that mod on the same target, no-op when the mod is absent
- [x] `fx.show(fade)` / `fx.hide(fade)` fade in and out
- [x] `fx.pause()` / `fx.resume()` freeze and unfreeze its clock and tweens
- [x] `fx.setPersist(true)` keeps the fx alive when its targets die, and its `Game` and `Hud` targets on level exit
- [x] `fx.destroy()`
- [x] `fx.isValid()` / `fx.isShown()` / `fx.isPaused()`
- [x] `vfx::StateEvent` as `Event<StateEvent, bool(State), void(uint64_t fx)>`, sent from the main thread only
- [x] `fx.onState(geode::CopyableFunction) -> ListenerHandle` is a one-line wrapper over it
- [x] `vfx::play(shader, target, params, duration) -> Result<Fx>` one-shot, destroyed on the fx clock
- [ ] `vfx::play` takes steps

## Params

- [x] `fx.param("key") -> Param`, store it to skip the name lookup
- [x] `param = value` / `Value v = param`, with overloads so `param = 0.5` works
- [ ] In a multi-step fx, params are `shader.key` (`"pixelate.size"`)
- [x] `fx.set(params)` batch
- [x] Active uniforms recorded per program with location, type and size, built-ins skipped
- [x] Type checked against the uniform from GL introspection, mismatch logs once
- [x] `std::vector<float>` fills `float[N]` or `vec4[N]` uniforms
- [x] Uniforms an fx has no param for reset to zero each draw, shared programs don't leak values
- [x] `File` textures load through `CCTextureCache`, `Frame` through `CCSpriteFrameCache`
- [x] Texture params set `<key>_rect` when declared, y-up uv rect of the image or atlas frame
- [x] Texture params bind on units 1 to 7, unit 0 is the scene, rotated frames log once
- [x] `param.tween(to, info)` with Roblox `TweenInfo` (time, style, direction, repeat, reverses, delay)
- [x] Fx clock steps tweens, no cocos actions, so tweens follow pause and time warp
- [x] New tween on a param replaces the old one, vec and color tween per component
- [x] Direct `param = value` or `fx.set` cancels that param's tween
- [x] Own easing for every Roblox `EasingStyle` and `EasingDirection`
- [x] Curves match `TweenService:GetValue` to 5 decimals, delay and repeat timing match live tweens
- [x] `fx.show(fade)` / `fx.hide(fade)` take a `TweenInfo`, default instant

## Lifetime

- [x] `Game` and `Hud` targets are removed on level exit, node targets with the node
- [x] Level exit is `GJBaseGameLayer::get()` changing from a compare-only raw pointer, never `PlayLayer::onExit`
- [x] Fx dies when its last target dies, unless persisted
- [x] `removeTarget` never kills the fx, an fx with no targets just idles
- [x] Clock runs on game time when every target is in the game layer, else real time
- [x] Game time sums `dt` in a `GJBaseGameLayer::update` hook, frozen in the editor outside playtest
- [x] Real time is `CCDirector::getDeltaTime()`, not scheduler dt (time warp scales that)

## Suppression

- [ ] `vfx::suppress(filter) -> Suppression`, released when the token drops
- [ ] Suppressed fx are hidden with a frozen clock, resume where they were
- [ ] Tokens stack, fx stays suppressed while any token matches
- [ ] `Filter{.self = true}` suppresses the caller's own fx

## Context loss

- [x] Desktop deletes targets and programs in a `reloadAllStep2` pre-hook while the old context is current
- [x] Nothing draws from step 2 to step 5, every program is 0 so chains are empty
- [x] Desktop rebuilds in a `reloadAllStep5` post-hook, after Geode restores the search paths
- [x] Rebuild recompiles shaders used by live fx, targets realloc on the next draw
- [x] Android forgets every name on `EVENT_COME_TO_FOREGROUND`, then rebuilds
- [x] Never `glDelete*` a stale name, the new context reuses the integers
- [x] Drop held `CCTexture2D` refs on `TexturesUnloaded`, raw texture params clear and mods set them again
- [x] Re-resolve `Frame` and `File` textures on `GameEvent::TexturesLoaded`
- [x] Size targets from the viewport, `WindowResizeEvent` is only a hint
- [x] Fx handles and params survive it, no restart popup

## Debugging

- [x] `vfx::list()`
- [ ] `vfx::reload(name)` keeps running fx and params

## Release

- [ ] `about.md` with credits, `logo.png`, `support.md`, changelog in index format, `issues` in mod.json
- [ ] Modder docs with the shader format, targets, the no-calls-before-`ModsLoaded` rule and a short example per feature
- [ ] Index checklist from the vault (`Index Publishing`, `Index Review Standards`)

## More features

- [ ] Anchor to `GameObject` / `PlayerObject` with auto uniforms `u_anchor`, `u_zoom`
- [ ] Music time mode
- [ ] Blend modes
- [ ] Pass graphs, steps with optional `input` (scene or an earlier step) and `scale` for bloom, blur, god rays
- [ ] Merge consecutive steps that only use their `scene` argument into one program, fewer passes
- [ ] Built-in pack with basic fx like bloom, blur, vignette, chromatic, grayscale, etc., written from scratch, also not RobTop's GLSL
- [ ] Fx output as a texture param, keeps its own output texture, readers earlier in the frame get last frame's
- [ ] Sequences through `CCSequence` / `CCDelayTime` / `CCCallFunc` of param tweens, no custom keyframe system
- [ ] Render scale and quality as Geode settings, Geode v6 already rescales scissor by `GL_VIEWPORT` on win and mac (`CCRenderTextureScissorFix`), add only the origin and android and ios
- [ ] Accessibility Geode settings for intensity, reduce flashes, disable all
- [ ] Debug node registered with `devtools::registerNode` (optional `geode.devtools`, no page API), per-fx GPU timings
- [ ] Hot reload by polling `asp::fs::metadata` mtime in dev builds, Geode v6 has no file watcher
- [ ] Move LuauAPI's `CCViewportFrame` (`src/render3d/viewport`) into imeslib
- [ ] Luau binding
