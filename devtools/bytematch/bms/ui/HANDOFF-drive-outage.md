# bms-ui-r2 handoff: drive outage (2026-11-18 ~17:49)

The external drives went away. This worktree's git directory is
/Volumes/Storage/sco/source-engine/.git/worktrees/t3-345239ee-da4a4081615b0e6d, so nothing could be
committed after that. This file is not committed yet either.

## State

- Branch `bms-ui-r2`. Last commit made before the outage: `8a499f80` (CTGAImagePanel layout). The commit
  for `gameui/LoadingDialog.cpp` (ClientScheme, SetProportional( true ), m_bLevelNameSet after
  SetupControlSettings; both CLoadingDialog ctors exact, LoadingDialog.o 44/44 named) was started in the
  interrupted command; check `git log -1` and `git status`. If it isn't there, commit it:
  `git add gameui/LoadingDialog.cpp && git commit -m "gameui: CLoadingDialog constructor as retail ..."`.
- Then commit this file (`git add devtools/bytematch/bms/ui/HANDOFF-drive-outage.md`).
- The only other uncommitted changes are the request-patch overlay (`public/engine/IEngineSound.h`,
  `common/language.cpp`/`.h`). Don't stage them; `devtools/bytematch/bms/ui/overlay_r2.sh` reapplies them.
- The interrupted command also started a rebuild of all UI projects (variant `ui9`) and a full
  `match_ui.sh ui9`. Rerun them once the drives are back (commands in the lane report Handoff).

## Numbers before the outage (variant ui9)

GameUI 2498/3382 found, 51.0% coverage (session start: 2430/3358, 48.2%), before the LoadingDialog fix.
GameUI2 443/464 (63.3%), BlackMesaUI 358/383 (64.0%), vgui2 720/728, vguimatsurface 448/456,
ServerBrowser 801/801, inputsystem 144/157.

## Lane report

/Volumes/Storage/sco/bms-survey/lane-ui-r2.md was updated mid-session (bottom line, metrics, fourth-session
findings, next steps, handoff). It doesn't yet mention NewGameDialog (85/85), TGAImagePanel layout, or
LoadingDialog; add them and refresh the header SHA and the final summary.

## Next steps

See the report's Next steps. Additionally: CTGAImagePanel::Paint and its scaling helper (GameUI.so 0x2a8830,
0x2a84a0; decompile with `gdec.sh GameUI gameui 0x2a7f80 0x2a8d30 out.c`), CLoadingDialog::SetLevelName,
COptionsSubVideo / COptionsSubVideoAdvancedDlg.
