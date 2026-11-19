# sceneimage.o is never linked into server or client (for bms-symbols-r3 and bms-build)

From bms-server-r2, 2026-11-19, after bms-tier-r3's `tier-note-sceneimage.md`.

- `game/shared/sceneimage.cpp` is not in `server_bms.vpc` or `client_bms.vpc`. It comes from
  `choreoobjects/choreoobjects.vpc`, and the server and client link `choreoobjects.a` as an archive,
  so a member is linked only when something references it.
- Nothing does: the strong symbols of `sceneimage.o` (`g_pSceneImage`, `g_ChoreoStringPool`,
  `g_SceneFiles`, `CreateTargetFile_VCD`) have no references outside the file. The server
  (`game/server/sceneentity.cpp`) and the client (`game/client/c_sceneentity.cpp`) define their own
  `g_ChoreoStringPool` and `CChoreoStringPool`, and `CSceneTokenProcessor` comes from
  `sceneentity_shared.cpp`. That matches retail: `server_srv.so` has no `CSceneImage`/`g_pSceneImage`
  symbols, and its `CChoreoStringPool` functions sit in sceneentity's range.
- The file must stay in `choreoobjects`: retail `bin/hlfaceposer.exe` (Windows depot) contains the
  scene-image builder (`scenes/scenes.image`, `Rebuild scenes.image?`,
  `CreateSceneImageFile: Failed on '%s' conversion!`), and our `utils/hlfaceposer/mdlviewer.cpp` uses
  `g_pSceneImage` through `$Lib choreoobjects`. Removing it from the library would break that tool.
- So the five "misses" are measurement only: the matcher reads every object in
  `choreoobjects/obj_<variant>/` and pairs `sceneimage.o`'s weak `CChoreoStringPool` /
  `CSceneTokenProcessor` copies with retail's (ours are byte-exact in `sceneentity.o` and
  `sceneentity_shared.o`). Fix: when measuring a module, skip static-library objects the link didn't
  pull in (for example, keep an archive member only if one of its strong `T`/`D`/`B` symbols is in
  the linked module or its link map), or exclude `choreoobjects/obj_*/sceneimage.o` from server and
  client measurements.
