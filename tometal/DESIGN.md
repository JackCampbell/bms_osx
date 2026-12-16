# tometal render pipelines

## Model

A render pipeline is made from six things and nothing else:

    vertex shader x pixel shader x attachment formats (4 colour, depth, stencil) x sample count x output mode
        x vertex input layout

Every other piece of D3D9 render state is draw-time data in the state buffers (`MtlVSState`, `MtlPSState`).
The pipelines are built ahead of play from the game's own shader-pair list. That is shaderapi's program
cache, `glbaseshaders_osx.cfg` plus `glshaders.cfg`, which shaderapi walks through `WarmShaderPair` while
the game starts, and again at the end of a map's loading screen (`EndMapLoad`) for the shaders the map
loaded. A draw looks its pipeline up and never waits on a compiler. A pair the list does not name, or names
for other formats, is built synchronously at its first draw and logged as created during play, with the
number of other keys the pair has. The target is zero. For a shader converted to a family (below) every combo is the same
program, so one pair stands for all the family's combos.

## Output mode

On Apple GPUs a fragment function that *can* read `[[color(n)]]` or *can* discard loses hidden-surface
removal for every draw that uses it, even when that path never runs. Measured with a micro-benchmark
(M-series, 2560x1440, 40 layers drawn back to front, depth on):

| fragment function | 1x | 4x |
|---|---|---|
| plain opaque | 1.4-1.9 ms | 1.1 ms |
| fixed-function write mask RGB | 0.9 ms | 1.1 ms |
| can discard, never does | 3.5 ms | 2.8 ms |
| can read colour(0), never does | 33.9 ms | 33.1 ms |
| fixed-function blend (no depth) | 33.6 ms | 32.7 ms |
| programmable blend (no depth) | 32.7 ms | 33.2 ms |

So one function per pixel shader would make opaque geometry pay like translucent geometry. The pixel
shader has one function, specialised by a single function constant, the output mode. That gives a fixed
set of variants, chosen by the *kind* of draw and never by its values:

- **opaque, mask m** (m = the 4-bit `COLORWRITEENABLE`; Black Mesa uses F, 7, 8 and 0): no colour read, no
  alpha-test discard. Write mask stays fixed-function because it keeps HSR. Mask 0 is the depth-only draw.
  Colour targets 1..3 take `COLORWRITEENABLE1..3`, as D3D9 does (ToGL masks every target with the first's); the
  shader API keeps those at F, so the viewmodel's G-buffer pass writes its rim exponent into the normal target's alpha.
- **alpha test, mask m**: as opaque, plus the D3D9 alpha test, with its function and reference from
  `MtlPSState`.
- **blend**: the general pipeline (below) reads every colour attachment and applies everything from `MtlPSState`:
  the alpha test, the blend factors and op, the write mask, and destination alpha = 1 for a target without alpha
  (`rgbOnly`). One pipeline serves every blend state. On one target that costs the same as fixed-function, at 4x MSAA
  too, but a draw's own pipeline blends fixed-function with the D3D9 factors in its key: gblight's additive light pass
  into three targets cost 0.6 ms more per frame on the bs_c0m0c tram blending in the shader.
- **alpha to coverage** (`ADAPTIVETESS_Y` with MSAA): a bit on the opaque and alpha-test modes. Black Mesa
  reports no alpha-to-coverage support, so it should never be set.

The boundary: programmable blending needs `[[color(n)]]`, which only Apple GPUs have. On other GPUs
(Intel/AMD Macs) the general pipeline is fixed-function too and keeps the row's blend state (below, Other GPUs).

## General pipelines and the draws' own

The pair list names pairs and formats, not vertex declarations, and a draw's output mode and vertex input are only known
at the draw. So for each pair, format set and sample count in the list:

- the **general** pipeline is built before play, and the loading screen waits for it. It reads the vertex input at the
  draw, and on an Apple GPU it is blend mode: with blending off `MtlPSState` carries ONE, ZERO, ADD and the shader
  applies the write mask and the alpha test itself, so it draws *any* draw of the pair, the same image;
- a draw's **own** pipeline (its output mode and vertex input layout; a family member's combo) is queued at its first
  draw and built in the background at utility QoS, two at a time. Until then the draw uses the general pipeline
  (counted: changes to a general pipeline). That costs HSR and the slower vertex fetch for as long as the build takes,
  never a hitch.

