# imeslib to do list

High-level vfx API through Geode event exports.
Public types live in `include/vfx.hpp`.

## Ideas

- Fx belong to the mod that made them
- Only `create`, `play` and `load` return `Result`, everything else logs once and no-ops
- Soft dependency, consumers include `<imes.imeslib/vfx.hpp>`
- One shared capture per target per frame, no per-mod `visit` hooks
- Header types frozen within a major version
- Built-ins written from scratch

## Setup

- [x] mod.json `"api": {"include": ["include/vfx.hpp"]}`
- [x] Header defines `MY_MOD_ID` before `EventExport.hpp`, one `.cpp` defines `GEODE_DEFINE_EVENT_EXPORTS`
- [x] Exports are free functions taking `Fx` by value, `Fx` methods forward inline
- [x] Exported signatures use comma-free aliases
- [x] Wrappers default `Mod* caller = Mod::get()`
- [x] `vfx::apiVersion()` returns 0 when imeslib is missing
- [x] `imeslibtester/` mod with imeslib optional
- [x] Tester keys 1-9 and 0 toggle scenarios, `-` and `+` change page
- [x] Tester covers targets, passes, priority, suppress and context loss

## GL base

- [x] Raw GL compile
- [x] `#version 100` on mobile, `#version 110` on desktop
- [x] `highp` if `GL_FRAGMENT_PRECISION_HIGH`, else `mediump`
- [x] Only extension is `GL_OES_standard_derivatives` on mobile when present
- [x] GL state guard from Better Visuals, saves blend func, write masks, scissor box and active unit
- [x] Bind and delete through `ccGL*` helpers
- [x] Never `ccGLInvalidateStateCache` mid-frame
- [x] Color targets `GL_RGBA` / `GL_UNSIGNED_BYTE`
- [x] Stencil `GL_DEPTH24_STENCIL8`, fallback `GL_STENCIL_INDEX8`
- [x] Targets realloc only on size change
- [x] One capture texture per target
- [x] Clears force scissor off and masks on, then restore
- [x] Failed program or target logs once and skips the fx
- [x] No blit, `glCopyTex*`, VAOs or sized formats
- [x] Portability lint in CI (`check_portability.py`)

## Shaders

- [x] Authors write `vec4 effect(vec4 scene, vec2 uv)`, imeslib owns `main()`
- [x] `Node` and `Hud` un-premultiply around `effect()`
- [x] `sceneAt(uv)` samples un-premultiplied
- [x] `main()` mixes `u_input` and output by `u_intensity`
- [x] Middle passes run at full intensity, last pass mixes with the first pass's input (tester "steps half fade")
- [x] GLSL ES 1.00 lint bans `texture()`, bit ops and other non-ES syntax, use `texture2D` and `bits.glsl`
- [x] `tools/check.ps1` compiles every shader as ES 100 and 110 with glslangValidator, ES 100 catches non-const loop bounds
- [x] Builtins `u_time`, `u_delta`, `u_resolution`, `u_texel`, `u_sceneTexel`, `u_scene`, `u_input`, `u_prev`, `u_anchor`, `u_zoom`
- [x] `u_prev` is last frame's output of this pass, allocated only when used
- [x] `#include "file.glsl"` with `#line` remap
- [x] ES 1.00 safe stdlib `math`, `hash`, `noise`, `fbm`, `sdf`, `color`, `easing`, `bits`, `dither`, `shape`, `pattern`, `particle`
- [x] Noise from stegu webgl-noise (MIT header in `noise.glsl`), sdf and cosine palette written from scratch (IQ has no license)
- [x] Credits in `README.md`
- [x] Dependent mods found by scanning loaded mods at startup, then on `ModStateEvent`
- [x] Every `*.glsl` registers as `modid/name`, include-only files too
- [x] `create` on a file with no `effect()` fails
- [x] Lint rejects duplicate shader names per mod, `resources.files` copies flat
- [x] Optional `<name>.glsl.json` sidecar with typed defaults, `min` and `max`
- [x] Bad sidecar returns `Err` from `create` and `load` with file, key and reason
- [x] Sidecar defaults seed params, caller params win, ranges never clamp
- [x] Sidecar texture `filter` is `nearest` or `linear`, the shared texture is restored after the pass
- [x] `vfx::info(shader)` returns defaults and ranges
- [x] `vfx::load(name, file) -> Result<>` reads the sidecar next to the file
- [x] `vfx::shaders()`
- [x] Any mod can use any `modid/name`
- [x] Sources load via `fullPathForFilename`, texture packs work
- [x] Compile error returns `Err` with GL log, file and line
- [x] Over 16 vec4 fragment uniforms or 8 samplers returns `Err` on every platform
- [ ] Tester "texture filter nearest" in game

