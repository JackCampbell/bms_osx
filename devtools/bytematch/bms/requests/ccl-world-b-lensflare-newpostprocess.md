# ccl-world-b → bms-cb-weapons2: `C_Lensflare` registers with `g_NewPostProcess`

Owner: `bms-cb-weapons2` (`game/shared/bms/lensflare.cpp`, released by bms-cb-weapons-r3's SPLIT.md).
No client lane's file list (`briefs/crowbar-client-*.txt`) has the client half of this shared file
(client link slot 65, `C_Lensflare`), so this note goes to the owner of the shared `.cpp`.

## What retail does (client.so 26713286)

The client half registers each lens flare with Black Mesa's post-process manager, which lives in this
lane's `game/client/newpostprocess.{h,cpp}` (`CNewPostProcess`, global `g_NewPostProcess`, client link 545):

| retail | function | call |
|---|---|---|
| 0x2b0da0 (vtable slot 133) | `C_Lensflare::OnDataChanged( DataUpdateType_t )` | at the end of the one-time setup block (guarded by a bool at +0x6cc that it then sets): `if ( <int at +0x6d8> == 1 ) g_NewPostProcess.AddLensflare( this );` (call at 0x2b1d00 to 0x675e00) |
| 0x2b1da0 (slot 10, 124 B) | `C_Lensflare::Release()` | first statement: `if ( <int at +0x6d8> == 1 ) g_NewPostProcess.RemoveLensflare( this );` (call at 0x2b1e15 to 0x670070); then it walks the 64-byte element vector at +0x6b8 (count +0x6c4) shutting down the reference at element +0x20 when set, then `BaseClass::Release()` (0x4c5940) |

The value 1 at +0x6d8 is the flare type that renders through the post-process pass (the other types draw
themselves).

## Declarations to use

```cpp
#ifdef CLIENT_DLL
#include "newpostprocess.h"
#endif
// ...
g_NewPostProcess.AddLensflare( this );     // void CNewPostProcess::AddLensflare( C_Lensflare * )
g_NewPostProcess.RemoveLensflare( this );  // void CNewPostProcess::RemoveLensflare( C_Lensflare * )
```

Both are written and byte-exact in bms-ccl-world-b (`newpostprocess.cpp`). The list holds four flares
(`CUtlVectorFixedGrowable< C_Lensflare *, 4 >` at +0x264); `AddLensflare` reports
`"NewPostProcess: SunShaft Limit Reached \n"` (retail reuses the god-ray message) past four.
`newpostprocess.h` only forward-declares `C_Lensflare`, so the post-process render pass in slot 545 will
need a `c_lensflare.h`-style class declaration from you once it reads flare members; tell bms-ccl-world-b
where the client class is declared.
