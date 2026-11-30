# imeslib

Shared rendering pipeline and shader library for mods.

## Why use this over your own stuff

- No render hook conflicts between mods
- Effect order across mods, with suppress and filter controls
- No GL boilerplate
- Same shaders on desktop and mobile
- Target the game, HUD, scene, nodes or materials
- Multi-pass effects, chaining, tweened params and blend modes
- Load your own shaders and let other mods use them
- 100+ built-in shaders and shared GLSL helpers
- Recovers from GL context loss

## For players

- Render Scale from 0.25x to 3x for more FPS or supersampling
- FSR 1 and bilinear upscaling
- SMAA and FXAA anti-aliasing

## API

Header `include/vfx.hpp`, namespace `imeslib::vfx`.

### Setup

```json
"dependencies": {
    "imes.imeslib": {
        "version": ">=v1.0.0",
        "required": false
    }
}
```

```cpp
#include <imes.imeslib/vfx.hpp>

using namespace imeslib;
```

`vfx::apiVersion()` returns 0 when imeslib is missing (`required: false`).

Only `create`, `play` and `load` return a `Result`.
Other calls on a bad handle log once and no-op.

The examples use `unwrapOrDefault()`, check `isErr()` if you want the error.

### Concepts

- Shaders are `modid/name`: built-ins `imes.imeslib/<name>`, yours `"<name>"_spr`
- Targets: `Game{hud}`, `Scene{}`, `Hud{}`, `Node{node, padding}`, `Material{node}`
- `Node` can't target batch nodes or their children (`CCSpriteBatchNode`, `CCParticleBatchNode`)
- Uniforms are params
- An fx with no targets is destroyed, `setPersist()` keeps it.
- `Game` and `Hud` targets drop at level exit unless persisted

### Reference

| Call                                                                   | Does                                                             |
| ---------------------------------------------------------------------- | ---------------------------------------------------------------- |
| `Fx::create(shader, params)`                                           | New fx from one shader                                           |
| `Fx::create({{.shader = ...}, ...}, params)`                           | New fx from several chained passes                               |
| `vfx::play(shader, target, params, seconds)`                           | Create, show on a target, destroy after the time                 |
| `fx.addTarget(t)` / `fx.removeTarget(t)`                               | Choose what it draws on                                          |
| `fx.show(fade)` / `fx.hide(fade)`                                      | Fade in or out, `TweenInfo`                                      |
| `fx.pause()` / `fx.resume()`                                           | Freeze or resume its clock                                       |
| `fx.destroy()`                                                         | Remove it now                                                    |
| `fx.param(key) = v` / `fx.set({...})`                                  | Set params                                                       |
| `fx.param(key).tween(to, {...})`                                       | Animate a param, 11 easings, repeat, reverse, delay              |
| `fx.setBlend(Blend::...)`                                              | One of 13 blend modes                                            |
| `fx.setPriority(n)` / `setPriorityBefore(id)` / `setPriorityAfter(id)` | Order against other effects and mods                             |
| `vfx::suppress(Filter)`                                                | Mute effects until the returned token is dropped                 |
| `fx.onState(cb)`                                                       | Listen for `Shown`, `Hidden`, `Suppressed`, `Destroyed` and more |
| `vfx::load(name, File)`                                                | Register a shader from a file                                    |
| `vfx::shaders()` / `vfx::info(shader)`                                 | List shaders, list params with min and max                       |

### Examples

Whole game:

```cpp
auto fx = vfx::Fx::create("imes.imeslib/chromatic", {{"strength", 12.f}}).unwrapOrDefault();
fx.addTarget(vfx::Game{});
fx.show();
```

One-shot with 1.5 seconds:

```cpp
vfx::play("imes.imeslib/shockwave", vfx::Scene{}, {}, 1.5f);
```

Tween:

```cpp
fx.param("strength").tween(0.0, {.time = 1.f, .style = vfx::EasingStyle::Sine});
fx.param("strength").tween(20.0, {.time = 1.f, .repeatCount = -1, .reverses = true});
```

Fade:

```cpp
fx.show({.time = 0.5f});
fx.hide({.time = 0.5f});
```