## Capture

- [x] Hook `GJBaseGameLayer::visit` and `CCNode::visit` at `VeryLatePost`
- [x] Hooks start disabled, on only while a fx uses that target kind
- [x] Re-entrancy guard per target kind
- [x] `Game` nests inside `Scene`
- [x] Read caller FBO and viewport at visit time
- [x] Last fx writes straight to the caller FBO
- [x] Capture FBO covers the whole caller framebuffer
- [x] Leave GD's viewport and scissor calls alone
- [x] Re-set viewport after nested `CCRenderTexture`s
- [x] Skip capture when no fx is shown
- [x] `Game` covers PlayLayer, editor and playtest
- [x] `Game` captures after GD's shader triggers and clears to opaque black
- [x] HUD is game layer children above z 2, drawn after the fx
- [x] `Game{.hud = false}` hides the HUD during capture
- [x] `Hud{}` runs on the HUD only, between `hud = false` and `hud = true` fx
- [x] Fx with `Game{}` and `Hud{}` runs once on each
- [x] HUD capture clears transparent and composites premultiplied
- [x] `Scene` captures the running scene and popups
- [x] Notifications and FPS label stay outside `Scene`
- [x] `Node` bounds are contentSize AABB with `padding`
- [x] Node subtree renders to its own target through the same `CCNode::visit` hook, result draws in place
- [x] One set lookup per `visit`
- [x] `CCSpriteBatchNode` children and nodes whose `visit` skips `CCNode::visit` can't be targets
- [x] Node targets clear transparent
- [x] Additive and non-premultiplied content gets slightly dim edges, like GD's ShaderLayer
- [x] Node composite is `GL_ONE, GL_ONE_MINUS_SRC_ALPHA` and keeps caller scissor and stencil
- [x] `setScissorInPoints` hook offsets child scissors
- [x] Poll every `WeakRef` each frame, else the node is never freed

## Fx

- [x] `Fx::create(shader, params) -> Result<Fx>`
- [x] `Fx::create({{.shader = "a"}, {.shader = "b", .scale = 0.5f}}, params)` builds a C++ graph
- [x] Passes show, hide, fade and suppress together
- [x] `fx.addTarget(target)` / `fx.removeTarget(target)`, re-adding updates it
- [x] One fx on many targets renders once per target with shared params and clock
- [x] Fx on one target chain by priority, lower first, ties in creation order
- [x] `fx.setPriority(Priority::VeryLate)`, default `Normal`
- [x] `fx.setPriorityAfter("mod.id")` / `fx.setPriorityBefore("mod.id")` order against that mod's fx on the same target, no-op if the mod is absent
- [x] `fx.show(fade)` / `fx.hide(fade)` take `TweenInfo`, default instant
- [x] `fx.pause()` / `fx.resume()` freeze clock and tweens
- [x] `fx.setPersist(true)` survives target death, keeps `Game` and `Hud` on level exit
- [x] `fx.destroy()`
- [x] `fx.isValid()` / `fx.isShown()` / `fx.isPaused()`
- [x] `fx == other` compares handles
- [x] `vfx::StateEvent` is `Event<StateEvent, bool(State), void(uint64_t fx)>`, main thread only
- [x] `fx.onState(fn) -> ListenerHandle` wraps it
- [x] `vfx::play(shader or graph, target, params, duration) -> Result<Fx>` destroys on the fx clock

## Params

