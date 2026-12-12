# Scout game server activity registration and inlining

Four [object-specific GCC settings](../linux/tu_flags.mk) remove 705,494 differing code bytes and 35,498 differing file bytes from the [ally manager control](linux-scout-server-offsets.md). The final server still has 416 extra code bytes. Its SHA-256 starts with `9ac6449a0306` and differs from retail.

## Private links

Each row includes the changes above it. All links use the original maps and the same 787 objects in the same order, with only the indicated recompilations. The file and code counts include unequal tails. The aligned count compares bodies at paired starts and includes address bytes.

| Link | Excess code | Differing code bytes | Differing file bytes | Aligned differences | Pairs at the same offset |
|---|---:|---:|---:|---:|---:|
| Control | 1,376 | 9,625,419 | 13,584,910 | 924,446 | 1,295 |
| Shared activities | 1,568 | 9,539,356 | 13,597,458 | 883,521 | 1,588 |
| With GetOwner calls | 1,072 | 9,365,451 | 13,580,533 | 872,355 | 2,271 |
| With physics and NPC activities | 416 | 8,919,925 | 13,549,412 | 827,154 | 3,886 |

All 818 initializer offsets still agree with retail. The first displaced pair is now `CBaseCombatWeapon::GetViewModel` at retail `0x294640`, 144 bytes late within `.text`. All 2,247 pairs previously 960 bytes late now start at their retail offsets. They cover 625,100 bytes. The 1,959 pairs previously 1,360 bytes late are now 400 bytes late.

Some early starts moved farther away. In particular, 1,575 pairs went from 1,072 to 2,032 bytes early. The median absolute displacement rose from 928 to 1,144 bytes. Thirteen previously aligned starts moved. All 8,040 byte-identical pairs stayed identical and three more now match exactly. The 31,530 pairs retained the same retail starts, names and pairing methods.

## Inlining

The settings apply only to the PIC game server. They reproduce the observed call sites. The binaries do not tell us which compiler parameters the original build used.

* In [activitylist.cpp](../../../../game/shared/activitylist.cpp), GCC now inlines the registration of `ACT_RUN_STEALTH` and calls the helper for `ACT_IDLE_AIM_RELAXED`. The function at retail `0x27bd30` grows from 58,848 to 59,032 bytes. The next aligned start at `0x28a3d0` moves forward 192 bytes.
* In [basecombatweapon_shared.cpp](../../../../game/shared/basecombatweapon_shared.cpp), eight methods now call `GetOwner` where GCC had inlined it. They are `HasAmmo`, `MakeTracer`, `InputHideWeapon`, `HideThink`, `FinishReload`, `ReloadOrSwitchWeapons`, `GetViewModelSequenceDuration` and `DefaultReload`. The smaller budget keeps `Precache` exact.
* In [physics_main_shared.cpp](../../../../game/shared/physics_main_shared.cpp), `PhysicsNotifyOtherOfUntouch` ends with a jump to the separate part of `DestroyDataObject`. It shrinks from 230 to 210 bytes, saving 16 bytes after alignment.
* In [ai_activity.cpp](../../../../game/server/ai_activity.cpp), `InitDefaultActivitySR` makes 18 more calls to `AddActivityToSR` and 18 fewer direct calls to `CStringRegistry::AddString`. It shrinks from 65,652 to 65,022 bytes, saving 640 bytes after alignment.

I excluded the headcrab trials. One recovered all three `InitCustomSchedules` bodies and `PrescheduleThink` but lost the exact `CBabyCrab::RunTask` match.

## Named matches

The compiler changes add 128,728 exact named bytes with the original maps. The aliases account for another 66,544 bytes in the same binary. All three checks had zero literal warnings.

| Binary and maps | Exact names | Exact named bytes | Search hits | Target warnings |
|---|---:|---:|---:|---:|
| Control, original maps | 31,211 | 9,248,070 | 31,312 | 84 |
| Final, original maps | 31,222 | 9,376,798 | 31,323 | 84 |
| Final, with aliases | 31,306 | 9,443,342 | 31,323 | 0 |

## Constructor and destructor aliases

The 84 target warnings from the original maps cover 110 branches to 12 addresses. At each address the game survey names one of two symbols. The object refers to the other. For example, 75 branches refer to the complete `KeyValues` constructor, but the survey names only the base constructor at `0xb7ce20`.

For each [alias](../maps/server.lnx.extra.map) I checked that both names have a single common address and size in retail `server_srv.so` and in each local debug companion. The unwind ranges in the game and dedicated binaries agree in size. All four bodies agree after [linked_gaps.signature](../linux/linked_gaps.py) separates candidate address fields. The field offsets and kinds also agree.

I decoded each warned branch in the retail game, control and final server. Adding the signed displacement to the address of the next instruction gave the expected constructor or destructor address in every case. The supplemental rows add names at existing addresses. They change neither the binary nor the comparison rules.

## Regression checks

No previous exact name or search hit disappeared. The original maps gave the same 84 warnings at the same operands and destinations. With the aliases, only those 84 entries changed to exact. The linked comparison still paired the same 31,526 named starts and four shape candidates.

All 11 compiler gains passed strict checks against the retail game, the final debug companion and retail `server_srv.so`. The game survey leaves 2,228 of their 6,462 reference fields undecided. Both symbol-bearing files resolve all of them. The matcher also checked 4,036 literals.

The control and final debug companions have the same 31,883 sized function starts by name and input section. Only the 11 functions above changed size. Among equal-size bodies, 113,708 direct branches and 19,652 PLT branches retained their destinations. All 2,026 changed candidate code pointers led to corresponding starts. Nine unchanged candidates lacked paired starts. No other bytes changed outside the candidate fields. This check cannot verify every data reference.

## Reproduction

Use the [private Scout recipe](linux-scout-server-offsets.md#recheck) at `ee277bfca`. I checked the retained ally manager link against depot 362892, build 26713286, including the debug link and the code in its companion. Its SHA-256 starts with `45cac7abf955` and retail's with `995495486128`. I kept the inputs read-only and ran each job in the shared slot, with one compiler or linker and Docker `--cpus=0.65`.

1. Save the original supplemental map with `git show ee277bfca:devtools/bytematch/bms/maps/server.lnx.extra.map`. Use this copy with the original survey for all measurements except the explicit alias check.
2. Compile the affected game server objects with the [release variables](../linux/build_in_image.sh) and the per-object flags. Replay the 787-object link in its original order with the retained Tier1 and DMX archives. Substitute only the indicated objects. Run gendbg and strip on private outputs.
3. Check the raw hashes, section sizes, debug link and initializer offsets as in the control. Run [linked_gaps.py](../linux/linked_gaps.py) with separate pair files. Join on the retail start and check every previously identical body. Sum the aligned counts, including unequal tails.
4. Run [fnmatch_named.py](../linux/fnmatch_named.py) with the 787 objects and `--linked` pointing to the final debug companion. Run it again with only the supplemental map changed. Compare the JSON by name, size and retail address. Compare the warning operands separately.

All 26 tests passed with `python3 -m unittest discover -s devtools/bytematch/bms/linux`. I ran no full build or game. The [whole-tree ledger](linux-raw.tsv) still describes the earlier run.
