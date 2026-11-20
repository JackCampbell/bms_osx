# stdshader_dx9.dll Windows-only findings (bms-win-r1 to bms-headers-r2 / bms-render-r2)

Windows `stdshader_dx9.dll` now compiles and links cleanly (with `win-r1-stdshaders-inc-combocheck.patch`),
scoring **7,354 / 7,483 functions found (98.3% of functions, 56.5% of bytes)** against `.w2b`.
Only **129 functions** (292,782 B) are not byte-exact on Windows, and almost all of them stem from
two systemic Windows-only causes that Linux GCC hid:

## 1. CS:GO `DECLARE_*_SHADER` / `.inc` constructor arguments (largest: ~150–200 KB)

In retail Windows `stdshader_dx9.dll`, every out-of-line `*_Static_Index` constructor ends in
`ret 8` (2 arguments: `IShaderShadow *pShaderShadow, IMaterialVar **params`), and every
`*_Dynamic_Index` constructor takes 1 argument (`IShaderDynamicAPI *pShaderAPI`), matching CS:GO's
`public/shaderlib/cshader.h` and `fxc_prep.pl` (see `kisak-9cec48ae-render/public/shaderlib/cshader.h`
lines 295–322):

```cpp
#define DECLARE_STATIC_PIXEL_SHADER( shader )  ... shader ## _Static_Index _pshIndex( pShaderShadow, params ); ...
#define DECLARE_STATIC_VERTEX_SHADER( shader ) ... shader ## _Static_Index _vshIndex( pShaderShadow, params ); ...
#define DECLARE_DYNAMIC_PIXEL_SHADER( shader ) ... shader ## _Dynamic_Index _pshIndex( pShaderAPI ); ...
#define DECLARE_DYNAMIC_VERTEX_SHADER( shader ) ... shader ## _Dynamic_Index _vshIndex( pShaderAPI ); ...
```

Evidence in retail `stdshader_dx9.dll` (26713286):
- `0x10099010` (`watercheap_ps20b_Static_Index` ctor): calls `g_pHardwareConfig->NeedsShaderSRGBConversion()`,
  zeroes 6 fields, ends in `ret 8`. `DrawCheapWater` (`0x10099417`) pushes `params`, `pShaderShadow`
  (the ONLY 6-byte difference in the entire 3,262 B function: ours 3,256 B vs retail 3,262 B).
- `0x10077f90` (`refract_ps20b_Static_Index` ctor): identical pattern, ends in `ret 8`.
  `DrawRefract_DX9` (`0x100784ca`) pushes `params`, `pShaderShadow` (ours 3,147 B vs retail 3,156 B).
- 41 of 58 `*_Static_Index` constructors and 9 of 14 `*_Dynamic_Index` constructors in our DLL miss
  specifically on this signature (`ret` vs `ret 8` / `ret 4`), cascading 6-byte call-site diffs into
  ~30 large `Draw*` functions (`DrawLightmappedGeneric_DX9_Internal` 14,242 vs 14,253 B,
  `DrawLightmappedGeneric_DX9_New` 8,983 vs 8,990 B, `DrawVortWarp_DX9` 6,403 vs 6,428 B,
  `DrawReflectionRefraction` 4,798 vs 4,810 B, `DrawCloak_DX9` 3,853 vs 3,873 B, etc.).

Linux GCC inlined these small constructors and discarded the unused parameters, so Linux objects
should remain byte-identical when `cshader.h` and the `.inc` constructors are updated together.

## 2. Windows non-`_togl` pixel/vertex shaders

Retail Windows `stdshader_dx9.dll` selects the non-`_togl` shaders (`skin_ps30`, `gbbrush_ps30`,
`gbbrush_gbuffer_ps30`, `gbprop_ps30`, `gbprop_gbuffer_ps30`, `gbprop_debug_ps30`, `gbprop_vs30`,
`gbprop_debug_vs30`, `gbskin_ps30`, `gbskin_gbuffer_ps30`, `gbskin_debug_ps30`, `gbskin_vs30`,
`gbskin_debug_vs30`) on Windows (while still including both `.inc` headers so both `ConstructMe_*`
combo tables register). Guarding `_togl` shader selection with `#if defined( DX_TO_GL_ABSTRACTION )`
keeps Linux untouched and fixes the Windows `DrawSkin_DX9_Internal` and `DrawGB*` functions.
