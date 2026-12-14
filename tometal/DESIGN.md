# tometal render pipelines

## Model

A render pipeline is made from five things and nothing else:

    vertex shader x pixel shader x attachment formats (4 colour, depth, stencil) x sample count x output mode

Every other piece of D3D9 render state is draw-time data in the state buffers (`MtlVSState`, `MtlPSState`).
The pipelines are built ahead of play from the game's own shader-pair list. That is shaderapi's program
cache, `glbaseshaders_osx.cfg` plus `glshaders.cfg`, which shaderapi walks through `WarmShaderPair` while
the game starts, and again at the end of a map's loading screen (`EndMapLoad`) for the shaders the map
loaded. A draw looks its pipeline up and never waits on a compiler. A pair the list does not name, or names
for other formats, is built synchronously at its first draw and logged as created during play, with the
number of other keys the pair has. The target is zero. Once the shader families are single Metal shaders (`.fxc` sources), the pair becomes the
family, and the cache rows only name families.

## Output mode

On Apple GPUs a fragment function that *can* read `[[color(n)]]` or *can* discard loses hidden-surface
removal for every draw that uses it, even when that path never runs. Measured with
`bms-r18-pipekey/bench/pbbench.mm` (M-series, 2560x1440, 40 layers drawn back to front, depth on):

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
- **alpha test, mask m**: as opaque, plus the D3D9 alpha test, with its function and reference from
  `MtlPSState`.
- **blend**: reads every colour attachment and applies everything from `MtlPSState`: the alpha test, the
  blend factors and op, the write mask, and destination alpha = 1 for a target without alpha (`rgbOnly`).
  One pipeline serves every blend state. Programmable blending costs the same as fixed-function, and the
  same at 4x MSAA (no per-sample blow-up), so it is used for multisampled targets too.
- **alpha to coverage** (`ADAPTIVETESS_Y` with MSAA): a bit on the opaque and alpha-test modes. Black Mesa
  reports no alpha-to-coverage support, so it should never be set.

The boundary: programmable blending needs `[[color(n)]]`, which only Apple GPUs have. On other GPUs
(Intel/AMD Macs) the blend mode is fixed-function and the D3D9 blend factors go back into the key for blend
draws only. That is the one place a pipeline still varies with blend state.

## General and specialised pipelines

On an Apple GPU the blend-mode pipeline of a pair draws *any* draw of that pair correctly. With blending off,
`MtlPSState` carries ONE, ZERO, ADD, and the shader applies the write mask and the alpha test itself. So for
each pair, format set and sample count in the list:

- the **general** pipeline (blend mode) is built before play, and the loading screen waits for it;
- the **specialised** pipeline of the row's kind of draw (opaque or alpha test, with its mask) is built
  after, in the background, at utility QoS, two at a time;
- a draw whose specialisation is not built yet, or whose kind the row did not name, draws with the general
  pipeline and queues the specialisation. The image is the same. Only HSR is lost, for as long as the
  background build takes (counted: changes to a general pipeline).

The general pipeline also covers the rows recorded without a draw state, so their alpha-test, mask-7 and
blend draws need no build at the draw.

## Vertex input

Vertex pulling. The vertex shader has no `[[stage_in]]`; it reads `[[vertex_id]]` and the five stream
buffers (`buffer(2..6)`, as now). For each attribute it reads the stream, offset and type that
`MtlVSState::attr` gives for the draw, plus the stream stride and length. That is built from the
declaration and `SetStreamSource` at the draw, with these rules:

- the D3D9 types and their expansion to float4: FLOAT1-4 (missing y, z = 0, w = 1), D3DCOLOR and UBYTE4N
  (normalised bytes, memory order, as ToGL), UBYTE4 (unnormalised), SHORT2 (unnormalised, (x, y, 0, 1));
- an attribute the declaration does not supply reads (0, 0, 0, 1) (ToGL's disabled array);
- a stream whose attributes do not fit its stride (the 4 KB zero flex stream) is read at vertex 0;
- a read past the buffer's end reads zero.

The declaration and the strides leave the key.

## How many pipelines

From the shipped recordings, 1x: 1044 pair x format keys become 1254 pipelines with the output mode
(opaque F 738, blend 284, opaque 7 117, alpha test 7 83, alpha test F 23, other 9). There are 14
attachment-format sets at 1x. The backbuffer set also exists at the player's MSAA count: only that one
count is built, and a mode change rebuilds those pipelines. The game's pair list has 1491 pairs, which
is 1534 pair x format rows. Today's lists hold 4896 + 4167 recipes and still miss state mixes.

## Deleted

- `MtlPipelineKey`'s declaration hash, strides, blend state, alpha test and `rgbOnly`; `MtlPipelineRecipe`.
- The recorded lists: `tometal_pipelines.bin`, `tometal_maprecipes.bin`, the game dir's `mtlpipelines.bin`,
  and the record and replay of them. Also siblings (`mtlsiblingaxes.h`), the MSAA recipe copies, the
  pipeline archive shards (Metal's own per-app cache keeps compiled pipelines), the shipped pipeline
  archive, and the devtools that make or merge recipe lists.
- The skip and wait for pipelines that are not ready: `DrawRequired`, the budgets, claims and promotion,
  async builds, skipped occlusion-query draws, skipped depth draws, `mtl_hold_targets`, and the test hooks
  for these.
