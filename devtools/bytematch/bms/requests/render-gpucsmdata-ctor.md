# Request (bms-render-r2 -> bms-headers-r2): GPU_GBCsmData_t constructor

Retail `CShaderAPIDx8::CShaderAPIDx8` (shaderapidx9 0x47260) constructs `m_GpuCsmData` inline before the
body: `m_bData0`/`m_bData1` false, `m_flData0..3` = 0, `MatrixSetIdentity( m_matData0 )` (call to 0xbf8d0),
then `m_flData4..11` = 0 (after the call, so assigned in the body). `m_bData2`/`m_nData0` stay untouched.
Patch: `render-gpucsmdata-ctor.patch` (public/materialsystem/imaterialsystem.h). Only CShaderAPIDx8 has a
GPU_GBCsmData_t member in our tree. With it (and render-r2's constructor body) the constructor goes
2111 -> 3406 B (retail 3452); 0 regressions in shaderapidx9. bms-render-r2 keeps it as a local overlay.