- [x] `fx.param("key") -> Param`, store it to skip the lookup
- [x] `param = value` / `Value v = param`, `param = 0.5` works
- [x] `fx.set(params)`
- [x] Record active uniforms per program, skip builtins
- [x] Type checked against the uniform, mismatch logs once
- [x] `std::vector<float>` fills `float[N]` to `vec4[N]`
- [x] Unset uniforms reset to zero each draw, nothing leaks between fx on a shared program
- [x] `File` loads through `CCTextureCache`, `Frame` through `CCSpriteFrameCache`
- [x] Rotated frames log once
- [x] Raw `CCTexture2D` works as a data texture
- [x] `GameView{hud}` reads the game layer after its Game fx, with or without HUD
- [x] `GameView` `_rect` is the whole screen, Node fx map their uv onto it
- [x] Sidecar textures take `{"frame": name}`, `{"file": path}` or `{"view": hud}`
- [x] `<key>_rect` set when declared, y-up uv
- [x] Units 0 scene, 1 `u_prev`, 1-5 texture params (2-5 with `u_prev`), 6 input, 7 clear texture
- [x] Last pass with `u_prev` draws to prev target, then copies out
- [x] `FxOutput(fx, target)` as a texture param, earlier readers get last frame's output
- [x] `param.tween(to, info)` with Roblox-style `TweenInfo` (time, style, direction, repeat, reverses, delay)
- [x] Tweens step on the fx clock, follow pause and time warp, no cocos actions
- [x] New tween replaces the old one, setting a param cancels its tween
- [x] Vec and color tween per component
- [x] Own easing for every Roblox style and direction, matches `TweenService:GetValue` to 5 decimals
- [x] Delay and repeat timing match live tweens

## Material

- [x] Authors write `vec4 material(color, uv, local)`, imeslib owns vertex shader and `main()`
- [x] Raw GL compile in a bare `CCGLProgram`, cocos aborts on errors
- [x] One pooled program per fx
- [x] Params upload on clock tick and on set, no texture params
- [x] Builtins `u_time`, `u_delta`, `u_intensity`
- [x] Builtins `u_uvRect` (frame rect in texture uv) and `u_quad` (drawn quad in node space) from the fx's first sprite target, one fx per atlas sprite
- [x] Only nodes on the stock `PositionTextureColor` program, batched sprites rejected
- [x] One material per node, a second replaces it and logs
- [x] Restore to the current stock program, only if the node still has ours
- [x] Children draw normally
- [x] `discard` ignores fade, return `vec4(0.0)` instead
- [x] Wrong target kind logs once, `play` returns `Err`
- [x] Material shaders can't be passes
- [x] `vec2[]` and `vec3[]` from `std::vector<float>`
- [x] Context loss resets programs in place
- [x] Tester material fullscreen toggle
- [ ] Tester "material uv rect" in game

## Pass graphs

- [x] `<name>.fx.json` registers as `modid/<name>`, `vfx::load` takes it too
- [x] Same-name `.glsl` and `.fx.json`, first wins, other warns
- [x] Root is `{"passes": [...]}`, unknown fields are an error
- [x] Pass fields `name`, `shader`, `scale`, `inputs`, `params`, `filter`, `prev`
- [x] `shader` without `/` means own mod, other mods resolve
- [x] Parsed at `create`, bad graph returns `Err` with file, pass and reason
- [x] Graphs can't be passes
- [x] C++ `vfx::Pass` graphs use the same validator, multi-pass is always a graph
- [x] Each pass reads the previous output, `inputs` bind earlier outputs to `sampler2D` uniforms
- [x] Input samplers bind after texture params, no free unit warns once
- [x] Setting an input uniform warns once and is ignored
- [x] `params` typed by the uniform, same parser as the sidecar
- [x] Defaults order sidecar, graph, caller
- [x] Keys are plain with one pass, else `<pass>.<key>`
- [x] Top-level `aliases` map one key to several same-type `<pass>.<key>` params, set writes all, read returns the first
- [x] `vfx::info(graph)` returns merged defaults and aliases
- [x] `scale` in (0, 1], last pass is scale 1
- [x] `u_resolution` and `u_texel` use pass size
- [x] Targets from a per-capture pool by size, back to the pool after last read, freed after a frame unused
- [x] Each pass with `u_prev` gets its own prev targets at its own size
- [x] `prev` makes `u_prev` read another pass's last frame, same scale
- [x] `filter` is `linear` or `nearest`, set on the producer's texture before it is read
- [x] Context loss frees or forgets the pool and prev targets
- [x] `tools/check.ps1` validates every `.fx.json` offline like `Graph.cpp` and `Sidecar.cpp`
- [x] Tester bloom graph logs prefixed keys, c++ bloom matches it
- [x] Tester pixelate nearest is blocky, linear soft
- [x] Tester pack16 all green, feedback middle trails
- [x] Tester graph errors log one `Err` per file
- [ ] Tester "alias blur", "alias errors" and "prev pass" in game

