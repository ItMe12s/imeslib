# imeslib to do list

High-level API via Geode event exports.

## Ideas

- Fx owned by the mod that made it
- Only `create` and `load` return `Result`
- Everything else logs once and no-ops
- Soft dependency, one header, consumers include `<imes.imeslib/vfx.hpp>`
- One shared capture per target per frame, no per-mod `visit` hooks
- Header types frozen within a major version
- Semver for every change

## Types

```cpp
namespace imeslib::vfx {
    struct Fx { uint32_t id = 0; uint32_t gen = 0; };
    struct Frame { std::string name; };
    struct File { asp::fs::Path path; };
    struct GameView { bool hud = false; };
    struct FxOutput { uint32_t id = 0; uint32_t gen = 0; std::optional<Target> target;
                      explicit FxOutput(Fx fx, std::optional<Target> target = std::nullopt); };
    using Texture = std::variant<Ref<CCTexture2D>, Frame, File, GameView, FxOutput>;
    using Value = std::variant<bool, int, float, CCPoint, std::array<float, 3>, std::array<float, 4>,
                               ccColor4F, std::vector<float>, Texture>;
    using Params = std::vector<std::pair<std::string, Value>>;
    struct Pass { std::string name; std::string shader; float scale = 1.f;
                  std::vector<std::pair<std::string, std::string>> inputs; Params params;
                  bool nearest = false; };
    struct Game { bool hud = false; };
    struct Scene {};
    struct Node { WeakRef<CCNode> node; float padding = 0.f; };
    struct Hud {};
    struct Material { WeakRef<CCNode> node; };
    using Target = std::variant<Game, Scene, Node, Hud, Material>;
    enum class EasingStyle { Linear, Sine, Back, Quad, Quart, Quint, Bounce, Elastic, Exponential, Circular, Cubic };
    enum class EasingDirection { In, Out, InOut };
    enum class Blend { Normal, Add, Multiply, Screen, Overlay, Lighten, Darken, Subtract, Difference,
                       SoftLight, ColorDodge, HardLight, Color };
    struct TweenInfo { float time = 1.f; EasingStyle style = EasingStyle::Quad;
                       EasingDirection direction = EasingDirection::Out;
                       int repeatCount = 0; bool reverses = false; float delay = 0.f; };
    struct Filter { bool self = false; bool others = false; std::vector<std::string> mods, shaders; };
    enum class State { Shown, Hidden, Paused, Resumed, Suppressed, Released, Destroyed };
}
```

## Setup

- [x] mod.json `"api": {"include": ["include/vfx.hpp"]}`
- [x] Header defines `MY_MOD_ID` before `EventExport.hpp`
- [x] One `.cpp` defines `GEODE_DEFINE_EVENT_EXPORTS`
- [x] Exports are free functions taking `Fx` by value
- [x] `Fx` methods are inline forwarders
- [x] Exported signatures use comma-free aliases
- [x] Wrappers default `Mod* caller = Mod::get()`
- [x] `vfx::apiVersion()`, 0 when imeslib is missing
- [x] `imeslibtester/` mod, imeslib optional
- [x] Tester keys 1-9 and 0 toggle scenarios
- [x] Tester `-` and `+` change page
- [x] Tester covers targets
- [x] Tester covers passes
- [x] Tester covers priority
- [x] Tester covers suppress
- [x] Tester covers context loss

## GL base

- [x] Compile with raw GL
- [x] `#version 100` on mobile, `#version 110` on desktop
- [x] `highp` if `GL_FRAGMENT_PRECISION_HIGH`, else `mediump`
- [x] `GL_OES_standard_derivatives` on mobile when present
- [x] No other extensions
- [x] GL state guard ported from Better Visuals
- [x] Guard saves blend func, write masks, scissor box, active unit
- [x] Bind and delete through `ccGL*` helpers
- [x] Never `ccGLInvalidateStateCache` mid-frame
- [x] Color targets are `GL_RGBA` / `GL_UNSIGNED_BYTE`
- [x] Stencil is `GL_DEPTH24_STENCIL8`, fallback `GL_STENCIL_INDEX8`
- [x] Realloc targets only on size change
- [x] One capture texture per target
- [x] Multi-pass uses a per-target pool matched by size
- [x] Clears force scissor off and masks on, then restore
- [x] Failed program or target logs once and skips the fx
- [x] No blit, `glCopyTex*`, VAOs or sized formats
- [x] Portability lint in CI (`check_portability.py`)

