# ccl-hud handoff: drive outage 2026-11-18 17:50

Not committed: git can't run while /Volumes/Storage is unmounted (this worktree's .git points to
/Volumes/Storage/sco/source-engine/.git/worktrees/t3-50d9a7f0-6b1bf00d70a5f273). Commit this file when the drive is back.

State at the outage:
- Branch `bms-ccl-hud`, last commit `5aa961b6`. All lane work is committed; nothing was in progress.
- Lane metric: retail coverage 630/1074 fns (58.7%), 82,821/295,881 B (28.0%), found 274/309.
- Uncommitted overlays in this worktree (other owners' files; never commit them): `public/cdll_int.h`,
  `public/engine/IEngineSound.h`, `public/gametrace.h`, `blackmesaui/IProxyUIEngineClient.h`. They are the four
  `devtools/bytematch/bms/requests/ccl-hud-*.patch` requests. A combined copy is at
  /Volumes/Storage/sco/bms-survey/ccl-hud-scratch/overlays.patch.
- Report and next steps: /Volumes/Storage/sco/bms-survey/lane-ccl-hud.md (Handoff section).
- Docker container `bms-ccl-hud` (idle, mounts this worktree) was left running.

On restart: check `git status` still shows the four overlays, then commit this file and continue with the
report's "Next" list (TU 275: `CDlcImageDownload::OnHTTPRequestCompleted` 0x408660, `ListSaveEntries`
0x406b40, `SendMessage` 0x404b30, autocomplete, workshop/mods).