Without programmable blending (Intel/AMD) the general pipeline keeps the row's mode and blend state and drops only the
layout.

## Vertex input

Vertex pulling. The vertex shader has no `[[stage_in]]`; it reads `[[vertex_id]]` and the five stream
buffers (`buffer(2..6)`). For each attribute it takes the stream, offset and type that `MtlVSState::attr`
gives for the draw, plus the stream stride and length. That is built from the declaration and
`SetStreamSource` at the draw, with these rules:

- the D3D9 types and their expansion to float4: FLOAT1-4 (missing y, z = 0, w = 1), D3DCOLOR and UBYTE4N
  (normalised bytes, memory order, as ToGL), UBYTE4 (unnormalised), SHORT2 (unnormalised, (x, y, 0, 1));
- an attribute the declaration does not supply reads (0, 0, 0, 1) (ToGL's disabled array);
- an attribute that does not fit in its stream's stride is read at vertex 0: the 4 KB zero flex stream, and the
  tangent a compressed vertex's declaration keeps past the vertex's end (only a shader family reads it, in its branch
  for uncompressed vertices);
- a read past the buffer's end reads zero.

Read at the draw, the fetch is a switch on the type per attribute. Apple GPUs fetch vertices in shader code anyway, and
`stage_in` compiles to loads specialised to the layout; the switch cost about 1 ms of GPU time (+20%) on bs_c0m0c, all
in model draws. So the layout (the attributes the shader reads, and their streams' strides) is a key field: function
constants `togl_vl<i>` and `togl_vs<s>` specialise the vertex function to it, and the draw's own pipeline uses that.
Lengths stay draw-time data.

## How many pipelines

The Blue Shift start route (bs_c0m0a, b, c; cold Metal cache): the loading screens build 1142, 87 and 13 general
pipelines (the first waits about 21 s cold, under 2 s warm), and 653 draws' own pipelines follow in the background
(39 vertex input layouts in the session). 65 pipelines are built at a draw: pairs whose dynamic combos the pair lists
do not name (gbbrush, gbskin, gbprop, gbeye, screen-space effects), 50-100 ms each cold. The backbuffer set also exists
at the player's MSAA count: only that one count is built, and a mode change rebuilds those pipelines.

## Shader families

A converted shader is one Metal program for all of its combos; the combo a draw selects is draw-time data. Converted by
hand: gbbrush's, gbskin's and gbprop's VS, gbeye_refract, gbprop_gbuffer, vertexlit_and_unlit_generic (VS and PS each),
depthwrite, gbskin_gbuffer's PS, gblight's PS, the intro screen-space effect's PS. Converted automatically (below): 69
more programs, among them gbbrush's, gbskin's, gbprop's and gb4way's PS, gb4way's VS, lightmappedcleaned,
gbbrush_gbuffer's PS, gbxog's PS, gbteeth, gbeyes, gbcable, water, refract, sky, shadow, the post-process chain
(engine_post, bms_postprocess, blurfilter, downsample_nohdr, motion_blur, grfinal) and spritecard's VS. The combos the
pair lists name that are not members are mostly one-combo shaders, plus spritecard's and sprite's PS, a few VS (gbxog,
gbfast, vertexlit_and_unlit_generic_vs20) and gb4way_gbuffer's single-bump and new-specmap combos.

There is no per-combo shader corpus. Every shader that is not a family member is translated when shaderapi makes it,
as any mod's shader is, and compiled only once a pipeline, a pair-list row or shaderapi's preload needs it: most combos
a material load makes are never drawn. Until then it keeps only its D3D9 tokens; the translation cache keeps the
shaders compiled, Metal's own cache their compiled form.

- **Source.** `materialsystem/stdshaders/<shader>_family.fxc` is the shader's `.fxc` with each `#if` on a combo turned
  into a uniform branch. `devtools/bms_fxc/family.py build tometal/mtlfamilies.h <family.fxc>...` compiles them with the
  retail fxc into one ps_3_0 / vs_3_0 program each and writes the bytecode and the combo table (the retail combo order,
  from the original `.fxc`). Each combo with more than one value is a float in `g_FamilyCombo`, registers from the
  family's `FAMILY` line (registers the shader does not read, so the D3D9 constant layout is unchanged: a skinned
  vertex shader's from c217, past the bones; ToGL's vertex bank is c0..c227, c226 and c227 the clip planes);
  single-valued combos are literals. `FAMILY_ONLY: <combo>=<value>` makes a combo a literal: combos with another value
  are not members (the vertex families pin `MORPHING` to 0: tometal binds no vertex texture, so the engine never
  morphs on the GPU, and a morph sampler the draw does not bind is an error; vertexlit's PS pins the flashlight combos,
  which no pair list names). `<family.fxc>@<combo>=<value>` builds one program per value of a combo that changes a
  sampler's type (gblight's `LIGHT_TYPE`: a cube or 2D cookie); a member takes the first program it belongs to.
