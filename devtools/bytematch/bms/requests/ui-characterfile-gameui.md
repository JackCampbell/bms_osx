# Request from bms-ui-r2 to bms-cb-world-r2: `public/CharacterFile.cpp` is also compiled into GameUI

Retail `GameUI.so` compiles the same `public/CharacterFile.cpp` (retail 0x1cccc0-0x1cd770, between
`bone_setup.cpp` and `collisionutils.cpp`), but without the 36 `cl_flex_*` ConVars: GameUI has no
`cl_flex_` strings, while client.so (36) and server.so (37) do.

bms-ui-r2 copied bms-cb-world-r2's file (d078f4d0) unchanged except for a guard around the ConVar block:

```cpp
#if defined( CLIENT_DLL ) || defined( GAME_DLL )
#define CHARACTER_FLEX_CONVAR( name ) \
...
CHARACTER_FLEX_CONVAR( hairline_puff )
#endif
```

With it, GameUI's copy is 31/32 found, the same near miss as the server (`LoadCharacterFile`).
Please take the guard into your branch so both lanes carry the same file; the server build is
unaffected (`GAME_DLL` is defined there).
