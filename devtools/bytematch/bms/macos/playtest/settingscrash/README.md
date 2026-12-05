# Settings-menu crash (lane bms-r13-settingscrash)

Tools that reproduced the 2026-12-04 settings crash (`QQuickPropertyChanges::actions()+1192`, address 0x10) in a
private stage and tested the fix in `blackmesaui/BlackMesaUIInstance.cpp` (OSX input gate). Paths point at the
lane folder `/Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-settingscrash/` (tools/ there).

- `stage.py make|run|rm <name>`: private stage cloned (`cp -c`) from `int37/mac-game/game`, identifier
  `com.crowbarcollective.r13xxxxxx`, windowed, only save bms-087, offline Steam stub; the run loads bms-087 and opens
  the pause menu. `rm` also removes the stage's private Metal cache.
- `uihook.inc` + `addhook.py` + `buildhook.sh <suffix>`: TEST-ONLY BlackMesaUI build that reads UI commands from
  `<stage>/uicmd.txt` (`key`/`tap`/`move`/`down`/`up`/`js`/`chk`/`wait`; `chk` prints `NOCTX` for an object whose QML
  context is gone). Never commit the hook into `blackmesaui/`; buildhook restores the source.
  Run with `BMS_UI_TESTCMD_TIMER=1` so commands also run while the menu is hidden.
- `ui.py <stage> <cmdfile>`: send a command file and print the hook's answers; `con.sh <stage> "<cmds>"`: console.
- `repro/`: 1-options, 2-tabs-to-video, 3-select-hide-keys (the crash on the unfixed build: a key while the menu is
  hidden after closing it from the Video page); apply-resolution (change + apply after the fix).
- `build.sh [clone]`, `fixui.sh`: lane BlackMesaUI build (APFS clone of int37's build dir) and stage loading.
- `linux_proof.sh`: BlackMesaUIInstance.o / moc_BlackMesaUIInstance.o against integration 22 (byte-identical).
- `vpkls.py`: list / extract the retail QML from `bms_misc_dir.vpk`.