One node with 10 points of padding:

```cpp
auto fx = vfx::Fx::create("imes.imeslib/wave", {{"amplitude", 8.f}}).unwrapOrDefault();
fx.addTarget(vfx::Node{button, 10.f});
fx.show();
```

Material on a sprite:

```cpp
auto fx = vfx::Fx::create("imes.imeslib/mat_dissolve", {{"progress", 0.f}}).unwrapOrDefault();
fx.addTarget(vfx::Material{sprite});
fx.show();
fx.param("progress").tween(1.0, {.time = 1.5f});
```

Materials define `vec4 material(vec4 src, vec2 uv, vec2 local)`.
Doesn't support chaining or batched sprites.

Several targets and shared params:

```cpp
auto fx = vfx::Fx::create("imes.imeslib/pixelate", {{"size", 12.f}}).unwrapOrDefault();
fx.addTarget(vfx::Node{buttonA});
fx.addTarget(vfx::Node{buttonB});
fx.addTarget(vfx::Hud{});
fx.show();
```

Chained passes:

```cpp
auto fx = vfx::Fx::create({
    {.shader = "imes.imeslib/vhs"},
    {.shader = "imes.imeslib/vignette"},
}).unwrapOrDefault();
fx.addTarget(vfx::Game{});
fx.show();
```

One fx's output as another's texture:

```cpp
auto producer = vfx::Fx::create("imes.imeslib/gauss").unwrapOrDefault();
auto consumer = vfx::Fx::create("mymod/pip", {{"u_other", vfx::FxOutput(producer)}}).unwrapOrDefault();
```

Priority and suppression:

```cpp
fx.setPriorityAfter("some.other.mod");

auto token = vfx::suppress({.others = true});
```

Dropping the `Suppression` token releases the effects.
Keep it in a member and not static.

State events:

```cpp
auto handle = fx.onState([](vfx::State state) {
    if (state == vfx::State::Destroyed) log::info("gone");
});
```

Your own shader, `resources/tint.glsl`:

```glsl
uniform vec4 color;
uniform float amount;

vec4 effect(vec4 scene, vec2 uv) {
    return vec4(mix(scene.rgb, color.rgb, amount), scene.a);
}
```

Optional sidecar `tint.glsl.json` for defaults and limits:

```json
{
    "color": { "type": "color", "default": [1, 0.5, 0, 1] },
    "amount": { "type": "float", "default": 0.5, "min": 0, "max": 1 }
}
```

```cpp
auto fx = vfx::Fx::create("tint"_spr).unwrapOrDefault();
```

Shaders are GLSL ES 1.00 (`texture2D`, constant loop bounds, no bit operators), and file names must be unique inside a mod.

Built-in uniforms: `u_scene`, `u_prev`, `u_time`, `u_delta`, `u_resolution`, `u_texel`.

## Credits

- fsr.glsl adapted from [AMD FidelityFX Super Resolution 1.0](https://github.com/GPUOpen-Effects/FidelityFX-FSR) (EASU), MIT license
- cas.glsl adapted from [AMD FidelityFX Contrast Adaptive Sharpening](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK), MIT license
- noise.glsl adapted from [stegu/webgl-noise](https://github.com/stegu/webgl-noise) by Ashima Arts and Stefan Gustavson, MIT license
- sdf.glsl and cosine palette in color.glsl written from scratch using [Inigo Quilez's articles](https://iquilezles.org/articles/) as reference
- crt.glsl ported from [crtview](https://github.com/mattiasgustavsson/crtview) by Mattias Gustavsson, MIT license
- smaa.fx.json and its smaa_* shaders ported from [SMAA](https://github.com/iryoku/smaa) by Jorge Jimenez et al., MIT license
- fxaa.glsl follows the NVIDIA FXAA 3.x whitepaper, with edge search and subpixel blending as in three.js FXAAShader (MIT) and libretro fxaa.glsl
- liquidglass.fx.json and liquidglass_mix.glsl adapted from [LiquidGlass](https://github.com/OverShifted/LiquidGlass) by Sepehr Kalanaki, MIT license
