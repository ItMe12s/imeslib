# imeslib to do list

High-level API via Geode event exports.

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
    struct GameView { bool hud = false; };
    using Texture = std::variant<Ref<CCTexture2D>, Frame, File, GameView>;
    using Value = std::variant<bool, int, float, CCPoint, std::array<float, 3>, std::array<float, 4>,
                               ccColor4F, std::vector<float>, Texture>;
    using Params = std::vector<std::pair<std::string, Value>>;
    struct Game { bool hud = false; };
    struct Scene {};
    struct Node { WeakRef<CCNode> node; float padding = 0.f; };
    struct Hud {};
    struct Material { WeakRef<CCNode> node; };
    using Target = std::variant<Game, Scene, Node, Hud, Material>;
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
- [x] Header defines `MY_MOD_ID "imes.imeslib"` before `<Geode/loader/EventExport.hpp>`
- [x] One `.cpp` defines `GEODE_DEFINE_EVENT_EXPORTS`
- [x] Exports are free functions taking `Fx` by value
- [x] `Fx` methods are inline forwarders, exports can't be const members
- [x] Exported signatures only use comma-free aliases (`Params`, `Value`, `Target`)
- [x] Wrappers default `Mod* caller = Mod::get()` so imeslib knows the owner
- [x] `vfx::apiVersion()` export, returns 0 when imeslib is missing
- [x] `imeslibtester/` mod with imeslib as an optional dependency
- [x] Tester scenarios toggle with keys 1-9 and 0, `-` and `+` change the page
- [ ] Tester covers every API (targets, steps, priority, suppress, context loss)

## GL base

- [x] Compile with raw GL
- [x] Prelude `#version 100` on mobile, `#version 110` on desktop
- [x] `highp` when `GL_FRAGMENT_PRECISION_HIGH`, else `mediump`
- [x] `GL_OES_standard_derivatives` enabled on mobile when present, no other extensions
- [x] Full GL state guard ported from Better Visuals
- [x] Guard also saves blend func, write masks, scissor box and active texture unit
- [x] Bind and delete through cocos' `ccGL*` helpers so its GL state cache stays in sync
- [x] Never `ccGLInvalidateStateCache` mid-frame
- [x] Color targets are unsized `GL_RGBA` / `GL_UNSIGNED_BYTE` textures
- [x] Stencil is packed `GL_DEPTH24_STENCIL8` when the FBO accepts it, else `GL_STENCIL_INDEX8`
- [x] Realloc targets only on size change
- [x] One capture texture per target, multi-pass chains draw into a per-target pool matched by size
- [x] Clears run with scissor off and write masks forced on, then restore
- [x] Failed program or target logs once and the fx is skipped, never retried per frame
- [x] No blit, `glCopyTex*`, VAOs or sized color formats (GLES2)
- [x] Portability lint in CI (port `check_portability.py` from Better Visuals)

## Shaders

