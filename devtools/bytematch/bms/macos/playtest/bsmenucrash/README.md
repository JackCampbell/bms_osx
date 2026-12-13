# Blue Shift pause-menu crash (lane bms-r16-bsmenucrash)

Tools that reproduced the 2026-12-13 Blue Shift menu crash (`QQuickPropertyChanges::actions()+1192`, address 0x10)
and tested the fix in `blackmesaui/BlackMesaUIInstance.cpp` (OSX: deferred deletes before input inside
requestImageData and before polishSyncAndRender's synthetic hover). Paths point at the lane folder
`/Volumes/Expansion/mac-ports/blackmesa-work/bms-r16-bsmenucrash/`.

- Stage `s1`: `cp -c` clone of `int51/mac-game/game` with private bundle ID (`blueshift/private_id.py`), Blue Shift
  from `bms-r12-blueshift/content` in `s1/ws/2424633574/bshift`, whose `cfg/skill_manifest.cfg` (a private copy)
  ends with `r16_hook`: `pause.cfg` loads bs_c0m0b and the hook opens the pause menu.
- `build.sh [clone]`: clone int48's out dir (int51's build), configure from the lane worktree, build BlackMesaUI.
  `buildhook.sh <suffix>`: same with the TEST-ONLY UI hook (`settingscrash/uihook.inc`, inserted by `addhook.py`,
  source restored after), made loadable from the stage (`settingscrash/fixui.sh`).
- `run.py start|ui|stop`: background run through `playtest/nofocus/launch.sh` (offline Steam stub, windowed,
  -nosound); `ui` sends hook commands (`move`, `down`/`up`, `js`, `chk`, `wait`) from a file and prints the answers.
- `repro.sh <tag> [N]`: start, attach lldb (stack on crash), open Options (`to_options.txt`), then N times
  `repro2.txt` (21 tab switches, each followed by 40 frames of cursor moves over the rows).
  Unfixed: crash in the first cycle (same stack as the user's dump, hover from a posted mouse move inside
  requestImageData). Fixed: 6 cycles, no crash.