## Shaders

- [x] Authors write `vec4 effect(vec4 scene, vec2 uv)`
- [x] imeslib owns `main()`
- [x] `Node` and `Hud` un-premultiply around `effect()`
- [x] `sceneAt(uv)` samples un-premultiplied
- [x] `main()` mixes `u_input` and output by `u_intensity`
- [x] Middle passes run at full intensity
- [x] Last pass mixes with the first pass's input (tester "steps half fade")
- [ ] GLSL ES 1.00 rules: `texture2D`
- [ ] GLSL ES 1.00 rules: const loop bounds
- [ ] GLSL ES 1.00 rules: bit ops through `imes.imeslib/bits.glsl`
- [x] Built-in uniforms `u_time`, `u_delta`, `u_resolution`, `u_texel`, `u_sceneTexel`, `u_scene`, `u_input`, `u_prev`, `u_anchor`, `u_zoom`
- [x] `u_prev` is last frame's output of this pass
- [x] `u_prev` only allocated when used
- [x] `#include "file.glsl"` with `#line` remap
- [x] Stdlib `hash`, `noise`, `sdf`, `color`, `easing`, `bits`
- [x] Stdlib is ES 1.00 safe
- [x] Stdlib `dither`, `shape`, `pattern`, `particle`, `fbm`, more `sdf` and `color`
- [ ] `tools/check.ps1` compiles every shader as ES 100 and 110 with glslangValidator
- [x] Sidecar texture `filter` (`nearest`, `linear`), the shared texture is restored after the pass
- [ ] Tester "texture filter nearest" in game
- [x] Noise from stegu webgl-noise (MIT)
- [x] Sdf and cosine palette written from scratch (IQ has no license)
- [x] MIT header in `noise.glsl`
- [x] Credits in `README.md`
- [x] Find dependent mods by scanning loaded mods at startup
- [x] Then on `ModStateEvent`
- [x] Every `*.glsl` registers as `modid/name`
- [x] Include-only files register too
- [x] `create` on a file with no `effect()` fails
- [ ] Shader file names unique per mod (`resources.files` copies flat)
- [x] Optional `<name>.glsl.json` sidecar with typed defaults, `min`, `max`
- [x] Bad sidecar -> `Err` from `create` and `load`, with file, key and reason
- [x] Sidecar defaults seed params, caller params win
- [x] `vfx::info(shader)` returns defaults and ranges
- [x] Ranges never clamp
- [x] `vfx::load(name, file) -> Result<>`
- [x] `vfx::load` reads the sidecar next to the file
- [x] `vfx::shaders()`
- [x] Any mod can use any `modid/name`
- [x] Load sources via `fullPathForFilename` (texture packs work)
- [x] Compile error -> `Err` with GL log, file, line
- [x] Over 16 vec4 fragment uniforms -> `Err` on every platform
- [x] Over 8 samplers -> `Err` on every platform

## Capture

- [x] Hook `GJBaseGameLayer::visit` and `CCNode::visit` at `VeryLatePost`
- [x] Hooks start disabled
- [x] Hook only on while a fx uses that target kind
- [x] Re-entrancy guard per target kind
- [x] `Game` nests inside `Scene`
- [x] Read caller FBO and viewport at visit time
- [x] Last fx writes straight to the caller FBO
- [x] Capture FBO covers the whole caller framebuffer
- [x] Don't touch GD's viewport and scissor calls
- [x] Re-set viewport after nested `CCRenderTexture`s
- [x] Skip capture when no fx is shown
- [x] `Game` covers PlayLayer, editor and playtest
- [x] `Game` captures after GD's shader triggers
- [x] `Game` clears to opaque black
- [x] HUD is game layer children above z 2
- [x] `Game{.hud = false}` hides the HUD during capture
- [x] HUD draws after the fx
- [x] `Hud{}` runs on the HUD only
- [x] `Hud{}` runs between `hud = false` and `hud = true` fx
- [x] Fx with `Game{}` and `Hud{}` runs once on each
- [x] HUD capture clears transparent
- [x] HUD composites premultiplied
- [x] `Scene` captures the running scene and popups
- [x] Notifications and FPS label stay outside `Scene`
- [x] `Node` bounds are contentSize AABB plus `padding`
- [x] Node subtree renders to its own target
- [x] Node result draws in place
- [x] Node capture uses the same `CCNode::visit` hook
- [x] One set lookup per `visit`
- [x] `CCSpriteBatchNode` children can't be targets
- [x] Nodes whose `visit` skips `CCNode::visit` can't be targets
- [x] Node targets clear transparent
- [x] Additive and non-premultiplied content gets slightly dim edges, like GD's ShaderLayer
- [x] Node composite is `GL_ONE, GL_ONE_MINUS_SRC_ALPHA`
- [x] Node composite keeps caller scissor and stencil
- [x] `setScissorInPoints` hook offsets child scissors
- [x] Poll every `WeakRef` each frame, else the node is never freed

