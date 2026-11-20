# Note for the coordinator and bms-build: the i386 image's `as` relaxes some branches differently

From bms-render-r2, round 2g (2026-11-18).

Integration 2 (`2f2fc03f`) made the build scripts default to the i386 scout image. Both images ship the
same binutils (2.22-6ubuntu1.4+srt1), but the i386 image's `as` is a 32-bit host build and the amd64
image's a 64-bit one, and they don't relax every branch the same way.

Example: `CShaderAPIDx8::CommitUserClipPlanes` (shaderapidx9, retail 0x41f50). At offset 0x22c retail
has a 17-byte forward `jmp` in the 5-byte near form. The amd64 `as` emits the same; the i386 `as`
emits the 2-byte short form, and the loop alignment after it then pads differently (930 vs 938
bytes). Same source, same compiler, same flags.

Render modules, same source (`bms-render-r2` e3dcd3d0), whole-module exact functions:

| module | i386 image | amd64 image |
|---|---|---|
| libtogl | 492 | 492 |
| shaderapidx9 | 1301 | 1302 |
| stdshader_dbg | 173 | 173 |
| stdshader_dx9 | 2157 | 2157 |

Suggestion: assemble with the amd64 image (or keep compiling there) and take only the link step's
`libgcc_eh` from the i386 image, or measure both per module before settling. `lens.py` in
`devtools/bytematch/bms/render/` lists the first instruction-length differences between a retail
function and ours, which shows this kind of miss directly.
