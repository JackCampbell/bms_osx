# Request (bms-render-r2 -> bms-headers-r2): FlashlightState_t assigns with memcpy

Retail copies `FlashlightState_t` (152 bytes, same layout as ours) as one block wherever it is assigned:
`Draw_Eyes_Refract_Internal` (stdshader_dx9 0x75b70) copies `GetFlashlightStateEx()`'s result into its stack
local with `mov ecx, 0x26; rep movsd`, and `CShaderAPIDx8::SetFlashlightStateEx` (shaderapidx9 0x2d240, 261 B)
copies into `m_FlashlightState` with GCC's inline-memcpy expansion for an unknown-alignment destination
(`test edi, 1` / `test edi, 2` prologue, then `rep movsd`). Ours copies member by member, because `Vector`'s
user-declared `operator=` makes the implicit assignment non-trivial. A plain trivially-copyable struct would give
`rep movsd` in both places but no alignment prologue in the second; a user-defined `operator=` that calls `memcpy`
gives exactly both forms (stack destination: alignment known; `this`-relative destination: unknown in GCC 4.8).

Patch: `render-flashlightstate-memcpy-assign.patch` (public/materialsystem/imaterialsystem.h). The copy constructor
stays implicit (VertexLitGeneric's `FlashlightState_t state = ...` copy-constructs and already matches).
With it, eye_refract_helper.o goes to 5/5 exact; module-wide numbers for the render modules are in the
bms-render-r2 commit that applies it as an overlay. Client and engine code that assigns `FlashlightState_t`
(flashlight effects, shadow manager) should be re-measured by their owners. bms-render-r2 keeps it as a local
overlay until it lands.