## Fx

- [x] `Fx::create(shader, params) -> Result<Fx>`
- [x] `Fx::create({{.shader = "a"}, {.shader = "b", .scale = 0.5f}}, params)` builds a C++ graph
- [x] Each pass reads the previous output
- [x] Passes show, hide and fade together
- [x] Passes suppress together
- [x] `fx.addTarget(target)` / `fx.removeTarget(target)`
- [x] Re-adding a target updates it
- [x] One fx on many targets renders once per target
- [x] Its targets share params and clock
- [x] Fx on one target chain by priority
- [x] `fx.setPriority(Priority::VeryLate)`, default `Normal`
- [x] Lower priority runs first
- [x] Ties run in creation order
- [x] `fx.setPriorityAfter("mod.id")` / `fx.setPriorityBefore("mod.id")`
- [x] Orders against all fx of that mod on the same target
- [x] No-op if that mod is absent
- [x] `fx.show(fade)` / `fx.hide(fade)`
- [x] `fx.pause()` / `fx.resume()` freeze clock and tweens
- [x] `fx.setPersist(true)` survives target death
- [x] Persisted fx keep `Game` and `Hud` on level exit
- [x] `fx.destroy()`
- [x] `fx.isValid()` / `fx.isShown()` / `fx.isPaused()`
- [x] `vfx::StateEvent` is `Event<StateEvent, bool(State), void(uint64_t fx)>`
- [x] `StateEvent` only from the main thread
- [x] `fx.onState(fn) -> ListenerHandle`, one-line wrapper over it
- [x] `vfx::play(shader, target, params, duration) -> Result<Fx>`
- [x] `vfx::play` destroys on the fx clock
- [x] `vfx::play` takes a `std::vector<Pass>` graph

## Params

- [x] `fx.param("key") -> Param`, store it to skip the lookup
- [x] `param = value` / `Value v = param`
- [x] `param = 0.5` works
- [x] Multi-pass keys are `"0.size"`
- [x] Single-pass keys stay plain
- [x] `fx.set(params)`
- [x] Record active uniforms per program, skip built-ins
- [x] Type checked against the uniform, mismatch logs once
- [x] `std::vector<float>` fills `float[N]` to `vec4[N]`
- [x] Unset uniforms reset to zero each draw
- [x] No value leaks between fx on a shared program
- [x] `File` loads through `CCTextureCache`
- [x] `Frame` loads through `CCSpriteFrameCache`
- [x] `GameView` reads the game layer after its Game fx
- [x] `GameView{hud}` picks with or without HUD
- [x] `GameView` `_rect` is the whole screen
- [x] Node fx map their uv onto `GameView`
- [x] Sidecar textures take `{"frame": name}`, `{"file": path}` or `{"view": hud}`
- [x] Last pass with `u_prev` draws to prev target, then copies out
- [x] `<key>_rect` set when declared, y-up uv
- [x] Texture params on units 1-5
- [x] Units 2-5 when `u_prev` is used
- [x] Rotated frames log once
- [x] Unit 0 scene, 1 `u_prev`, 6 input, 7 clear texture
- [x] Raw `CCTexture2D` works as a data texture
- [x] Set raw textures again after `TexturesLoaded`
- [x] `param.tween(to, info)`
- [x] `TweenInfo` like Roblox (time, style, direction, repeat, reverses, delay)
- [x] Tweens step on the fx clock, no cocos actions
- [x] Tweens follow pause and time warp
- [x] New tween replaces the old one
- [x] Vec and color tween per component
- [x] Setting a param cancels its tween
- [x] Own easing for every Roblox style and direction
- [x] Curves match `TweenService:GetValue` to 5 decimals
- [x] Delay and repeat timing match live tweens
- [x] `fx.show` / `fx.hide` take `TweenInfo`, default instant

## Material

