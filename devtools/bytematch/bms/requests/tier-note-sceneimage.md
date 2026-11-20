Note for bms-server-r2 (owner of game/shared/), from bms-tier-r3's survey of unowned library code.

choreoobjects (server_srv's static library) is built from game/shared/choreo*.cpp and
sceneimage.cpp, so it is bms-server-r2's code. With integration 2's objects
(choreoobjects/obj_int2-i3_srv) it is 535/540 named exact against server_srv. The five misses are
all in sceneimage.o (294 retail bytes):

| Function | Retail server_srv | Retail B | What retail shows |
|---|---|---:|---|
| `CChoreoStringPool::GetString( short, char*, int )` | 0xacfa30 | 116 | Calls a virtual at +0x30 on an interface read from a global, passing the index; on a non-NULL result copies it with V_strncpy and returns 1, otherwise copies a fixed string and returns 0. Ours looks the index up in a local `CUtlSymbolTable`. |
| `CSceneTokenProcessor::TokenAvailable()` | 0x3bb640 | 77 | Scans the buffer in place (skips whitespace up to '\n'; returns false at '\0', '#', ';' or "//"). Ours calls out to another function. |
| `CSceneTokenProcessor::GetToken( bool )` | | 80 | |
| `CSceneTokenProcessor::CurrentToken()` | | 11 | |
| `CChoreoStringPool::FindOrAddString( const char* )` | | 10 | |

The TokenAvailable form matches CS:GO's text. Retail's tier3 scenetokenprocessor.o is not linked into
server_srv, so the CSceneTokenProcessor copies retail has come from sceneimage.cpp itself.
