# Windows match report: integration 12 (`bms-int-12`)

For unmodified file hashes and blockers by filename, see the [Win32 whole-file comparison](windows-raw.md).

See the [Win32 recheck](windows-recheck.md) for the later builds of the skipped modules and updated measurements.

Retail: Black Mesa build 26713286 (depot 362894). Toolchain, maps (`.w2e`) and metric are integration 9's (below). Report only: round 5 prepares the port, so there is no Windows matching work.

## Bottom line

- **No Windows build break** from the round-5 merges or the applied requests. Every measured module links. The only compile failures are the ones integrations 9 to 11 had (`dedicated/sys_linux.cpp`; elementviewer's `common/debug_lib_check.cpp` and five `sfmobjects` TUs).
- **Core-16 aggregate: 102,182 / 102,980 found (99.23%), 14,593,358 / 15,161,887 B = 96.2503% B, 85,594 exact, 85,344 strict** (integration 11: 102,180 / 102,978, 96.2417% B, 85,595 exact, 85,345 strict). Retail non-CRT covered 82.80% B (82.79%).
- Exact gained / lost by function: `GameUI.dll` +0 / -1, which is a matcher artifact (below); everything else +0 / -0.
- Newly found in retail: `CAI_PlayerAlly`'s `DataMapInit` (the `CanSpeakWhileScripting` key field), `RecvProxy_Int32ToColor32` in `client.dll`, and `CLoadingDialog::ApplySchemeSettings` in `GameUI.dll`.
- Whole file after `bms-r3-wholefile/pe_identity.py`'s metadata patch: `unitlib.dll`, `vvis.exe` and `vtex.exe` are byte-identical to retail (the launchers with the default builder).
- GameUI2, BlackMesaUI and `vaudio_vorbis` have no Windows build entries and are not measured.

## The one lost row: matcher artifact

`vgui::TreeNode::OnKeyCodeTyped` (`TreeView.obj`, 817 B) is `near` instead of `exact`. Its object code is identical in integrations 11 and 12 (same disassembly of the whole COMDAT, same object size). The new `LoadingDialog` override (352 B) moved it in the linked DLL. `winmatch.pe_fields` disassembles the inline switch tables of a relocatable image as code, and at the new address a table byte decodes as a branch: one extra masked field at offset 736, so 3 bytes of the comparison differ. The same call on integration 11's DLL compares equal to retail.

## Changes vs integration 11, every rebuilt module

| module | int12 found / total (% B) | int11 found / total (% B) | exact int11 → int12 | strict int11 → int12 | exact gained / lost | found gained / lost |
|---|---|---|---|---|---|---|
| `engine` | 16587 / 16780 (95.5447%) | 16587 / 16780 (95.5447%) | 16171 → 16171 | 16153 → 16153 | +0 / -0 | +0 / -0 |
| `gameui` | 6495 / 6592 (99.0134%) | 6495 / 6591 (99.0889%) | 6087 → 6086 | 6068 → 6067 | +0 / -1 | +1 / -1 |
| `vgui2` | 1136 / 1137 (99.9951%) | 1136 / 1137 (99.9951%) | 1124 → 1124 | 1123 → 1123 | +0 / -0 | +0 / -0 |
| `vguimatsurface` | 3397 / 3398 (99.9988%) | 3397 / 3398 (99.9988%) | 3358 → 3358 | 3355 → 3355 | +0 / -0 | +0 / -0 |
| `serverbrowser` | 3719 / 3719 (100.0000%) | 3719 / 3719 (100.0000%) | 3693 → 3693 | 3693 → 3693 | +0 / -0 | +0 / -0 |
| `launcher` | 377 / 377 (100.0000%) | 377 / 377 (100.0000%) | 375 → 375 | 375 → 375 | +0 / -0 | +0 / -0 |
| `launcher_main` | 7 / 7 (100.0000%) | 7 / 7 (100.0000%) | 6 → 6 | 6 → 6 | +0 / -0 | +0 / -0 |
| `unitlib` | 32 / 34 (99.5367%) | 32 / 34 (99.5367%) | 31 → 31 | 31 → 31 | +0 / -0 | +0 / -0 |
| `shaderapiempty` | 621 / 621 (100.0000%) | 621 / 621 (100.0000%) | 621 → 621 | 621 → 621 | +0 / -0 | +0 / -0 |
| `soundemittersystem` | 323 / 323 (100.0000%) | 323 / 323 (100.0000%) | 320 → 320 | 320 → 320 | +0 / -0 | +0 / -0 |
| `stdshader_dbg` | 384 / 384 (100.0000%) | 384 / 384 (100.0000%) | 274 → 274 | 274 → 274 | +0 / -0 | +0 / -0 |
| `scenefilecache` | 186 / 186 (100.0000%) | 186 / 186 (100.0000%) | 175 → 175 | 175 → 175 | +0 / -0 | +0 / -0 |
| `replay` | 1502 / 1502 (100.0000%) | 1502 / 1502 (100.0000%) | 1462 → 1462 | 1461 → 1461 | +0 / -0 | +0 / -0 |
| `dedicated` | 4118 / 4119 (99.9830%) | 4118 / 4119 (99.9830%) | 4055 → 4055 | 4055 → 4055 | +0 / -0 | +0 / -0 |
| `server_bms` | 38084 / 38405 (95.3774%) | 38083 / 38405 (95.3398%) | 26984 → 26984 | 26864 → 26864 | +0 / -0 | +1 / -0 |
| `client_bms` | 25214 / 25396 (95.1830%) | 25213 / 25395 (95.1830%) | 20859 → 20859 | 20771 → 20771 | +0 / -0 | +1 / -0 |
| `stdshader_dx9` | 7467 / 7490 (73.1553%) | 7467 / 7490 (73.1553%) | 2749 → 2749 | 2749 → 2749 | +0 / -0 | +0 / -0 |
| `vphysics` | 3171 / 3179 (99.0211%) | 3171 / 3179 (99.0211%) | 3089 → 3089 | 3089 → 3089 | +0 / -0 | +0 / -0 |
| `materialsystem` | 4491 / 4497 (96.0799%) | 4491 / 4497 (96.0799%) | 4434 → 4434 | 4434 → 4434 | +0 / -0 | +0 / -0 |
| `studiorender` | 1120 / 1124 (97.5584%) | 1120 / 1124 (97.5584%) | 1100 → 1100 | 1100 → 1100 | +0 / -0 | +0 / -0 |
| `shaderapidx9` | 1636 / 1641 (98.9585%) | 1636 / 1641 (98.9585%) | 1604 → 1604 | 1604 → 1604 | +0 / -0 | +0 / -0 |
| `tier0` | 867 / 867 (100.0000%) | 867 / 867 (100.0000%) | 851 → 851 | 851 → 851 | +0 / -0 | +0 / -0 |
| `vstdlib` | 494 / 494 (100.0000%) | 494 / 494 (100.0000%) | 481 → 481 | 481 → 481 | +0 / -0 | +0 / -0 |
| `datacache` | 814 / 814 (100.0000%) | 814 / 814 (100.0000%) | 668 → 668 | 668 → 668 | +0 / -0 | +0 / -0 |
| `inputsystem` | 241 / 242 (99.9744%) | 241 / 242 (99.9744%) | 237 → 237 | 237 → 237 | +0 / -0 | +0 / -0 |
| `filesystem_stdio` | 1409 / 1410 (99.9968%) | 1409 / 1410 (99.9968%) | 1355 → 1355 | 1355 → 1355 | +0 / -0 | +0 / -0 |
| `vvis_launcher` | 38 / 38 (100.0000%) | 38 / 38 (100.0000%) | 36 → 36 | 36 → 36 | +0 / -0 | +0 / -0 |
| `vtex_launcher` | 36 / 37 (98.7839%) | 36 / 37 (98.7839%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 |
| `captioncompiler` | 358 / 390 (99.5764%) | 358 / 390 (99.5764%) | 238 → 238 | 238 → 238 | +0 / -0 | +0 / -0 |
| `AdminServer` | 3100 / 3424 (99.4208%) | 3100 / 3424 (99.4208%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 |
| `elementviewer` | 11277 / 12767 (94.4712%) | 11277 / 12767 (94.4712%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 |

## What was rebuilt

- Private headless prefix `windows/prefix-int12` (clone of `prefix-int11`, `Graphics=null`), outputs `windows/int12-out/{FA,FB,FC,FD,FE}/`; `wineserver -k` after the builds.
- `integration/int12/win_int12.sh <worktree> FC FD FA FB`: every stream from empty output directories, one pass. `FE` holds the default-builder launchers for the whole-file check.
- The builders' `<project>/Release` links into the stream directories were removed from the worktree afterwards.
- Not rebuilt: the other 30 SDK tool PEs of integration 9's table.
- Compare: `python3 devtools/bytematch/bms/integration/int12/compare_win12.py [--md]`.

## Windows match report: integration 11 (`bms-int-11`)

Retail: Black Mesa build 26713286 (depot 362894). Toolchain, maps (`.w2e`) and metric are integration 9's (below). Report only: round 4 audited behaviour on Linux, so Windows losses are listed, not chased.

### Bottom line

- **No Windows build break** from the round-4 merges, the applied requests or the integration fix. The only compile failures are the ones integrations 9 and 10 had (`dedicated/sys_linux.cpp`; elementviewer's `common/debug_lib_check.cpp` and five `sfmobjects` TUs).
- **Core-16 aggregate: 102,180 / 102,978 found (99.23%), 14,591,696 / 15,161,514 B = 96.2417% B, 85,595 exact, 85,345 strict** (integration 10: 102,187 / 102,984, 96.2468% B, 85,596 exact, 85,345 strict). Retail non-CRT covered 82.79% B (82.80%).
- Exact gained / lost by function: `server.dll` +3 / -1, `client.dll` +0 / -3, `engine.dll` +1 / -0, everything else +0 / -0.
- The three overrides the audit added are exact here too: `CBaseViewModel::IsViewModel`, `CBeam::SetDamage`, `CBaseToggle::GetGroundVelocityToApply`. `DecompressBZipToDisk` (680 B) became exact.
- Whole file after `bms-r3-wholefile/pe_identity.py`'s metadata patch: `unitlib.dll`, `vvis.exe` and `vtex.exe` are byte-identical to retail (checked on this tree; launchers with the default builder).

### Lost functions (not fixed)

| module | function(s) | bytes | status now | source change on this tree |
|---|---|---:|---|---|
| `server.dll` | `CNPCPuffballFungus::Spawn` | 502 | not found | `bms-r4-crowbar-game` `00534afb2` (virtual `SetModel` / `NPCInit` / `SetActivity`, as retail Linux dispatches them) |
| `client.dll` | `C_BlackMesaClientRagdoll::ClientThink` | 246 | no longer found (was found, unnamed) | `bms-r4-crowbar-game` `81640a301` (virtual `GetAbsOrigin` / `SUB_Remove`, as retail Linux) |
| `client.dll` | 80 functions of removed code: 72 `cl_flex_*` initializers / destructors, 3 for `sv_airspeedcap` / `sv_slide_momentum_factor` registration, 2 in `hud_blood.cpp`, 3 for the `CBlackMesaJumpData` datadesc | 80 found, 3 of them exact (10 B atexit destructors) | not compiled | intended: like retail Linux, retail Windows `client.dll` has no flex or slide-momentum help string, no `HudBloodSplat` and no `m_flLastLongJumpBreakTime` (`server.dll` has the strings); the ConVar names stay in the client as runtime lookups |

The two behaviour hunks are unguarded owner edits. Retail Windows matched the earlier direct calls; both forms resolve to the same implementations for the stock entity types. An `_MSC_VER` split would restore parity if wanted.

An earlier measurement of this tree also lost `CPredictionCopy::CopyFields` (1,318 B found). That was a real difference introduced by the vector4d request and is fixed by `d377f4710`; the function is found again.

### Changes vs integration 10, every rebuilt module

| module | int11 found / total (% B) | int10 found / total (% B) | exact int10 → int11 | strict int10 → int11 | exact gained / lost | found gained / lost |
|---|---|---|---|---|---|---|
| `engine` | 16587 / 16780 (95.5447%) | 16587 / 16780 (95.5447%) | 16171 → 16171 | 16152 → 16153 | +1 / -0 | +0 / -0 |
| `gameui` | 6495 / 6591 (99.0889%) | 6495 / 6591 (99.0889%) | 6087 → 6087 | 6068 → 6068 | +0 / -0 | +1 / -0 |
| `vgui2` | 1136 / 1137 (99.9951%) | 1136 / 1137 (99.9951%) | 1124 → 1124 | 1123 → 1123 | +0 / -0 | +0 / -0 |
| `vguimatsurface` | 3397 / 3398 (99.9988%) | 3397 / 3398 (99.9988%) | 3358 → 3358 | 3355 → 3355 | +0 / -0 | +0 / -0 |
| `serverbrowser` | 3719 / 3719 (100.0000%) | 3719 / 3719 (100.0000%) | 3693 → 3693 | 3693 → 3693 | +0 / -0 | +0 / -0 |
| `launcher` | 377 / 377 (100.0000%) | 377 / 377 (100.0000%) | 375 → 375 | 375 → 375 | +0 / -0 | +0 / -0 |
| `launcher_main` | 7 / 7 (100.0000%) | 7 / 7 (100.0000%) | 6 → 6 | 6 → 6 | +0 / -0 | +0 / -0 |
| `unitlib` | 32 / 34 (99.5367%) | 32 / 34 (99.5367%) | 31 → 31 | 31 → 31 | +0 / -0 | +0 / -0 |
| `shaderapiempty` | 621 / 621 (100.0000%) | 621 / 621 (100.0000%) | 621 → 621 | 621 → 621 | +0 / -0 | +0 / -0 |
| `soundemittersystem` | 323 / 323 (100.0000%) | 323 / 323 (100.0000%) | 320 → 320 | 320 → 320 | +0 / -0 | +0 / -0 |
| `stdshader_dbg` | 384 / 384 (100.0000%) | 384 / 384 (100.0000%) | 274 → 274 | 274 → 274 | +0 / -0 | +0 / -0 |
| `scenefilecache` | 186 / 186 (100.0000%) | 186 / 186 (100.0000%) | 175 → 175 | 175 → 175 | +0 / -0 | +0 / -0 |
| `replay` | 1502 / 1502 (100.0000%) | 1502 / 1502 (100.0000%) | 1462 → 1462 | 1461 → 1461 | +0 / -0 | +0 / -0 |
| `dedicated` | 4118 / 4119 (99.9830%) | 4118 / 4119 (99.9830%) | 4055 → 4055 | 4055 → 4055 | +0 / -0 | +0 / -0 |
| `server_bms` | 38083 / 38405 (95.3398%) | 38009 / 38330 (95.3484%) | 26982 → 26984 | 26862 → 26864 | +3 / -1 | +75 / -1 |
| `client_bms` | 25213 / 25395 (95.1830%) | 25294 / 25476 (95.1912%) | 20862 → 20859 | 20774 → 20771 | +0 / -3 | +0 / -81 |
| `stdshader_dx9` | 7467 / 7490 (73.1553%) | 7467 / 7490 (73.1553%) | 2749 → 2749 | 2749 → 2749 | +0 / -0 | +0 / -0 |
| `vphysics` | 3171 / 3179 (99.0211%) | 3171 / 3179 (99.0211%) | 3089 → 3089 | 3089 → 3089 | +0 / -0 | +0 / -0 |
| `materialsystem` | 4491 / 4497 (96.0799%) | 4491 / 4497 (96.0799%) | 4434 → 4434 | 4434 → 4434 | +0 / -0 | +0 / -0 |
| `studiorender` | 1120 / 1124 (97.5584%) | 1120 / 1124 (97.5584%) | 1100 → 1100 | 1100 → 1100 | +0 / -0 | +0 / -0 |
| `shaderapidx9` | 1636 / 1641 (98.9585%) | 1636 / 1641 (98.9585%) | 1604 → 1604 | 1604 → 1604 | +0 / -0 | +0 / -0 |
| `tier0` | 867 / 867 (100.0000%) | 867 / 867 (100.0000%) | 851 → 851 | 851 → 851 | +0 / -0 | +0 / -0 |
| `vstdlib` | 494 / 494 (100.0000%) | 494 / 494 (100.0000%) | 481 → 481 | 481 → 481 | +0 / -0 | +0 / -0 |
| `datacache` | 814 / 814 (100.0000%) | 814 / 814 (100.0000%) | 668 → 668 | 668 → 668 | +0 / -0 | +0 / -0 |
| `inputsystem` | 241 / 242 (99.9744%) | 241 / 242 (99.9744%) | 237 → 237 | 237 → 237 | +0 / -0 | +0 / -0 |
| `filesystem_stdio` | 1409 / 1410 (99.9968%) | 1409 / 1410 (99.9968%) | 1355 → 1355 | 1355 → 1355 | +0 / -0 | +0 / -0 |
| `vvis_launcher` | 38 / 38 (100.0000%) | 38 / 38 (100.0000%) | 36 → 36 | 36 → 36 | +0 / -0 | +0 / -0 |
| `vtex_launcher` | 36 / 37 (98.7839%) | 36 / 37 (98.7839%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 |
| `captioncompiler` | 358 / 390 (99.5764%) | 358 / 390 (99.5764%) | 238 → 238 | 238 → 238 | +0 / -0 | +0 / -0 |
| `AdminServer` | 3100 / 3424 (99.4208%) | 3100 / 3424 (99.4208%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 |
| `elementviewer` | 11277 / 12767 (94.4712%) | 11277 / 12767 (94.4712%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 |

### What was rebuilt

- Private headless prefix `windows/prefix-int11` (clone of `prefix-int10`, `Graphics=null`), outputs `windows/int11-out/{FA,FB,FC,FD,FE}/`; `wineserver -k` after the builds.
- `integration/int11/win_int11.sh <worktree> FC FD FA FB`: every stream from empty output directories (module and library sources all recompiled, because the builders track no dependencies and `public/datamap.h` changed). FD was run separately: `win/build.py --clean` cannot `rmtree` the `Release` symlinks, so the script now empties the stream directory instead. After `d377f4710`: `build9.py --files game/shared/predictioncopy.cpp --link --deps-existing client_bms`, re-measured. `FE` holds the default-builder launchers for the whole-file check.
- Not rebuilt: the other 30 SDK tool PEs of integration 9's table (as in integration 10).
- Compare: `python3 devtools/bytematch/bms/integration/int11/compare_win11.py [--md]`.

## Windows match report: integration 10 (`bms-int-10`)

Retail: Black Mesa build 26713286 (depot 362894). Toolchain, maps (`.w2e`) and metric are integration 9's (below). Report only: Linux is the matching target in round 3, so Windows losses are listed, not chased.

### Bottom line

- Every module rebuilt links; **no Windows build break** from the round-3 merges or the applied requests. The only compile failures are the ones integration 9 had (`dedicated/sys_linux.cpp`; elementviewer's `common/debug_lib_check.cpp` and five `sfmobjects` TUs).
- **Core-16 aggregate: 102,187 / 102,984 found (99.23%), 14,592,631 / 15,161,678 B = 96.2468% B, 85,596 exact, 85,345 strict** (integration 9: 102,186 / 102,980, 96.2598% B, 85,591 exact, 85,340 strict). Retail non-CRT covered 82.80% B (82.81%).
- Exact gained / lost by function: `server.dll` +6 / -2, `client.dll` +0 / -1, `engine.dll` +2 / -0, everything else +0 / -0. `server.dll` and `client.dll` % B drop by 0.02 point each because of the functions below; `stdshader_dx9.dll` finds 6 more functions (the restored morph shader combo registrations).
- Whole file after `bms-r3-wholefile/pe_identity.py`'s metadata patch: `unitlib.dll`, `vvis.exe` and `vtex.exe` are byte-identical to retail (checked on this tree; the two launchers only with the default builder, `build9.py vvis_launcher vtex_launcher` without `--r1`: the `--r1` link's Rich records differ).

### Lost functions (not fixed)

| module | function | bytes | status now | source change on this tree |
|---|---|---:|---|---|
| `server.dll` | `CC_Prop_Dynamic_Create` (`props.obj`) | 1,615 | not found | `bms-r3-server` `227e246bd` (`game/server/props.cpp`; made the Linux function exact, 2,189 B) |
| `server.dll` | `CFuncTank::NPC_Fire` (`func_tank.obj`) | 1,081 | not found | `bms-r3-server` `227e246bd` (`game/server/hl2/func_tank.cpp`; made the Linux `NPC_Fire` exact, 1,288 B) |
| `client.dll` | `C_BaseFlex::AddFlexAnimation` (`c_baseflex.obj`) | 855 | not found | `bms-r3-client` `6a94c4f09` (`C_BaseFlex` constructor, 6,855 B exact on Linux; also changes the TU's inlining) |
| `server.dll` | `CalculateBulletDamage` (`te_bullet.obj`) | 187 | no longer found (was found, not exact) | `bms-r3-crowbar-client` `51aa308a0` (`game/shared/bms/te_bullet.cpp`; already lost in pass 1, before that lane's second commit pair) |

The owners' shared-code edits are unguarded; per the round-3 rule (Linux gains kept) they were not split. A `#ifdef _MSC_VER` split of each hunk is the likely fix.

### Changes vs integration 9, every rebuilt module

| module | int10 found / total (% B) | int9 found / total (% B) | exact int9 → int10 | strict int9 → int10 | exact gained / lost | found gained / lost |
|---|---|---|---|---|---|---|
| `engine` | 16587 / 16780 (95.5447%) | 16587 / 16780 (95.5447%) | 16169 → 16171 | 16150 → 16152 | +2 / -0 | +0 / -0 |
| `gameui` | 6495 / 6591 (99.0889%) | 6495 / 6591 (99.0889%) | 6087 → 6087 | 6068 → 6068 | +0 / -0 | +0 / -0 |
| `vgui2` | 1136 / 1137 (99.9951%) | 1136 / 1137 (99.9951%) | 1124 → 1124 | 1123 → 1123 | +0 / -0 | +0 / -0 |
| `vguimatsurface` | 3397 / 3398 (99.9988%) | 3397 / 3398 (99.9988%) | 3358 → 3358 | 3355 → 3355 | +0 / -0 | +0 / -0 |
| `serverbrowser` | 3719 / 3719 (100.0000%) | 3719 / 3719 (100.0000%) | 3693 → 3693 | 3693 → 3693 | +0 / -0 | +0 / -0 |
| `launcher` | 377 / 377 (100.0000%) | 377 / 377 (100.0000%) | 375 → 375 | 375 → 375 | +0 / -0 | +0 / -0 |
| `launcher_main` | 7 / 7 (100.0000%) | 7 / 7 (100.0000%) | 6 → 6 | 6 → 6 | +0 / -0 | +0 / -0 |
| `unitlib` | 32 / 34 (99.5367%) | 32 / 34 (99.5367%) | 31 → 31 | 31 → 31 | +0 / -0 | +0 / -0 |
| `shaderapiempty` | 621 / 621 (100.0000%) | 621 / 621 (100.0000%) | 621 → 621 | 621 → 621 | +0 / -0 | +0 / -0 |
| `soundemittersystem` | 323 / 323 (100.0000%) | 323 / 323 (100.0000%) | 320 → 320 | 320 → 320 | +0 / -0 | +0 / -0 |
| `stdshader_dbg` | 384 / 384 (100.0000%) | 384 / 384 (100.0000%) | 274 → 274 | 274 → 274 | +0 / -0 | +0 / -0 |
| `scenefilecache` | 186 / 186 (100.0000%) | 186 / 186 (100.0000%) | 175 → 175 | 175 → 175 | +0 / -0 | +0 / -0 |
| `replay` | 1502 / 1502 (100.0000%) | 1502 / 1502 (100.0000%) | 1462 → 1462 | 1461 → 1461 | +0 / -0 | +0 / -0 |
| `dedicated` | 4118 / 4119 (99.9830%) | 4118 / 4119 (99.9830%) | 4055 → 4055 | 4055 → 4055 | +0 / -0 | +0 / -0 |
| `server_bms` | 38009 / 38330 (95.3484%) | 38007 / 38326 (95.3693%) | 26978 → 26982 | 26858 → 26862 | +6 / -2 | +5 / -3 |
| `client_bms` | 25294 / 25476 (95.1912%) | 25295 / 25476 (95.2133%) | 20863 → 20862 | 20775 → 20774 | +0 / -1 | +0 / -1 |
| `stdshader_dx9` | 7467 / 7490 (73.1553%) | 7461 / 7484 (73.1596%) | 2749 → 2749 | 2749 → 2749 | +0 / -0 | +6 / -0 |
| `vphysics` | 3171 / 3179 (99.0211%) | 3171 / 3179 (99.0211%) | 3089 → 3089 | 3089 → 3089 | +0 / -0 | +0 / -0 |
| `materialsystem` | 4491 / 4497 (96.0799%) | 4491 / 4497 (96.0799%) | 4434 → 4434 | 4434 → 4434 | +0 / -0 | +0 / -0 |
| `studiorender` | 1120 / 1124 (97.5584%) | 1120 / 1124 (97.5584%) | 1100 → 1100 | 1100 → 1100 | +0 / -0 | +0 / -0 |
| `shaderapidx9` | 1636 / 1641 (98.9585%) | 1636 / 1641 (98.9585%) | 1604 → 1604 | 1604 → 1604 | +0 / -0 | +0 / -0 |
| `tier0` | 867 / 867 (100.0000%) | 867 / 867 (100.0000%) | 851 → 851 | 851 → 851 | +0 / -0 | +0 / -0 |
| `vstdlib` | 494 / 494 (100.0000%) | 494 / 494 (100.0000%) | 481 → 481 | 481 → 481 | +0 / -0 | +0 / -0 |
| `datacache` | 814 / 814 (100.0000%) | 814 / 814 (100.0000%) | 668 → 668 | 668 → 668 | +0 / -0 | +0 / -0 |
| `inputsystem` | 241 / 242 (99.9744%) | 241 / 242 (99.9744%) | 237 → 237 | 237 → 237 | +0 / -0 | +0 / -0 |
| `filesystem_stdio` | 1409 / 1410 (99.9968%) | 1409 / 1410 (99.9968%) | 1355 → 1355 | 1355 → 1355 | +0 / -0 | +0 / -0 |
| `vvis_launcher` | 38 / 38 (100.0000%) | 38 / 38 (100.0000%) | 36 → 36 | 36 → 36 | +0 / -0 | +0 / -0 |
| `vtex_launcher` | 36 / 37 (98.7839%) | 36 / 37 (98.7839%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 |
| `captioncompiler` | 358 / 390 (99.5764%) | 358 / 390 (99.5764%) | 238 → 238 | 238 → 238 | +0 / -0 | +0 / -0 |
| `AdminServer` | 3100 / 3424 (99.4208%) | 3100 / 3424 (99.4208%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 |
| `elementviewer` | 11277 / 12767 (94.4712%) | 11277 / 12767 (94.4712%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 |

### What was rebuilt

- Private headless prefix `windows/prefix-int10` (clone of `prefix-int9`, `Graphics=null`), outputs `windows/int10-out/{FA,FB,FC,FD}/` started from APFS clones of integration 9's `Release` objects; `wineserver -k` after every link and at the end.
- Pass 1 (`integration/int10/win_int10.sh <worktree> FC FD FA FB`): changed TUs recompiled, libraries re-archived, affected modules relinked (includes the changed `tier1` and the whole-file lane's link-order, PDB-path and launcher-manifest changes).
- Pass 2, after the second merge's `vgui_controls` header changes (`Panel.h` and friends): every source of the Core-16 modules and their libraries recompiled (`FULL=1 win_int10.sh <worktree> FC FA FB`); `stdshader_dx9` re-measured after the last shader commit; `captioncompiler`, `AdminServer` and `elementviewer` (the tools that include those headers) rebuilt with `build9.py --r1`.
- Not rebuilt: the other 30 SDK tool PEs of integration 9's table; their sources are unchanged apart from linking `tier1` (`KeyValues.cpp` moves `IsEmpty` on MSVC), so integration 9's rows below still stand for them but were not re-measured.
- Compare: `python3 devtools/bytematch/bms/integration/int10/compare_win10.py [--md]`.

## Windows whole-tree match report: integration 9 (`bms-int-9`)

Generated for `bms-int-9` (final SHA in `/Volumes/Storage/sco/bms-survey/integration-9.md`). Retail: Black Mesa build 26713286 (depot 362894). Toolchain: MSVC 2013 Update 5 + SDK 7.1A under native wine 11 (headless, `Graphics=null`), Valve's plain Release configuration, `/Z7`, `/MP2`. Maps: `.w2e` (`bms-symbols-r3 a3b250aa4`). Every number below was built and measured from the merged tree with the lanes' own builders (`win/build.py`, `win2/build2.py` as used by win-r2/r3/r5) through `devtools/bytematch/bms/win9/build9.py` and `measure9.py` (same flags, same stand-ins, `OVERLAYS = []`), and compared function by function (`win9/compare_win.py`) with each lane's final measurement JSON.

### Bottom line

- **Core-16 aggregate (same 16 modules and metric as `bms-win-r2`; its own table reproduces to the byte from the JSONs)**:

| | found fns | found bytes (% B) | strict exact | named strict % B | retail non-CRT covered (fns, % B) |
|---|---:|---:|---:|---:|---:|
| `bms-win-r2` e854a2567 (its own measurements) | 101,522 / 102,899 (98.66%) | 14,275,250 / 15,164,768 (**94.1343%**) | 85,043 | 96.18% | 87,592 / 116,770 (81.07%) |
| lane-final hybrid (win-r2's 14 + win-r3 client + win-r5 server) | 99,312 / 100,339 (98.98%) | 14,152,346 / 14,809,753 (95.5610%) | 84,922 | 96.63% | 86,225 / 116,770 (80.61%) |
| **integration 9 (this tree)** | **102,186 / 102,980 (99.23%)** | **14,594,798 / 15,161,883 (96.2598%)** | **85,340** | **97.23%** | **88,219 / 116,770 (82.81%)** (14,296,267 B, 82.81%) |

  (the hybrid row mixes win-r5's smaller `server.dll` function set, 35,686 fns without the VGUI/NavUI TUs; int9 uses win-r2's builder set, 38,326 fns, like win-r2's own row).
- **`client.dll` vs win-r3 (`59eed543b`, 95.1636% B, 25,285 / 25,475)**: **25,295 / 25,476 found, 95.2133% B** (+10 found, +1,860 B), exact 20,863 (+4), strict 20,775 (+4), retail non-CRT 21,431 / 27,052 (87.02% B). **0 lost exact, 0 lost found.** Vs win-r2's `client.dll` (90.6119% B): +353 found, +83 exact, 0 lost exact.
- **`server.dll` vs win-r5 (`1fe60c559`, 93.4125% B, 35,144 / 35,686)** and win-r2 (92.6340% B, 37,697 / 38,289), two function-set definitions:
  - win-r2/builder set (with `SERVER_USES_VGUI` and the NavUI/vgui_controls TUs, 846 TUs): **38,007 / 38,326 found, 95.3693% B** (win-r2: 92.6340%), exact 26,978, strict 26,858 (win-r2 26,644), retail non-CRT 28,860 / 39,284 (90.42% B).
  - win-r5 set (the same 789 TUs win-r5 measured): **35,414 / 35,732 found, 95.0660% B** (win-r5: 93.4125%), exact 26,652 (win-r5 26,563).
  - Exact vs win-r5's final JSON: **+417 gained, -1 lost**; the one is a measurement artifact, not a code change (below). Vs win-r2's JSON: +218 / -3 (the other two: `PoseGunTowardTargetDirection` is gone in win-r5's later lane state too, and an MSVC lambda-hash rename).
- `engine.dll` **95.5447% B** (16,587 / 16,780, exact 16,169, strict 16,150) and `GameUI.dll` **99.0889% B** (6,495 / 6,591, 6,068 strict): identical to win-r2, 0 lost. The five render/physics DLLs equal win-r4's final (`stdshader_dx9` 73.1596% B, `vphysics` 99.0211%, `materialsystem` 96.0799%, `studiorender` 97.5584%, `shaderapidx9` 98.9585%), 0 lost. The win-r1 DLLs and the 35 SDK tool PEs equal win-r1's final.
- **Integration mistakes found by the per-function comparison and fixed (all MSVC-only, no-ops for GCC):** four Linux-owner landings that cost Windows exact functions, and one merge-resolution problem that cost the Windows server 15 (details in "Losses and fixes"). **Final: 0 lost exact in every module except one matcher artifact (`ParseKeyvalue`, 556 B, code bytes identical).**
- Gains where one lane's fixes benefit another's module: `server.dll` +417 exact vs win-r5's final JSON (206 of them in the 57 `SERVER_USES_VGUI` TUs win-r5's set did not contain, e.g. `Panel.obj` +110, `TextImage.obj` +18, `BuildGroup.obj` +13; 211 in the shared TU set: `bms_player.obj` +18, `bm_mp_gamerules.obj` +16, `KeyValues.obj` +15, `misc_xen_shield.obj` +9, `bms_weapon_base.obj` +7, `bm_mp_teamplay_gamerules.obj` +6, ...: win-r2's timer/tier1 landings and the owners' later Crowbar fixes reaching win-r5's NPC/weapon TUs), `client.dll` +4, `dedicated.dll` +1 (`CPackedStore::CPackedStore`, 2,168 B, from the `packedstore.cpp` fix).
- All Windows processes stopped: `wineserver -k` ran after every link and for each prefix at the end; no Docker was used for Windows.

### Core-16 per module (int9 vs win-r2's final JSONs)

| module | int9 found fns / total (% B) | lane found fns / total (% B) | exact (lane → int9) | strict (lane → int9) | exact gained / lost | found gained / lost | lane baseline |
|---|---|---|---|---|---|---|---|
| `engine` | 16587 / 16780 (95.5447%) | 16587 / 16780 (95.5447%) | 16169 → 16169 | 16150 → 16150 | +0 / -0 | +0 / -0 | win-r2 |
| `gameui` | 6495 / 6591 (99.0889%) | 6495 / 6591 (99.0889%) | 6087 → 6087 | 6068 → 6068 | +0 / -0 | +0 / -0 | win-r2 |
| `vgui2` | 1136 / 1137 (99.9951%) | 1136 / 1137 (99.9951%) | 1124 → 1124 | 1123 → 1123 | +0 / -0 | +0 / -0 | win-r2 |
| `vguimatsurface` | 3397 / 3398 (99.9988%) | 3397 / 3398 (99.9988%) | 3358 → 3358 | 3355 → 3355 | +0 / -0 | +0 / -0 | win-r2 |
| `serverbrowser` | 3719 / 3719 (100.0000%) | 3719 / 3719 (100.0000%) | 3693 → 3693 | 3693 → 3693 | +0 / -0 | +0 / -0 | win-r2 |
| `launcher` | 377 / 377 (100.0000%) | 377 / 377 (100.0000%) | 375 → 375 | 375 → 375 | +0 / -0 | +0 / -0 | win-r2 |
| `launcher_main` | 7 / 7 (100.0000%) | 7 / 7 (100.0000%) | 6 → 6 | 6 → 6 | +0 / -0 | +0 / -0 | win-r2 |
| `unitlib` | 32 / 34 (99.5367%) | 32 / 34 (99.5367%) | 31 → 31 | 31 → 31 | +0 / -0 | +0 / -0 | win-r2 |
| `shaderapiempty` | 621 / 621 (100.0000%) | 621 / 621 (100.0000%) | 621 → 621 | 621 → 621 | +0 / -0 | +0 / -0 | win-r2 |
| `soundemittersystem` | 323 / 323 (100.0000%) | 323 / 323 (100.0000%) | 320 → 320 | 320 → 320 | +0 / -0 | +0 / -0 | win-r2 |
| `stdshader_dbg` | 384 / 384 (100.0000%) | 384 / 384 (100.0000%) | 274 → 274 | 274 → 274 | +0 / -0 | +0 / -0 | win-r2 |
| `scenefilecache` | 186 / 186 (100.0000%) | 186 / 186 (100.0000%) | 175 → 175 | 175 → 175 | +0 / -0 | +0 / -0 | win-r2 |
| `replay` | 1502 / 1502 (100.0000%) | 1502 / 1502 (100.0000%) | 1462 → 1462 | 1461 → 1461 | +0 / -0 | +0 / -0 | win-r2 |
| `dedicated` | 4118 / 4119 (99.9830%) | 4117 / 4119 (99.6060%) | 4054 → 4055 | 4054 → 4055 | +1 / -0 | +1 / -0 | win-r2 |
| `client_bms` | 25295 / 25476 (95.2133%) | 24942 / 25432 (90.6119%) | 20776 → 20863 | 20693 → 20775 | +83 / -0 | +359 / -5 | win-r2 |
| `server_bms` | 38007 / 38326 (95.3693%) | 37697 / 38289 (92.6340%) | 26761 → 26978 | 26644 → 26858 | +218 / -3 | +326 / -15 | win-r2 |



### `client.dll` and `server.dll` against their own lanes

#### `client.dll` vs `bms-win-r3` (59eed543b) and `server.dll` vs `bms-win-r5` (1fe60c559)

| module | int9 found fns / total (% B) | lane found fns / total (% B) | exact (lane → int9) | strict (lane → int9) | exact gained / lost | found gained / lost | lane baseline |
|---|---|---|---|---|---|---|---|
| `client_bms` | 25295 / 25476 (95.2133%) | 25285 / 25475 (95.1636%) | 20859 → 20863 | 20771 → 20775 | +4 / -0 | +10 / -0 | win-r3 |
| `server_bms` | 38007 / 38326 (95.3693%) | 35144 / 35686 (93.4125%) | 26563 → 26978 | 26445 → 26858 | +417 / -1 | +2871 / -4 | win-r5 |


Function sets: win-r5 measured 35,686 functions in 789 TUs; the win-r2/builder set has 38,326 functions in 846 TUs (57 more TUs: `vgui_controls`, NavUI, `vgui_gamedll_int`, ... from `SERVER_USES_VGUI`, see lane-win-r2.md). Reported both ways above.

### Render, physics and the remaining win-r1/win-r4 DLLs

#### Render / physics DLLs vs `bms-win-r4` (r5-final)

| module | int9 found fns / total (% B) | lane found fns / total (% B) | exact (lane → int9) | strict (lane → int9) | exact gained / lost | found gained / lost | lane baseline |
|---|---|---|---|---|---|---|---|
| `stdshader_dx9` | 7461 / 7484 (73.1596%) | 7461 / 7484 (73.1497%) | 2749 → 2749 | 2749 → 2749 | +0 / -0 | +0 / -0 | win-r4 |
| `vphysics` | 3171 / 3179 (99.0211%) | 3171 / 3179 (99.0211%) | 3089 → 3089 | 3089 → 3089 | +0 / -0 | +0 / -0 | win-r4 |
| `materialsystem` | 4491 / 4497 (96.0799%) | 4491 / 4497 (96.0799%) | 4434 → 4434 | 4434 → 4434 | +0 / -0 | +0 / -0 | win-r4 |
| `studiorender` | 1120 / 1124 (97.5584%) | 1120 / 1124 (97.5584%) | 1100 → 1100 | 1100 → 1100 | +0 / -0 | +0 / -0 | win-r4 |
| `shaderapidx9` | 1636 / 1641 (98.9585%) | 1636 / 1641 (98.9585%) | 1604 → 1604 | 1604 → 1604 | +0 / -0 | +0 / -0 | win-r4 |


#### Other `bms-win-r1` DLLs vs win-r1 final (`measure-w2e`)

| module | int9 found fns / total (% B) | lane found fns / total (% B) | exact (lane → int9) | strict (lane → int9) | exact gained / lost | found gained / lost | lane baseline |
|---|---|---|---|---|---|---|---|
| `tier0` | 867 / 867 (100.0000%) | 867 / 867 (100.0000%) | 851 → 851 | 851 → 851 | +0 / -0 | +0 / -0 | win-r1 |
| `vstdlib` | 494 / 494 (100.0000%) | 494 / 494 (100.0000%) | 481 → 481 | 481 → 481 | +0 / -0 | +0 / -0 | win-r1 |
| `datacache` | 814 / 814 (100.0000%) | 814 / 814 (100.0000%) | 668 → 668 | 668 → 668 | +0 / -0 | +0 / -0 | win-r1 |
| `inputsystem` | 241 / 242 (99.9744%) | 241 / 242 (99.9744%) | 237 → 237 | 237 → 237 | +0 / -0 | +0 / -0 | win-r1 |
| `filesystem_stdio` | 1409 / 1410 (99.9968%) | 1409 / 1410 (99.9968%) | 1355 → 1355 | 1355 → 1355 | +0 / -0 | +0 / -0 | win-r1 |


### 35 SDK tool PEs vs win-r1 (`win/build.py` set)

| module | int9 found fns / total (% B) | lane found fns / total (% B) | exact (lane → int9) | strict (lane → int9) | exact gained / lost | found gained / lost | lane baseline |
|---|---|---|---|---|---|---|---|
| `vrad_dll` | 2612 / 2918 (92.0969%) | 2612 / 2918 (92.0969%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `vvis_dll` | 1471 / 1674 (99.1015%) | 1471 / 1674 (99.1015%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `bsppack` | 728 / 852 (95.7131%) | 728 / 852 (95.7131%) | 610 → 610 | 610 → 610 | +0 / -0 | +0 / -0 | win-r1 |
| `vtex_dll` | 606 / 647 (99.7398%) | 606 / 647 (99.7398%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `mdllib` | 110 / 124 (65.0946%) | 110 / 124 (65.0946%) | 18 → 18 | 18 → 18 | +0 / -0 | +0 / -0 | win-r1 |
| `vpk` | 689 / 806 (75.9588%) | 698 / 815 (76.0230%) | 330 → 330 | 330 → 330 | +0 / -0 | +0 / -9 | win-r1 |
| `bspzip` | 748 / 871 (95.7152%) | 748 / 871 (95.7152%) | 291 → 291 | 291 → 291 | +0 / -0 | +0 / -0 | win-r1 |
| `captioncompiler` | 358 / 390 (99.5764%) | 357 / 390 (98.2096%) | 238 → 238 | 238 → 238 | +0 / -0 | +1 / -0 | win-r1 |
| `unicode` | 29 / 35 (94.0319%) | 29 / 35 (94.0319%) | 27 → 27 | 27 → 27 | +0 / -0 | +0 / -0 | win-r1 |
| `vbsp` | 2030 / 2229 (96.9976%) | 2030 / 2229 (96.9976%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `studiomdl` | 7194 / 8104 (99.0328%) | 7193 / 8104 (98.9766%) | 0 → 0 | 0 → 0 | +0 / -0 | +1 / -0 | win-r1 |
| `vbspinfo` | 612 / 733 (98.8080%) | 612 / 733 (98.8080%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `vtf2tga` | 341 / 349 (99.8656%) | 341 / 349 (99.8656%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `height2normal` | 218 / 220 (99.9272%) | 218 / 220 (99.9272%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `height2ssbump` | 248 / 251 (99.1441%) | 248 / 251 (99.1441%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `normal2ssbump` | 213 / 215 (99.9253%) | 213 / 215 (99.9253%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `mksheet` | 264 / 268 (99.9057%) | 264 / 268 (99.9057%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `splitskybox` | 204 / 222 (99.5162%) | 204 / 222 (99.5162%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `motionmapper` | 328 / 352 (99.7094%) | 328 / 352 (99.7094%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `vrad_launcher` | 24 / 25 (98.7410%) | 24 / 25 (98.7410%) | 13 → 13 | 13 → 13 | +0 / -0 | +0 / -0 | win-r1 |
| `vvis_launcher` | 38 / 38 (100.0000%) | 38 / 38 (100.0000%) | 36 → 36 | 36 → 36 | +0 / -0 | +0 / -0 | win-r1 |
| `vtex_launcher` | 36 / 37 (98.7839%) | 36 / 37 (98.7839%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `pfm2tgas` | 72 / 74 (99.5407%) | 72 / 74 (99.5407%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `dmxconvert` | 2428 / 2658 (99.2511%) | 2426 / 2658 (98.9724%) | 0 → 0 | 0 → 0 | +0 / -0 | +2 / -0 | win-r1 |
| `glview` | 258 / 277 (99.6241%) | 258 / 277 (99.6241%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `vaudio_speex` | 33 / 45 (55.5459%) | 33 / 45 (55.5459%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `shadercompile_dll` | 1294 / 1433 (96.2699%) | 1294 / 1433 (96.2699%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `texturecompile_dll` | 893 / 981 (99.2180%) | 893 / 981 (99.2180%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `shadercompile_launcher` | 24 / 25 (98.7536%) | 24 / 25 (98.7536%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `video_services` | 72 / 162 (31.5098%) | 72 / 162 (31.5098%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `AdminServer` | 3100 / 3424 (99.4208%) | 3100 / 3424 (99.4208%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `sourcevr` | 162 / 203 (96.2521%) | 162 / 203 (96.2521%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |
| `elementviewer` | 11277 / 12767 (94.4712%) | 11272 / 12768 (94.3308%) | 0 → 0 | 0 → 0 | +0 / -0 | +5 / -0 | win-r1 |
| `hlmv` | 1064 / 1137 (96.7899%) | 1063 / 1137 (96.5107%) | 0 → 0 | 0 → 0 | +0 / -0 | +1 / -0 | win-r1 |
| `mysql_wrapper` | 65 / 68 (98.7495%) | 65 / 68 (98.7495%) | 0 → 0 | 0 → 0 | +0 / -0 | +0 / -0 | win-r1 |

`vpk`: 9 found COMDAT copies (`CUtlMemory<...>::IsIdxValid`, 27 B each, in `packtest.obj`) are no longer emitted separately; no exact function changed. Gains in `captioncompiler`, `studiomdl`, `dmxconvert`, `elementviewer`, `hlmv` are one `CPackedStore` or `CUtlVector` instance each that now matches. `hammer_dll`, `FileSystemOpenDialog`, `QC_Eyes` (MFC) and `hlfaceposer`, `dmxedit`, `soundsystem` (missing third-party libs) still do not build, as in win-r1.

### The 13 PEs win-r2 reported at 100%

| PE | found fns / total (% B) | exact / strict | `.text` size ours = retail | file bytes ours / retail |
|---|---|---|---|---|
| `bms.exe` | 7 / 7 (100.0000%) | 6 / 6 | yes (53884 / 53884 B) | 116736 / 510568 |
| `unitlib.dll` | 32 / 34 (99.5367%) | 31 / 31 | yes (45756 / 45756 B) | 78336 / 78336 |
| `shaderapiempty.dll` | 621 / 621 (100.0000%) | 621 / 621 | yes (62922 / 62922 B) | 102400 / 102400 |
| `launcher.dll` | 377 / 377 (100.0000%) | 375 / 375 | no (137607 / 137591 B) | 190976 / 201320 |
| `soundemittersystem.dll` | 323 / 323 (100.0000%) | 320 / 320 | yes (116218 / 116218 B) | 166400 / 176744 |
| `stdshader_dbg.dll` | 384 / 384 (100.0000%) | 274 / 274 | no (100650 / 100634 B) | 176128 / 185960 |
| `scenefilecache.dll` | 186 / 186 (100.0000%) | 175 / 175 | yes (93626 / 93626 B) | 144896 / 155240 |
| `replay.dll` | 1502 / 1502 (100.0000%) | 1462 / 1461 | no (1133226 / 1133274 B) | 1843712 / 1844224 |
| `vgui2.dll` | 1136 / 1137 (99.9951%) | 1124 / 1123 | no (267386 / 267402 B) | 373760 / 384104 |
| `ServerBrowser.dll` | 3719 / 3719 (100.0000%) | 3693 / 3693 | no (670376 / 670472 B) | 963072 / 973416 |
| `vguimatsurface.dll` | 3397 / 3398 (99.9988%) | 3358 / 3355 | no (832650 / 852040 B) | 1338880 / 1371752 |
| `vvis.exe` | 38 / 38 (100.0000%) | 36 / 36 | yes (55472 / 55472 B) | 83968 / 86016 |
| `vtex.exe` | 36 / 37 (98.7839%) | 0 / 0 | yes (55344 / 55344 B) | 83968 / 86016 |

`.text` section sizes are equal in 7 of 13; file sizes differ by the retail Authenticode/overlay data. `unitlib.dll` differs in 33 bytes of 78,336, `shaderapiempty.dll` in 4,043 bytes of 102,400, as in win-r2's whole-file measurements; `vtex.exe` shows 36 / 37 found here and in win-r1's final, while win-r2's 37 / 37 used an older `utlbuffer.obj` (dated Nov 20 15:23, before later tier1 landings).

### Losses and fixes (per-function comparison, first measurement -> final)

First full measurement of the merged tree (before any fix) lost exact functions in three groups; each was investigated against both lanes' sources and fixed so that GCC output is unchanged:

| # | where | cause | fix (commit in `bms-int-9`) | result |
|---|---|---|---|---|
| 1 | `server.dll`: `CBaseEntity::FireBullets` (4,099 B), `CBaseCombatWeapon::ItemPostFrame` (1,246 B), `WeaponSound` (560 B), `CBasePlayer::PlayStepSound` (672 B), `CBeam::BeamDamage` (433 B), `CCollisionProperty::ComputeSurroundingBox` (380 B), `CBaseEntity::AddEntityToGroundList` (305 B), `PhysicsMarkEntitiesAsTouching*` (328 B) | `bms-server-r2` (owner) and `bms-client-r2` landed the same win-r3 patches in different textual forms in six `game/shared` files; the hunk-by-hunk merge made hybrids, and taking win-r3's file for the server lost the server-r2 forms the Windows server was matched with | `0aa2f9a17`: `#ifdef CLIENT_DLL <win-r3/client-r2 text> #else <server-r2 text> #endif` after the `cbase.h` include (`#line` per half) in `basecombatweapon_shared`, `baseentity_shared`, `baseplayer_shared`, `beam_shared`, `collisionproperty`, `physics_main_shared` | 15 functions back, client unchanged |
| 2 | `server.dll`: `CBMS_FuncTrackTrain::OnControls` (137 B) | the two "exact" Linux forms (cb-world-r2's win-r2 batch31 text vs cb-weapons3's) compile identically on GCC but only the first is exact on MSVC | `974e2afd8`: MSVC takes cb-world-r2's form, GCC keeps cb-weapons3's | back |
| 3 | `filesystem_stdio.dll` / `vpk.exe`: `CPackedStore::CPackedStore` (2,168 B) | win-r2's tier1 landing (`af54fad94`, signed `CUtlMemory` index) flips one SIB operand in an inlined `strcpy` loop; win-r1's final DLL predated it | `229a17e03`: `packedstore.cpp` opts back into the unsigned index (`UTLMEMORY_UNSIGNED_INDEX`, MSVC only) | back (+1 `dedicated.dll`) |
| 4 | `vphysics.dll`: `hk_Hinge_Constraint::setup_and_step_constraint` (2,514 B) | render-r2's landing (`0da154d3c`) removed the empty `~hk_Matrix3`/`~hk_Rotation` for GCC; win-r4's hinge object had been built a minute before that merge | `229a17e03` + `b617a6255`: the destructors come back under `_MSC_VER` for `hinge_constraint.cpp` only (`ragdoll_constraint.cpp`, 2,659 B, is exact without them) | back, equals win-r4 final |

Two sources of apparent loss are not code changes:

- **`ParseKeyvalue` (`saverestore_gamedll.obj`, 556 B)**: the 0x1e4 code bytes and the 12-entry jump table are identical to retail; the winmatch decoder walks the bytes after the table as instructions and, depending on the absolute table addresses, flags a `rel` field at offset 532 for ours but not for retail. `saverestore_gamedll.cpp` is byte-identical in win-r2, win-r5 and int9. Counted as 1 lost exact vs win-r5, listed as an artifact.
- **MSVC anonymous-namespace / lambda hash names** (`?A0x401ddd0a` -> `?A0xc378ce29`, `<lambda_...>`) change with the build and break name pairing; `compare_win.py` normalises `?A0x<hash>` and treats an exact COMDAT copy that moved to another TU as kept (`Q_UnicodeConvertT`, `CHandle::operator->`).

### Other facts for the next integration

- `bms-win-r4`'s `win-r4-bms-render-gb-r5.patch` and `...studiorender-r5.patch` landed upstream (the first with its `gbprop` hunks under `#ifdef _MSC_VER`) and were deleted; every Windows `OVERLAYS` list is empty and `build9.py` has none.
- Windows lane "final" objects can be stale: the builders have no dependency tracking, so win-r1's `filesystem_stdio` (13:16) and win-r4's `hinge_constraint.obj` (06:13) were older than later landings. All int9 numbers come from a clean rebuild of every module from the merged tree (streams FA..FD under `windows/int9-out/`, objects, DLLs, PDBs and measurement JSONs for every module are kept there).
- Reproduce: create a wine prefix with `drive_c/Jenkins/workspace/bms_win32/src` linked to the worktree, then `BMS_INT9_PREFIX=... BMS_INT9_OUT=... python3 devtools/bytematch/bms/win9/build9.py [--r1] MODULE...` and `measure9.py [--r1] MODULE...`; `--r1` selects win/build.py's builder (win-r1/win-r4 module set), the default is build2's (win-r2/r3/r5). `win9/compare_win.py OLD.json NEW.json`, `win9/core16.py` (aggregate) and `win9/gen_windows_tables.py` produced the tables.
- `dedicated.dll`'s `sys_linux.cpp` fails to compile on Windows exactly as in win-r2 (the link proceeds); elementviewer's `sfmobjects` TUs fail as in win-r1.