- [x] Authors write `vec4 material(color, uv, local)`
- [x] imeslib owns vertex shader and `main()`
- [x] Raw GL compile in a bare `CCGLProgram` (cocos aborts on errors)
- [x] One pooled program per fx
- [x] Params upload on clock tick and on set
- [x] No texture params
- [x] Builtins `u_time`, `u_delta`, `u_intensity`
- [x] Only nodes on the stock `PositionTextureColor` program
- [x] Batched sprites rejected
- [x] One material per node, a second replaces it and logs
- [x] Restore only if the node still has our program
- [x] Restore to the current stock program, never keep the old one
- [x] Children draw normally
- [x] `discard` ignores fade, return `vec4(0.0)`
- [x] Wrong target kind logs once
- [x] `play` with wrong target returns `Err`
- [x] Material shaders can't be passes
- [x] `vec2[]` and `vec3[]` from `std::vector<float>`
- [x] Context loss resets programs in place
- [x] Tester material fullscreen toggle
- [x] Builtins `u_uvRect` (frame rect in texture uv) and `u_quad` (drawn quad in node space)
- [x] Both come from the fx's first sprite target, one fx per atlas sprite
- [ ] Tester "material uv rect" in game

## Pass graphs

- [x] `<name>.fx.json` registers as `modid/<name>`
- [x] Same-name `.glsl` and `.fx.json`, first wins, other warns
- [x] `vfx::load` takes `.fx.json`
- [x] Root is `{"passes": [...]}`
- [x] Unknown fields are an error
- [x] Pass fields `name`, `shader`, `scale`, `inputs`, `params`, `filter`
- [x] `shader` without `/` means own mod
- [x] Parsed at `create`
- [x] Shaders from other mods resolve
- [x] Bad graph -> `Err` with file, pass, reason
- [x] Graphs can't be passes
- [x] Material shaders can't be passes
- [x] `inputs` bind earlier outputs to `sampler2D` uniforms
- [x] `params` typed by the uniform, same parser as the sidecar
- [x] Defaults order: sidecar, graph, caller
- [x] Keys are plain with one pass, else `<pass>.<key>`
- [x] `vfx::info(graph)` returns merged defaults
- [x] Setting an input uniform warns once and is ignored
- [x] `scale` in (0, 1]
- [x] Last pass is scale 1
- [x] `u_resolution` and `u_texel` use pass size
- [x] Targets from a per-capture pool by size
- [x] Outputs return to the pool after last read
- [x] Pool entries unused for a frame are freed
- [x] Linear chains render as before
- [x] Input samplers bind after texture params
- [x] No free unit warns once
- [x] Each pass with `u_prev` gets its own prev targets at its own size
- [x] `filter` is `linear` or `nearest`
- [x] `filter` is set on the producer's texture before it is read
- [x] Context loss frees or forgets the pool and prev targets
- [x] Tester bloom graph, log keys prefixed
- [x] Tester pixelate, nearest blocky, linear soft
- [x] Tester pack16 all green
- [x] Tester feedback middle trails
- [x] Tester graph errors log one `Err` per file
- [x] C++ graphs via vfx::Pass, same validator as .fx.json
- [x] Steps removed, multi-pass is a graph
- [x] Tester c++ bloom matches the bloom graph
- [x] Top-level `aliases` map one key to several `<pass>.<key>` params of one type
- [x] Setting an alias sets every target, reading returns the first
- [x] `vfx::info(graph)` lists aliases
- [x] Pass field `prev` makes `u_prev` read another pass's last frame, same scale
- [ ] Tester "alias blur", "alias errors" and "prev pass" in game
- [x] `tools/check.ps1` validates every `.fx.json` offline like `Graph.cpp` and `Sidecar.cpp`
- [x] Built-in blurs in `resources/blur/`: gauss and box tiers, kawase and dualkawase tiers, zoomblur, motionblur, spinblur, bokeh tiers, kuwahara, median
- [x] Built-in composites in `resources/blur/`: tiltshift, acrylic, glow, dropshadow, orton
- [x] Built-in `resources/bloom/`: bloom tiers, lensflare, starglow tiers (4, 6 and 8 points)
- [ ] Tester "Built-ins" page cycles every `imes.imeslib/` shader on Scene, Game and Hud in game
- [ ] Check dropshadow `offset` sign and glow on Node and Hud in game
- [x] Built-in `resources/color/`: grade, levels, curves, channelmix, smh, lut, tonemap, grayscale, sepia, invert, duotone, posterize, threshold
- [x] Identity `curves_identity.png` and `lut_identity.png` are the defaults, stdlib `lut3dRect` samples through the texture rect
- [x] Built-in `resources/lens/`: vignette, chromatic, chromatic_spectral, lensdistort, grain, lightleak, retrofilm
- [x] User-facing angles are degrees in every built-in
- [ ] Check the LUT PNGs load as full RGBA8 at every texture quality in game
- [x] Built-in `resources/stylize/`: pixelate, mosaic, ordered_dither (`bluenoise64.png`), ascii, crosshatch, toon, screentone, manga, sketch, watercolor, edges, outline, emboss, xdog, crt, scanlines, vhs, glitch, kaleidoscope, mirror, voronoiglass, shatter
- [x] Built-in `resources/anime/`: focuslines, impactframe, starburst, magiccircle, chargeswirl, glints, smear
- [x] `tools/check.ps1` rejects uniforms named like GLSL builtins or reserved words
- [ ] Check outline gaps at large `width` and shatter at high `spread` in game
- [x] Builtin `u_px`, this pass's pixels per 1080p screen pixel (screen height in pass pixels / 1080)
- [x] Built-in pixel-size params mean pixels at 1080p and scale by `u_px`, AA widths and blur radius multipliers stay real pixels and texels
- [ ] Check built-ins look the same size at 1080p, 4K, render scale 0.5 and on a Node target in game
- [x] Built-in `resources/distort/`: shockwave, ripple, heathaze, swirl, pinch, wave, fisheye, displace, underwater, rainglass
- [x] Built-in `resources/screen/`: shake (`trauma`), zoompunch (`progress`)
- [x] Built-in `resources/transition/`: fade, wipe, dissolve, `progress` 0 and 1 exact, destination is texture `to` over `color`
- [x] Built-in `resources/temporal/`: trails, afterimage, feedback, echo, datamosh, freeze, history decays to exactly 0
- [x] Built-in `resources/sharpen/`: cas, unsharp graph, highpass
- [x] Built-in `resources/aa/`: fxaa, fxaa_low, smaa and smaa_ultra graphs with `smaa_area.png` and `smaa_search.png`
- [ ] Compare fxaa, cas and smaa against aa-mod in game, and smaa on a transparent target
- [x] Built-in `resources/gen/`: gen_shape, gen_pattern, gen_gradient, gen_noise, 12 particle effects, fire, smoke, clouds, sky, plasma, aurora, lava, caustics, explosion, orb, lightning, arc, beam, portal, shield, hologram, galaxy, nebula, rainbow
- [x] Built-in `resources/sim/` graphs: trails_brush, ripples, dye, doomfire, life, sand, heat, grayscott (4 steps per frame through `prev`), and stateless metaballs
- [x] ripples and grayscott keep state in all 4 channels, opaque targets only
- [ ] Check sim orientation (fire rises, sand falls), ripples speed at different fps, particle clipping at max size in game
- [x] Built-in `resources/material/`: 17 `mat_` sprite materials, neighbor taps skip texels outside `u_uvRect`
- [x] Built-in `resources/util/`: lumakey, chromakey, mask, crop, transform, tile, colorfill
- [x] Built-in `resources/ui/`: roundmask, squircle, border, panelshadow, progressbar, progressring, shimmer, shine, pulse, colorwheel, checker, glasscard graph
- [x] Built-in `resources/debug/`: debug_uv, debug_channel, debug_heatmap, debug_zebra, debug_pixelgrid, debug_alpha, debug_peaking, debug_split, debug_waveform and debug_diff graphs
- [x] Texture params with no useful default get no sidecar entry, a `view` default would force a game capture
- [ ] Check materials on atlas sprites, UI shapes on Node targets with padding, debug_diff in game