- [x] Author writes `vec4 effect(vec4 scene, vec2 uv)`, imeslib owns `main()`
- [x] Transparent targets (`Node`, `Hud`) un-premultiply around `effect()`, authors skip alpha
- [x] `sceneAt(uv)` samples `u_scene` un-premultiplied, use it over `texture2D(u_scene, uv)`
- [x] `main()` mixes `u_input` and the effect output by the reserved `u_intensity`
- [x] Middle steps of a multi-step fx run at full intensity
- [x] Multi-step fx mix the last step with the first step's input, check tester key 6
- [ ] GLSL ES 1.00 rules (`texture2D`, const loop bounds, bit ops go through `imes.imeslib/bits.glsl`)
- [x] Built-in uniforms `u_time`, `u_delta`, `u_resolution`, `u_texel`, `u_sceneTexel`, `u_scene`, `u_input`, `u_prev`
- [x] `u_prev` is this pass's output from the last frame on the same target
- [x] `u_prev` texture only allocated when the shader uses it
- [x] `#include "file.glsl"` with `#line` remap, ported from the vfxtest loader
- [x] Stdlib `imes.imeslib/hash.glsl`, `noise`, `sdf`, `color`, `easing`, `bits`, all ES 1.00 safe
- [x] Noise vendored from stegu webgl-noise (MIT), no lygia
- [x] Sdf and cosine palette written from scratch, IQ's articles state no license
- [x] MIT header kept in `noise.glsl`, credits in `README.md`
- [x] Find dependent mods by scanning loaded mods at startup, then `ModStateEvent`
- [x] Register every `*.glsl` in their resources as `modid/name` (file name without `.glsl`)
- [x] Include-only files register too, `create` on one fails with no `effect()`
- [ ] `resources.files` copies flat, shader file names must be unique per mod
- [x] Optional `<name>.glsl.json` sidecar with typed defaults, `min` and `max`
- [x] Bad sidecar -> `Err` from `create` and `load` with file, key and reason
- [x] Sidecar defaults seed params at `create`, caller params win
- [x] `vfx::info(shader)` returns sidecar defaults and ranges, ranges never clamp
- [x] `vfx::load(name, file) -> Result<>` for runtime sources
- [x] `vfx::load` reads the sidecar next to the file
- [x] `vfx::shaders()`
- [x] Shaders are public, any mod can create fx from `modid/name`
- [x] Sources load through `CCFileUtils::fullPathForFilename`, texture packs can replace them
- [x] Compile error -> `Err` with GL log, file and line
- [x] Over 16 vec4 fragment uniforms or 8 samplers (GLES2 minimums) -> `Err` everywhere

## Capture