- **Automatic.** `auto:<shader>[@<combo>=<value>,...]` converts a shader's recovered source: each `#if`/`#elif` on a
  combo inside a function becomes a branch (below), a file-scope `static const` of combos a macro; declarations under
  file-scope `#if`s on combos become one each (renamed, selected by a macro), samplers sharing a register one sampler;
  the registers come from a first compile. A shader it cannot convert keeps its combos. Each member combo, compiled
  from the family source with literal values, is dataflow-equivalent to the retail bytecode for every automatic family,
  on the combos the pair lists name and on samples of the rest.
- **Branches.** ps_3_0 takes implicit derivatives (`tex2D`) inside dynamic flow control only at input coordinates. A
  branch that samples or returns therefore tests a bool register: the hand families' `FAMILY_BOOL` combos get
  `FB_<name>` (not 0) or `FB_NOT_<name>` (0), or with `<name>!=<v>` / `<name>==<v>` `FB_<name>_NOT_<v>` /
  `FB_<name>_IS_<v>`; an automatic family one bool per distinct `#if` expression. `FAMILY_BOOL_BASE: <n>` starts them
  at b<n> past the shader's own. The table gives each bool its expression over the combos (`MtlFamilyBool`, postfix);
  the device evaluates it for a member. Such a test is one bool alone (fxc only keeps `if (b)` static, and a bool in
  arithmetic fails with X4509). Every other branch is a `[branch] if` on a float combo; without `[branch]` fxc flattens
  and runs both sides; ps_2_x and vs_2_0 programs (no flow control) select with `if` on the float. Returns move to the
  end (an early return makes everything after it dynamic).
- **Hook.** `CreatePixelShader` and `CreateVertexShader` read the combo from shaderapi's label (`<ps|vs>-index` is the
  static combo times the dynamic count, `<ps|vs>-combo` the dynamic one: the combo is their sum). A converted shader's
  D3D9 object is a *member*: it holds a reference to the family's program and its combo's values (`MtlFamilyValues`).
  The program is translated and compiled once, at the first member (a loading screen). Members share its serial, so a
  pipeline key names the family and never a combo. The translation reads the program's combo registers from the state
  buffer (`MtlVSState::fc`, `MtlPSState::fc`), where the draw puts the member's values with its bools and loop counts,
  and a member uploads the constants its own combo's shader reads (counted from its retail bytecode as ToGL counts):
  combo registers past the bones (c217) would otherwise make every draw upload 3.5 KB. The member's sampler mask is its
  own retail bytecode's too.