## Built-ins

- [x] User-facing angles are degrees
- [x] Pixel-size params mean pixels at 1080p and scale by builtin `u_px` (pass pixels per 1080p pixel), AA widths and blur radius multipliers stay real pixels and texels
- [x] Texture params with no useful default get no sidecar entry, a `view` default would force a game capture
- [x] `tools/check.ps1` rejects uniforms named like GLSL builtins or reserved words
- [x] `blur/` gauss, box, kawase, dualkawase, zoomblur, motionblur, spinblur
- [x] `blur/` composites tiltshift, acrylic, glow, dropshadow, orton
- [x] `bloom/` bloom, lensflare, starglow, godrays graph
- [x] `color/` grade, levels, curves, channelmix, smh, lut, tonemap, grayscale, sepia, invert, duotone, posterize, threshold
- [x] `curves_identity.png` and `lut_identity.png` are the defaults, stdlib `lut3dRect` samples through the texture rect
- [x] `lens/` vignette, chromatic, chromatic_spectral, lensdistort, grain, lightleak, retrofilm
- [x] `stylize/` pixelate, mosaic, ordered_dither (`bluenoise64.png`), ascii, crosshatch, toon, screentone, manga, sketch, watercolor, edges, outline, emboss, xdog, bokeh, kuwahara, median, crt, scanlines, vhs, glitch, kaleidoscope, mirror, voronoiglass, shatter
- [x] `anime/` focuslines, impactframe, starburst, magiccircle, chargeswirl, glints, smear
- [x] `distort/` shockwave, ripple, heathaze, swirl, pinch, wave, fisheye, displace, underwater, rainglass
- [x] `camera/` shake (`trauma`), zoompunch (`progress`)
- [x] `transition/` fade, wipe, dissolve, exact at `progress` 0 and 1, destination is texture `to` over `color`
- [x] `temporal/` trails, afterimage, feedback, echo, datamosh, freeze, history decays to exactly 0
- [x] `sharpen/` cas, unsharp graph, highpass
- [x] `aa/` fxaa and smaa graph with `smaa_area.png` and `smaa_search.png`
- [x] `gen/` gen_shape, gen_pattern, gen_gradient, gen_noise, 12 particle effects, fire, smoke, clouds, sky, plasma, aurora, lava, caustics, explosion, orb, lightning, arc, beam, portal, shield, hologram, galaxy, nebula, rainbow
- [x] `sim/` graphs trails_brush, ripples, dye, doomfire, life, sand, heat, grayscott (4 steps per frame through `prev`), stateless metaballs
- [x] ripples and grayscott keep state in all 4 channels, opaque targets only
- [x] `material/` 17 `mat_` sprite materials, neighbor taps skip texels outside `u_uvRect`
- [x] `util/` lumakey, chromakey, mask, crop, transform, tile, colorfill
- [x] `ui/` roundmask, squircle, border, panelshadow, progressbar, progressring, shine, pulse, colorwheel, checker, glasscard graph
- [x] `debug/` debug_uv, debug_channel, debug_heatmap, debug_zebra, debug_pixelgrid, debug_alpha, debug_peaking, debug_split, debug_waveform, debug_diff graph
- [x] One quality per effect, no `_low`, `_high` or `_ultra` variants
- [x] Shared constants in std `math` (`PI`, `TAU`, `GOLDEN_ANGLE`, `SQRT1_2`, `SQRT3`, Rec.709 `LUMA`, `REF_FPS`, `QUANT`), helpers `perFrame`, `premul`, `unpremul`, `overStraight`
- [x] Graph-only shaders are `<graph>_<role>_pass`, final composites `<graph>_mix`, sim state `<graph>_state`, include-only files `*_common`
- [ ] Tester "Built-ins" page cycles every `imes.imeslib/` shader on Scene, Game and Hud in game
- [ ] Same size at 1080p, 4K, render scale 0.5 and on a Node target in game
- [ ] Dropshadow `offset` sign, glow on Node and Hud in game
- [ ] LUT PNGs load as full RGBA8 at every texture quality in game
- [ ] Outline gaps at large `width`, shatter at high `spread` in game
- [ ] fxaa, cas and smaa against aa-mod, smaa on a transparent target in game
- [ ] Sim orientation (fire rises, sand falls), ripples speed at different fps, particle clipping at max size in game
- [ ] Materials on atlas sprites, UI shapes on padded Node targets, debug_diff in game

