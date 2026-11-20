# Request for `bms-headers-r2` (coordinated with `bms-ccl-world-b`, `bms-render-gb`, `bms-render-r2`)

## `GPU_GBufferState_t` embeds a nested deferred-light substruct at `+0x80` (`sizeof == 0x2c0`)

### Evidence from retail Windows `shaderapiempty.dll` (26713286)

In retail Windows `shaderapiempty.dll`, `CShaderAPIEmpty::GetGBufferState` (`0x10002e10`) calls
`GPU_GBufferState_t::GPU_GBufferState_t(const GPU_GBufferState_t &)` at `0x10001c60` (229 B),
which copies `m_matData0` and `m_matWorldToProjection`, then **calls an out-of-line copy constructor**
at `0x100019e0` (640 B) on `this + 0x80` (`src + 0x80`), then copies `m_flInvViewWidth` through
`m_nShadowFilterQuality`.

The 640-byte substruct copy constructor at `0x100019e0` copies bytes `+0x00..+0x2bf` (exact layout of
`m_vecLightCenter..m_flLightNormalBias`, identical to `newLightShaderData_t` in
`game/client/newrenderer.h`):
- `+0x00..+0x5f`: 6x (`Vector` + `float`) -> 3x `movl` + `flds/fstps`
- `+0x60..+0x7f`: 2x `Vector4D` -> 8x `flds/fstps`
- `+0x80..+0xbf`: `VMatrix` -> `rep movsl` x 0x10
- `+0xc0..+0x23f`: `VMatrix[6]` -> `rep movsl` x 0x60
- `+0x240..+0x29f`: `Vector4D[6]` -> 24x `flds/fstps`
- `+0x2a0..+0x2b7`: `float[6]` -> 6x `movl`
- `+0x2b8..+0x2bf`: 2x `float` -> 2x `flds/fstps`

### Verified result on Windows `shaderapiempty.dll`

Wrapping `m_vecLightCenter..m_flLightNormalBias` into a named struct `GPU_GBufferLight_t m_Light;`
inside `GPU_GBufferState_t` in `public/materialsystem/imaterialsystem.h` yields:
- **`shaderapiempty.dll` functions**: `619/620 (87.8% B)` -> **`621/621 (100.0% B)`** (both
  `GPU_GBufferLight_t::GPU_GBufferLight_t` 640 B and `GPU_GBufferState_t::GPU_GBufferState_t` 229 B
  byte-exact!).
- **Whole-file PE diff**: `102,400 == 102,400 (+0 B)`, Rich header 12/12 identical, `.text` 62,922
  (+0 B, 95.4% direct), `.rdata` 25,790 (+0 B, 97.1% direct), `.data` 6,144 (+0 B, 95.9% direct),
  `.reloc` 5,972 (+0 B, 98.7% aligned).

### Callers that would need updating alongside the header (only 7 files)
- `game/client/newrenderer.cpp` (6 `memcpy(&m_GBufferState.m_vecLightCenter, ...)` -> `m_GBufferState.m_Light = ...` or `&m_GBufferState.m_Light`, plus `m_GBufferState.m_Light.m_vecLightShadowRect[0]`)
- `game/client/newpostprocess.cpp` (2 `m_vecLightShadowRect[0]` accesses)
- `materialsystem/stdshaders/gblight.cpp` (`state.m_Light.m_vecLightOrigin.Base()`)
- `materialsystem/stdshaders/{xbownewscope_gather,depthcopy,copyshader,Downsample}.cpp` (`state.m_Light.m_vecLightShadowRect[0]`)

(Verify Linux `shaderapiempty_srv.so` and `shaderapidx8.o` are byte-identical or improved before landing.)