- **Bools.** ToGL uploads the pixel shader's `fb0` and the vertex shader's `b0..b3` only. The device fills those as ToGL
  does plus a member's own bool registers; the translation reads every bool a shader declares from the state. fxc
  writes an if/else on a bool as `if !b<n>`, which ToGL's translator takes on the Mac.
- **Loop counts.** A light loop's count is an int register (`FAMILY_INT` → `FI_<name>`, `[loop]` so fxc emits `rep`):
  from i0 in a PS, i1 in a VS (ToGL uploads the VS's i0, the light count, and no PS int). The device fills them like the
  bools.
- **Windows builds.** Six forward pixel shaders ship twice: Windows' build and ToGL's `_togl` one. gbbrush, gbprop,
  gbskin and gb4way's `_togl` builds lack moss and the new specmap, gbskin's and skin's rim light and
  `PHONG_USE_EXPONENT_FACTOR`, and gblight's clamps its outputs at 0. Metal draws the Windows builds, as Windows does
  (stdshader `MacMetalShaders`: the launcher's `-macrenderer_metal`); OpenGL draws the `_togl` builds, as Linux does.
  Their families are the Windows builds (equivalent to the Windows bytecode). A pair-list row names the
  build of the renderer that recorded it; shaderapi reads it as the running renderer's build (`MacRendererShaderBuild`,
  the combo indices moved between the two builds' orders) and drops a row whose combo the `_togl` build lacks. The
  gbuffer passes and the vertex shaders are the same bytecode in both builds and stay `_togl`. gb4way_gbuffer's
  recovered source lacks the new specmap, so those combos are not members.
- **Varyings.** A family PS program reads every varying any of its combos reads; Metal refuses a pipeline whose vertex
  function does not write one. Each such input is gated by a function constant (96 + its slot), set false for a pair
  whose vertex shader does not write it (a non-member VS, or a VS family with a combo pinned): the combo never reads it.
- **Built ahead.** A list row of two family programs stands for the pair at every format set the lists name: those
  general pipelines are queued in the background at the end of a map's loading screen. A pair no row names, of one
  family program and a one-combo shader or another family program, comes from the loaded materials' state snapshots
  (shaderapi, `EndMapLoad`) and is queued first in the background (the intro effect: `screenspaceeffect_vs20` with its
  family PS).
- **Specialised.** The general pipeline runs the family program; a member's draw's own pipeline (built in the background
  at its first draw, as any draw's own) runs it with every combo, bool and int of the member as function constants (32..
  combo register elements, 64.. bools, 80.. ints; `MtlPipelineKey::own`), so the steady state costs what the combo's own
  shader costs. The family programs' uniform branches had cost the GPU about 0.5 ms per frame on the bs_c0m0c tram
  (gblight's light passes most of it, the gb* and vertexlit shading in the backbuffer 0.15), enough to make the frame
  wait for the GPU. `FAMILY_SPECIALIZE: <combo>...` gives a program's general pipelines variants too, built before play
  for the list rows (at most 16 value sets): gblight's `LIGHTBUFFER_QUALITY` and `GBUFFER_QUALITY`, 7 per light type, 49
  general pipelines on the Blue Shift start, as its light passes are the most expensive while the own pipelines build. A
  pixel shader member's key also carries the colour targets its own combo writes, so a light pass without the spec
  buffers leaves those targets alone as the retail combo does.
- `-mtl_nofamily`: every combo its own program; `-mtl_nofamily <name>[,<name>...]` only those shaders (A/B).

Measured on the Blue Shift start route (cold: uncached content clones, cold Metal cache; machine
load in brackets; a busy disk is the USB drive shared with other jobs):

| cold route | built at a draw | frames > 100 ms | worst |
|---|---|---|---|
| per-combo programs, busy disk (5-6) | none, draws left out instead | 34 | 878 ms |
| families, busy disk (5-6) | none | 8-9 | 662-700 ms |
| per-combo programs, quiet (3-4) | none, draws left out in 26 frames | 1 | 118 ms |
| families, quiet (2-4) | none | 0 | 33 ms |

In play: the frame that writes the changelevel save (`FinishAsyncSave` on the main thread, 50-110 ms) is not counted.

The session translates 2,812 shaders instead of 14,329 (11,546 combos are members of 29 family programs). Every worst
frame on a busy disk is one or two 1 MB VPK read-cache lines read on the main thread (`BMS_IO_TRACE`): footstep sounds
from `bms_sounds_misc_014`, and textures and materials loaded at their first draw. Per-combo programs read the same files the
same way (543 main-thread reads over 200 ms against 339). The snapshot pairs add nothing before play (114 keys queued
first in the background).

Warm route (mean frame time / mean of the slowest 1%; bs_c0m0a and b are bound by the render thread, the queued
material system's): families 4.72-4.88 / 9.0-9.4 ms, `-mtl_nofamily` 4.69 / 9.1 ms, per-combo programs 5.01-5.06 / 10.2-10.3 ms. On the
paused bs_c0m0c tram, uncapped, the GPU is busy 5.88 ms per frame with families, 5.95-6.10 with `-mtl_nofamily`, 6.05
with per-combo programs. The draw's CPU: the vertex and pixel state blocks have their own dirty bits (a stream's new buffer or offset
changes only the vertex block's lengths; blend, alpha test and targets only the pixel block; a shader change only a
family member's values), the pixel block is sent when it differs from the encoder's, a draw that changes only stream
buffers or offsets keeps the vertex attributes, and the encoder's streams are rebound only where they differ. The vertex
block (640 bytes against the per-combo programs' 400, sent at each stream change for the lengths) still costs about 0.05 ms per frame
more than per-combo programs. shaderapi's `RenderPass` checks the samplers' textures for shareable ones from a per-sampler cache
(saving 0.4-0.6 ms per frame of cache misses). Families stay about 0.1 ms behind `-mtl_nofamily` on the render thread
(a member's values in the state blocks); the per-member specialised pipelines add nothing to that (without them, fewer
pipeline changes and costlier draws in the driver cancel out).
Images (the Black Mesa menu map, a fixed camera): the family and `-mtl_nofamily` differ in 1,659 pixels of 921,600
(0.18%, 28 over 8 levels), on the seated characters' silhouettes (the skinned vertex family's different arithmetic
order); two `-mtl_nofamily` runs differ in about 550. The Blue Shift menu picks a random map, so it does not compare.

Without the per-combo libraries (Blue Shift start route against shipped per-combo libraries, same machine and load, a Wine process and
Steam busy beside it; warm: 4 runs each, alternating):

| | shipped libraries | families, no corpus |
|---|---|---|
| shipped Metal shader libraries | 306 MB | none (libtometal +140 KB of family table) |
| cold route: built at a draw / frames > 100 ms / worst | 1 / 4 / 228 ms (load 6-11) | 1 / 0 / 91 ms (load 4-5) |
| cold launch to play / changelevels | 66 s / 3.0, 2.7 s | 63 s / 2.9, 2.6 s |
| warm launch to play / changelevels | 8.9-9.3 s / 2.5-2.8 s | 9.1 s / 2.7 s |
| warm mean / slowest 1% | 4.85-5.13 / 9.7-11.7 ms | 4.90-5.15 / 9.4-13.4 ms |
| Metal cache after cold BS + BM routes | 29.5 MB | 33.1 MB (24.8 of BS's 31.0 MB built in play: draws' own pipelines) |

A session translates about 1,800 shaders (0.7 s on the workers) and compiles about 140 of them; the translation cache
file is 1.5 MB. The menu camera differs from GL in 55 pixels by more than 8 levels (shipped libraries: 120): the shipped
library function for one shader drew a distant scientist's head dark; compiled at runtime (here, or with the shipped
libraries off) it matches GL.

## Other GPUs (Intel Macs)

Intel Macs have Intel or AMD GPUs: the Mac2 family, immediate-mode, no tile memory. `MtlGpu()` reads the device once
(`supportsFamily:MTLGPUFamilyApple1`, `hasUnifiedMemory`) and every difference is taken from it at run time, never from
the architecture; `-mtl_emulate_nonapple` takes all of these paths on an Apple GPU (the device log line says which):

- **Colour attachment reads.** No programmable blending: the shaders are compiled with `TOGL_FBFETCH` 0, which drops
  their `[[color(n)]]` inputs, and every blend draw blends fixed-function. The general pipeline keeps the draw kind and
  blend state, so a pair-list row with blending is built ahead with its GL blend factors and equation mapped back to
  D3D9's (rows record them); those blend states are not crossed with the family pairs.
- **Formats.** No packed 16-bit formats (`B5G6R5`, `BGR5A1`) and no `R8` / `RG8` sRGB: X1R5G5B5, A1R5G5B5, R5G6B5, L8
  and A8L8 are expanded to BGRA8 at upload (and packed back at a lock's readback), as R8G8B8 and A4R4G4B4 are everywhere.
- **Storage.** No shared-storage textures: the Qt UI's IOSurface texture is managed. On a discrete GPU (no unified
  memory) static vertex and index buffers are managed and flushed with `didModifyRange` at unlock; dynamic buffers and
  the per-frame rings stay shared.
- Everything else tometal uses is in Mac2: BC formats, `Depth32Float_Stencil8`, texture swizzles and views, deferred
  MSAA store actions, function constants, `[[vertex_id]]` pulling, fences. Sample counts come from
  `supportsTextureSampleCount`. There is no tile shading, imageblock, raster order group, memoryless target, argument
  buffer or compute. libtometal and shaderapimetal need macOS 11 (`build/wscript`); the launcher uses OpenGL before that.

## Deleted

- `MtlPipelineKey`'s declaration hash; `MtlPipelineRecipe`.
- The per-combo shader libraries (`tometal_shaders.*.metallib`, 22,632 functions, 306 MB) and their build from a
  recorded GLSL corpus (`metal/shipped.py`, `build_metallib.py`, `shipped/corpus.tar.xz`).
- The recorded lists: `tometal_pipelines.bin`, `tometal_maprecipes.bin`, the game dir's `mtlpipelines.bin`,
  and the record and replay of them. Also siblings (`mtlsiblingaxes.h`), the MSAA recipe copies, the
  pipeline archive shards (Metal's own per-app cache keeps compiled pipelines), the shipped pipeline
  archive, and the devtools that make or merge recipe lists.
- The skip and wait for pipelines that are not ready: `DrawRequired`, the budgets, claims and promotion,
  async builds, skipped occlusion-query draws, skipped depth draws, `mtl_hold_targets`, and the test hooks
  for these.

## Measured, and not done

- **Dynamic combos from the retail `.vcs` files** (pairs crossed from the static combos the pair lists name). Blue
  Shift's list has 147 static pairs; crossing their dynamic combos gives 91,362 pairs, 32,022 after pruning the
  variables VS and PS share, and about 5,400 with the settings variables fixed as well (about 10,200 for both lists).
  At about 130 ms of compiler time per cold pipeline that is a loading screen of over a minute. The `.vcs` files hold
  no variable names or skip expressions. A shader family makes its combos draw-time values instead.
- **Metal 4** (`MTL4Compiler`, unspecialised pipeline descriptors, macOS 26). Formats, blend state and write mask can
  be left unspecialised and filled in per draw kind; function constants, sample count, depth format and the functions
  cannot. That would remove the format and blend fan-out on macOS 26, not the compile per function.

