# imeslib

Shared rendering pipeline and shader library for mods.

## Why

- No render hook conflicts between shader mods
- Defined effect order across mods, with suppress and filter controls
- No GL boilerplate
- Same shaders on desktop and mobile
- Target the game, HUD, scene, nodes or materials
- Multi-pass effects, chaining, tweened params and blend modes
- Load your own mod-specific shaders
- Around 100+ built-in shaders and shared GLSL helpers
- Recovers from GL context loss

## For players

- Render Scale from 0.25x to 3x for more FPS or supersampling
- FSR 1 and bilinear upscaling
- SMAA and FXAA anti-aliasing

## Credits

- fsr.glsl adapted from [AMD FidelityFX Super Resolution 1.0](https://github.com/GPUOpen-Effects/FidelityFX-FSR) (EASU), MIT license
- cas.glsl adapted from [AMD FidelityFX Contrast Adaptive Sharpening](https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK), MIT license
- noise.glsl adapted from [stegu/webgl-noise](https://github.com/stegu/webgl-noise) by Ashima Arts and Stefan Gustavson, MIT license
- sdf.glsl and cosine palette in color.glsl written from scratch using [Inigo Quilez's articles](https://iquilezles.org/articles/) as reference
- crt.glsl ported from [crtview](https://github.com/mattiasgustavsson/crtview) by Mattias Gustavsson, MIT license
- smaa.fx.json and its smaa_* shaders ported from [SMAA](https://github.com/iryoku/smaa) by Jorge Jimenez et al., MIT license
- fxaa.glsl follows the NVIDIA FXAA 3.x whitepaper, with edge search and subpixel blending as in three.js FXAAShader (MIT) and libretro fxaa.glsl
- liquidglass.fx.json and liquidglass_mix.glsl adapted from [LiquidGlass](https://github.com/OverShifted/LiquidGlass) by Sepehr Kalanaki, MIT license
