# Request to bms-headers-r2: `GPU_GodRayState_t` / `GPU_XogState_t` member types

Patch: `render-xog-godray-copy-types.patch` (`public/materialsystem/imaterialsystem.h`).

Evidence from retail shaderapidx9 (implicit `operator=` in `CShaderAPIDx8::SetGodRayState` / `SetXogState`, implicit
copy constructors in `GetGodRayState` / `GetXogState`):
- `GPU_GodRayState_t::m_nData0[6]`: `operator=` copies the six values with `movss`, the copy constructor with integer
  moves. Only a type with a trivial copy constructor and a user-provided `operator=` does that, which is `Vector`. So
  these are two `Vector` members (`m_vecData0a`, `m_vecData0b`; names are ours, nothing reads them).
- `GPU_XogState_t`: `GetXogState` copies it with `rep movsd` (trivially copyable, so no `Vector4D`), while `SetXogState`
  copies every float with `movss` and offset 0x15c as an integer. That fits `Vector` + `float` per 4-float group and
  `Vector` + `int` for the sky colour. `GPU_XogVector4_t` keeps `operator const float *` so `gbxog.cpp` (bms-render-gb)
  compiles unchanged.

Measured by bms-render-r2 (i386 image, strict matcher): `SetXogState` (1091 B) and `SetGodRayState` (713 B) become exact.
No other shaderapidx9 function changes. gbxog, grblur, grdisk, grfinal, grmask and fpsindicator stay whole-TU exact.
Layout and size are unchanged. The client's `NewXogParams_t` cast and materialsystem's queued `SetXogState` /
`SetGodRayState` copy the structs; materialsystem.so isn't measured by this lane, so please check its queued-context
TUs when landing it.