## Render scale

- [x] `render-scale` setting (0.25 to 3)
- [x] `upscaler` setting (Nearest, Bilinear, FSR 1)
- [x] `fsr-strength` setting (0 to 1)
- [x] Only the world scales
- [x] HUD, EditorUI and menus stay native
- [x] `Game{hud=false}` fx run at internal size
- [x] Other fx run at output size
- [x] Resolve picks copy, `ssaa` or upscaler
- [x] `ssaa` uses bilinear taps above 1
- [x] `fsr` is EASU only, no RCAS
- [x] Clamp to `GL_MAX_TEXTURE_SIZE` and `GL_MAX_VIEWPORT_DIMS`
- [x] Viewport rescale hook on `CCRenderTexture::end`
- [x] Viewport hook maps its args into the capture view
- [x] Hooks query the bound framebuffer, no cache
- [x] Desktop scissor subtracts origin after Geode's fix
- [x] Mobile scissor scales the box
- [x] Fixes only while our framebuffer is bound
- [x] Builtin `u_sceneTexel`
- [x] Resources in category folders, copied flat
- [x] Lint for duplicate names
- [x] Shader-trigger levels get no GPU saving (GD's ShaderLayer is frame size)
- [x] Tester render scale changes world sharpness
- [x] Tester HUD and pause menu stay sharp
- [x] Tester Nearest looks blocky
- [x] Tester Bilinear looks soft
- [x] Tester FSR 1 has sharper edges
- [x] Tester clipped world node keeps place and size at every scale

## Lifetime

- [x] `Game` and `Hud` targets removed on level exit
- [x] Node targets die with the node
- [x] Level exit is `GJBaseGameLayer::get()` changing
- [x] Track it with a compare-only raw pointer
- [x] Never use `PlayLayer::onExit` for level exit
- [x] Fx dies with its last target unless persisted
- [x] `removeTarget` never kills the fx
- [x] Fx with no targets idles
- [x] Game time when all targets are in the game layer
- [x] Real time otherwise
- [x] Game time sums `dt` in `GJBaseGameLayer::update`
- [x] Game time frozen in the editor outside playtest
- [x] Real time is `CCDirector::getDeltaTime()`
- [x] Not scheduler dt, time warp scales that

## Suppression

- [x] `vfx::suppress(filter) -> Suppression`
- [x] Released when the token drops
- [x] Suppressed fx hide and freeze
- [x] Resume where they left off
- [x] Tokens stack
- [x] Fx stays suppressed while any token matches
- [x] `Filter{.self = true}` hits own fx
- [x] `fx.isSuppressed()`
- [x] New fx under a matching token starts suppressed

## Context loss

- [x] Desktop frees targets and programs in a `reloadAllStep2` pre-hook
- [x] Nothing draws or allocates from step 2 to 5 (`reloading` flag)
- [x] `create`, `play` and `load` return `Err` from step 2 to 5
- [x] `info` returns empty from step 2 to 5
- [x] Desktop rebuilds in a `reloadAllStep5` post-hook
- [x] Rebuild runs after Geode restores search paths
- [x] Rebuild recompiles shaders of live fx
- [x] Targets realloc on next draw
- [x] Android forgets names on `EVENT_COME_TO_FOREGROUND`, then rebuilds
- [x] Never `glDelete*` stale names, the new context reuses them
- [x] Drop `CCTexture2D` refs on `TexturesUnloaded`
- [x] Raw texture params clear on unload, mods set them again
- [x] Re-resolve `Frame` and `File` on `TexturesLoaded`
- [x] Size targets from the viewport
- [x] `WindowResizeEvent` is only a hint
- [x] Fx handles and params survive
- [x] No restart popup

## Debugging

- [x] `vfx::list()`

## Release

- [x] `README.md` with credits, no `about.md`
- [x] `logo.png`
- [x] `support.md`
- [ ] Short docs example per feature

## More features

- [x] Anchor to `GameObject` / `PlayerObject`
- [x] Anchor uniforms `u_anchor`, `u_zoom`
- [ ] ~~Music time mode~~
- [x] Blend modes
- [x] God rays graph
- [ ] ~~Steps take an optional `input` (scene or an earlier step)~~
- [ ] ~~Steps take an optional `scale`~~
- [ ] ~~Merge consecutive scene-only steps into one program~~
- [ ] Built-in pack (bloom, blur, vignette, chromatic, grayscale, etc.)
- [ ] Write the pack from scratch and def not from RobTop's GLSL
- [x] Fx output as a texture param
- [x] Fx keeps its own output texture
- [x] Earlier readers get last frame's output
- [ ] ~~Tween sequences via `CCSequence`, `CCDelayTime`, `CCCallFunc`~~
- [ ] ~~No custom keyframe system~~
- [ ] ~~Accessibility setting for intensity (?)~~
- [ ] ~~Accessibility setting to reduce flashes (?)~~
- [ ] ~~Accessibility setting to disable all (?)~~
- [ ] ~~Debug node via `devtools::registerNode` (optional `geode.devtools`, no page API)~~
- [ ] ~~Per-fx GPU timings in the debug node~~
- [ ] Move LuauAPI's `CCViewportFrame` (`src/render3d/viewport`) into imeslib
- [ ] Luau binding (?)