## Render scale

- [x] Settings `render-scale` (0.25 to 3), `upscaler` (Nearest, Bilinear, FSR 1), `fsr-strength` (0 to 1)
- [x] Only the world scales, HUD, EditorUI and menus stay native
- [x] `Game{hud=false}` fx run at internal size, other fx at output size
- [x] Resolve picks copy, `ssaa` or upscaler
- [x] `ssaa` uses bilinear taps above 1
- [x] `fsr` is EASU only, no RCAS
- [x] Clamp to `GL_MAX_TEXTURE_SIZE` and `GL_MAX_VIEWPORT_DIMS`
- [x] Viewport rescale hook on `CCRenderTexture::end` maps its args into the capture view
- [x] Hooks query the bound framebuffer, no cache
- [x] Desktop scissor subtracts origin after Geode's fix, mobile scissor scales the box
- [x] Fixes apply only while our framebuffer is bound
- [x] Resources in category folders, copied flat
- [x] Shader-trigger levels get no GPU saving, GD's ShaderLayer is frame size
- [x] Tester render scale changes world sharpness, HUD and pause menu stay sharp
- [x] Tester Nearest blocky, Bilinear soft, FSR 1 sharper edges
- [x] Tester clipped world node keeps place and size at every scale

## Lifetime

- [x] Level exit is `GJBaseGameLayer::get()` changing, tracked with a compare-only raw pointer, never `PlayLayer::onExit`
- [x] `Game` and `Hud` targets removed on level exit
- [x] Node targets die with the node
- [x] Fx dies with its last target unless persisted
- [x] `removeTarget` never kills the fx, fx with no targets idles
- [x] Game time when all targets are in the game layer, real time otherwise
- [x] Game time sums `dt` in `GJBaseGameLayer::update`, frozen in the editor outside playtest
- [x] Real time is `CCDirector::getDeltaTime()`, not scheduler dt (time warp scales that)

## Suppression

- [x] `vfx::suppress(filter) -> Suppression`, released when the token drops
- [x] Suppressed fx hide and freeze, then resume where they left off
- [x] Tokens stack, fx stays suppressed while any token matches
- [x] `Filter{.self = true}` hits own fx
- [x] New fx under a matching token starts suppressed
- [x] `fx.isSuppressed()`

## Context loss

- [x] Desktop frees targets and programs in a `reloadAllStep2` pre-hook
- [x] Steps 2 to 5 set `reloading`, nothing draws or allocates
- [x] During reload `create`, `play` and `load` return `Err`, `info` returns empty
- [x] Desktop rebuilds in a `reloadAllStep5` post-hook, after Geode restores search paths
- [x] Rebuild recompiles shaders of live fx, targets realloc on next draw
- [x] Android forgets names on `EVENT_COME_TO_FOREGROUND`, then rebuilds
- [x] Never `glDelete*` stale names, the new context reuses them
- [x] Drop `CCTexture2D` refs on `TexturesUnloaded`, raw texture params clear and mods set them again
- [x] Re-resolve `Frame` and `File` on `TexturesLoaded`
- [x] Size targets from the viewport, `WindowResizeEvent` is only a hint
- [x] Fx handles and params survive, no restart popup

## Extras

- [x] `vfx::list()` for debugging
- [x] `fx.setAnchor(obj)` on `GameObject` / `PlayerObject`, uniforms `u_anchor`, `u_zoom`
- [x] `fx.setBlend(blend)` blend modes
- [ ] Move LuauAPI's `CCViewportFrame` (`src/render3d/viewport`) into imeslib
- [ ] Luau binding (?)

## Release

- [x] `README.md` with credits, no `about.md`
- [x] `logo.png`, `support.md`
- [ ] Short docs example per feature

## Dropped

- Music time mode
- Steps with `input`, `scale` and merging, replaced by graphs
- Tween sequences via cocos actions
- Accessibility settings for intensity, flashes, disable all
- Devtools debug node with per-fx GPU timings
