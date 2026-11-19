# Request from bms-render-r2 to bms-headers-r2: Crowbar's extended D3DFORMAT enum (ToGL builds)

Retail libtogl.so has ToGL's `{ value, "D3DFMT_..." }` decode table at .data.rel.ro 0xc903c. Its values show that
Black Mesa's `D3DFORMAT` (the `DX_TO_GL_ABSTRACTION` enum in `public/bitmap/imageformat.h`) keeps the original
ordinals 0..0x1d (`D3DFMT_INDEX16` .. `D3DFMT_INDEX32`) and appends CS:GO's "new d3d format enums for Source main
engine" block (Kisak-Strike 9cec48a `public/bitmap/imageformat_declarations.h` lines 154-164), plus one more entry:

| value | name (retail table) | CS:GO value |
|---|---|---|
| 0x1e | (not in the table; `CreateTexture` treats it as depth + stencil) | `D3DFMT_D24FS8` 0x1e |
| 0x1f, 0x20 | - | `A8B8G8R8`, `P8` |
| 0x21 | `D3DFMT_G16R16F` | 0x21 |
| 0x22, 0x23 | - | `G32R32F`, `X8B8G8R8` |
| 0x24 | `D3DFMT_A2B10G10R10` | 0x24 |
| 0x25 | `D3DFMT_A2R10G10B10` | 0x25 |
| 0x26 | `D3DFMT_R16F` | 0x26 |
| 0x27 | - (Crowbar addition, name unknown) | - |
| 0x28 | `D3DFMT_D32` | 0x27 |

The FOURCC entries (`NV_INTZ`, `NV_RAWZ`, `NV_NULL`, `ATI_D16`, `ATI_D24S8`, `ATI_2N`, `ATI_1N`) keep their values;
`D3DFMT_UNKNOWN` follows `ATI_1N` (0x31495442).

Suggested: insert CS:GO's ten names after `D3DFMT_INDEX32`, with a placeholder before `D3DFMT_D32` so that it lands
on 0x28. Users: libtogl `IDirect3DDevice9::CreateTexture` (retail 0x2c430) sets kGLMTexIsDepth for D16, D24S8,
D24X4S4, D15S1, D24X8, D32, D24FS8, NV_INTZ, NV_RAWZ and kGLMTexIsStencil for D24S8, D24X4S4, D15S1, D24FS8,
ATI_D24S8; bms-render-r2 will write that once the enum exists. Only ToGL builds use this enum.