- [x] `GJBaseGameLayer::visit` and scene `CCNode::visit` hooks at `Priority::VeryLatePost`
- [x] Hooks register disabled, toggled on only while some fx uses that target kind
- [x] Re-entrancy guard per target kind, `Game` nests inside `Scene`
- [x] Read caller FBO and viewport at visit time, last fx writes straight back to them
- [x] Capture FBO covers the whole caller framebuffer (viewport origin and size)
- [x] Screen captures leave GD's viewport and scissor calls untouched
- [x] Re-set the viewport after nested `CCRenderTexture`s (GD's ShaderLayer)
- [x] Skip a target's capture when it has no shown fx
- [x] `Game` captures `GJBaseGameLayer`, PlayLayer and editor incl. playtest
- [x] `Game` captures after GD's shader triggers
- [x] `Game` captures clear to opaque black like GD's default framebuffer
- [x] HUD is the game layer's children above z 2 (UILayer, `EditorUI`, progress bar, labels)
- [x] `Game{.hud = false}` hides the HUD during the capture
- [x] The HUD draws after the fx with `kmGLPushMatrix`, `transform()`, `visit()`
- [x] `Hud{}` runs on the HUD only, between `hud = false` and `hud = true` Game fx
- [x] An fx with both `Game{}` and `Hud{}` runs once on each
- [x] HUD-only capture clears to transparent and composites premultiplied
- [x] `Scene` captures the running scene with its popups
- [x] Geode notifications and the FPS label stay outside `Scene`
- [x] `Node{node, padding}` bounds are the node's contentSize AABB with `padding` in screen points
- [x] The node subtree renders into a target of that size, fx runs, result draws in place
- [x] Node capture through the same `CCNode::visit` hook, enabled while node fx exist
- [x] One set lookup per `visit` call
- [x] Children of a `CCSpriteBatchNode` can't be targets, batch nodes draw them without `visit`
- [x] Classes that override `visit` without calling `CCNode::visit` can't be targets
- [x] Node targets clear to transparent
- [x] Additive and non-premultiplied content gets slightly dim edges, like GD's ShaderLayer
- [x] Node targets composite premultiplied (`GL_ONE, GL_ONE_MINUS_SRC_ALPHA`)
- [x] Node composite keeps the caller's scissor and stencil, clipped parents still clip
- [x] Toggled `setScissorInPoints` hook offsets descendant scissors by the node rect origin
- [x] Poll every `WeakRef` each frame, else the node is never freed

## Fx

- [x] `Fx::create(shader, params) -> Result<Fx>`
- [x] `Fx::create({shaderA, shaderB}, params)` runs the steps in order
- [x] Each step reads the previous step's output
- [x] Steps show, hide and fade as one fx
- [x] Steps suppress as one fx
- [x] `fx.addTarget(target)` / `fx.removeTarget(target)`
- [x] Adding a target the fx already has updates it in place
- [x] One fx on several targets renders once per target, shared params and clock
- [x] Fx on one target chain by priority, each reads the previous output
- [x] `fx.setPriority(Priority::VeryLate)` takes `geode::Priority` values, default `Normal`
- [x] Lower priority runs first, equal runs in creation order
- [x] `fx.setPriorityAfter("mod.id")` / `fx.setPriorityBefore("mod.id")`
- [x] Orders against all fx of that mod on the same target, no-op when the mod is absent
- [x] `fx.show(fade)` / `fx.hide(fade)` fade in and out
- [x] `fx.pause()` / `fx.resume()` freeze and unfreeze its clock and tweens
- [x] `fx.setPersist(true)` keeps the fx alive when its targets die
- [x] Persisted fx keep `Game` and `Hud` targets on level exit
- [x] `fx.destroy()`
- [x] `fx.isValid()` / `fx.isShown()` / `fx.isPaused()`
- [x] `vfx::StateEvent` is `Event<StateEvent, bool(State), void(uint64_t fx)>`
- [x] `StateEvent` is sent from the main thread only
- [x] `fx.onState(geode::CopyableFunction) -> ListenerHandle` is a one-line wrapper over it
- [x] `vfx::play(shader, target, params, duration) -> Result<Fx>` one-shot
- [x] `vfx::play` fx is destroyed on the fx clock
- [x] `vfx::play` takes steps

## Params

- [x] `fx.param("key") -> Param`, store it to skip the name lookup
- [x] `param = value` / `Value v = param`, with overloads so `param = 0.5` works
- [x] Multi-step params are keyed by step index (`"0.size"`)
- [x] Single-step params keep plain keys
- [x] `fx.set(params)` batch
- [x] Active uniforms recorded per program with location, type and size, built-ins skipped
- [x] Type checked against the uniform from GL introspection, mismatch logs once
- [x] `std::vector<float>` fills `float[N]`, `vec2[N]`, `vec3[N]` or `vec4[N]` uniforms
- [x] Uniforms an fx has no param for reset to zero each draw
- [x] Shared programs don't leak values between fx
- [x] `File` textures load through `CCTextureCache`, `Frame` through `CCSpriteFrameCache`
- [x] `GameView` textures read the game layer after its Game fx, `hud` picks with or without HUD
- [x] `GameView` `_rect` is the whole screen, Node fx map their own uv onto it
- [x] Sidecar texture defaults take `{"frame": name}`, `{"file": path}` or `{"view": hud}`
- [x] A last step using `u_prev` draws once into its prev target, then copies to the caller
- [x] Texture params set `<key>_rect` when declared, y-up uv rect of the image or atlas frame
- [x] Texture params bind on units 1 to 5, 2 to 5 when the shader uses `u_prev`, rotated frames log once
- [x] Unit 0 is the scene, 1 `u_prev` when used, 6 the fx input, 7 a clear texture
- [x] A caller-built `CCTexture2D` (`initWithData`, `setAliasTexParameters()`) as a `Ref<CCTexture2D>` param works as a data texture, set it again after `TexturesLoaded`
- [x] `param.tween(to, info)` with Roblox `TweenInfo`
- [x] `TweenInfo` has time, style, direction, repeat, reverses and delay
- [x] Fx clock steps tweens, no cocos actions, so tweens follow pause and time warp
- [x] New tween on a param replaces the old one, vec and color tween per component
- [x] Direct `param = value` or `fx.set` cancels that param's tween
- [x] Own easing for every Roblox `EasingStyle` and `EasingDirection`
- [x] Curves match `TweenService:GetValue` to 5 decimals
- [x] Delay and repeat timing match live tweens
- [x] `fx.show(fade)` / `fx.hide(fade)` take a `TweenInfo`, default instant

## Material

- [x] `vec4 material(color, uv, local)` with imeslib owning the vertex shader and `main()`
- [x] Raw GL compile wrapped in a bare `CCGLProgram`, cocos aborts on compile errors
- [x] One pooled program per fx
- [x] Params upload in the fx clock and on set
- [x] No texture params
- [x] Builtins `u_time`, `u_delta` and `u_intensity`
- [x] Only nodes on the stock `PositionTextureColor` program, batched sprites rejected
- [x] One material per node, a second replaces the first and logs
- [x] Restore only if the node still has our program
- [x] Children draw normally
- [x] `discard` ignores fade, return `vec4(0.0)` instead
- [x] Wrong target kind logs once, `play` returns `Err`
- [x] Material shaders can't be steps
- [x] `vec2[]` and `vec3[]` from `std::vector<float>`
- [x] Context loss resets programs in place
- [ ] Tester covers material fullscreen toggle

## Pass graphs

- [x] `<name>.fx.json` in a dependent mod's resources registers as `modid/<name>`
- [x] A `.glsl` and a `.fx.json` with the same name, the first one found wins and the other logs a warning
- [x] `vfx::load(name, file)` takes a `.fx.json` too
- [x] Root `{"passes": [...]}`, unknown fields are an error
- [x] Pass fields `name`, `shader`, `scale`, `inputs`, `params`, `filter`
- [x] A `shader` without `/` is the graph's own mod
- [x] Parsed at `create`, shaders from other mods resolve
- [x] Bad graph -> `Err` with file, pass and reason
- [x] Graphs can't be fx steps or passes, material shaders can't be passes
- [x] `inputs` bind an earlier pass's output to an active `sampler2D` uniform
- [x] `params` are typed by the uniform, same parser as the sidecar
- [x] Defaults are sidecar, then graph `params`, then caller params
- [x] Keys are plain with one pass, else `<pass name>.<key>`
- [x] `vfx::info(graph)` returns the merged defaults with the same keys
- [x] Setting a graph input uniform warns once and is ignored
- [x] `scale` in (0, 1], the last pass is 1
- [x] `u_resolution` and `u_texel` use the pass size
- [x] Targets come from a per-capture pool matched by size
- [x] An output returns to the pool after its last reader
- [x] Pool entries unused for a frame are released
- [x] A plain linear chain renders as before
- [x] Input samplers bind after the texture params, no free unit warns once
- [x] Any pass using `u_prev` gets its own prev targets at its own size
- [x] `filter` is `linear` or `nearest`, set on the producer's texture before it is read
- [x] Context loss releases or forgets the pool and every prev target
- [x] Tester bloom graph, keys in the log are prefixed
- [x] Tester pixelate nearest looks blocky, linear looks soft
- [x] Tester pack16 is all green
- [x] Tester feedback middle trails
- [x] Tester graph errors logs one `Err` per file

## Render scale

- [x] Settings `render-scale` (0.25 to 3), `upscaler` (Nearest, Bilinear, FSR 1) and `fsr-strength` (0 to 1)
- [x] Only the world capture scales, the HUD, EditorUI and menus stay native
- [x] `Game{hud=false}` fx run at internal size, other fx run at output size
- [x] Resolve picks a copy, `imes.imeslib/ssaa` or the upscaler
- [x] `imes.imeslib/ssaa` uses bilinear taps for scale above 1
- [x] `imes.imeslib/fsr` is EASU only, no RCAS
- [x] Size clamps to `GL_MAX_TEXTURE_SIZE` and `GL_MAX_VIEWPORT_DIMS`
- [x] Viewport rescale hook for `CCRenderTexture::end`
- [x] Scissor fix, desktop subtracts the origin after Geode's fix, mobile scales the box
- [x] Corrections only apply while the capture's own framebuffer is bound
- [x] Builtin `u_sceneTexel`
- [x] Resources split into category folders and copied flat, lint for duplicate names
- [x] Shader-trigger levels get no GPU saving, GD's ShaderLayer render texture is frame size
- [ ] Tester render scale, world sharpness changes and the HUD and pause menu stay sharp
- [ ] Tester upscaler, Nearest is blocky, Bilinear is soft and FSR 1 has sharper edges
- [ ] Tester clipped world node keeps its place and size at every scale

## Lifetime

- [x] `Game` and `Hud` targets are removed on level exit, node targets with the node
- [x] Level exit is `GJBaseGameLayer::get()` changing, tracked by a compare-only raw pointer
- [x] Never `PlayLayer::onExit` for level exit
- [x] Fx dies when its last target dies, unless persisted
- [x] `removeTarget` never kills the fx, an fx with no targets just idles
- [x] Clock runs on game time when every target is in the game layer, else real time
- [x] Game time sums `dt` in a `GJBaseGameLayer::update` hook
- [x] Game time is frozen in the editor outside playtest
- [x] Real time is `CCDirector::getDeltaTime()`, not scheduler dt (time warp scales that)

## Suppression

- [x] `vfx::suppress(filter) -> Suppression`, released when the token drops
- [x] Suppressed fx are hidden with a frozen clock, resume where they were
- [x] Tokens stack, fx stays suppressed while any token matches
- [x] `Filter{.self = true}` suppresses the caller's own fx
- [x] `fx.isSuppressed()`, a fx created under a matching token starts suppressed

## Context loss

- [x] Desktop deletes targets and programs in a `reloadAllStep2` pre-hook
- [x] Nothing draws from step 2 to step 5, every program is 0 so chains are empty
- [x] Desktop rebuilds in a `reloadAllStep5` post-hook, after Geode restores the search paths
- [x] Rebuild recompiles shaders used by live fx, targets realloc on the next draw
- [x] Android forgets every name on `EVENT_COME_TO_FOREGROUND`, then rebuilds
- [x] Never `glDelete*` a stale name, the new context reuses the integers
- [x] Drop held `CCTexture2D` refs on `TexturesUnloaded`
- [x] Raw texture params clear on unload, mods set them again
- [x] Re-resolve `Frame` and `File` textures on `GameEvent::TexturesLoaded`
- [x] Size targets from the viewport, `WindowResizeEvent` is only a hint
- [x] Fx handles and params survive it, no restart popup

## Debugging

- [x] `vfx::list()`

## Release

- [x] `README.md` with credits (no `about.md`), `logo.png`, `support.md`
- [ ] Short docs example per feature

## More features

- [ ] Anchor to `GameObject` / `PlayerObject` with auto uniforms `u_anchor`, `u_zoom`
- [ ] Music time mode
- [ ] Blend modes
- [ ] God rays graph (bloom and blur are in the tester)
- [ ] Steps take an optional `input` (scene or an earlier step) and `scale`
- [ ] Merge consecutive steps that only use their `scene` argument into one program
- [ ] Built-in pack with bloom, blur, vignette, chromatic, grayscale and more
- [ ] Built-in pack written from scratch and not RobTop's GLSL
- [ ] Fx output as a texture param, the fx keeps its own output texture
- [ ] Output readers earlier in the frame get last frame's output
- [ ] Param tween sequences through `CCSequence`, `CCDelayTime` and `CCCallFunc`
- [ ] No custom keyframe system
- [ ] Accessibility Geode settings for intensity, reduce flashes, disable all
- [ ] Debug node via `devtools::registerNode` (optional `geode.devtools`, no page API)
- [ ] Per-fx GPU timings in the debug node
- [ ] Move LuauAPI's `CCViewportFrame` (`src/render3d/viewport`) into imeslib
- [ ] Luau binding
