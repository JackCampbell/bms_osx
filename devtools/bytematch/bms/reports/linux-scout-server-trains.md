# Scout game server train and navigation offsets

Five [GCC 4.8 inlining changes](../linux/tu_flags.mk) removed 569,250 differing code bytes and 28,861 differing file bytes from the [activity control](linux-scout-server-activity.md). The private server still has 16 more code bytes than retail. Its SHA-256 starts with `65c4ddb36ba1`. Retail's starts with `995495486128`.

| Server link | Excess code | Differing code bytes | Differing file bytes | Aligned differences | Pairs at the same offset | Median absolute displacement |
|---|---:|---:|---:|---:|---:|---:|
| Control at `70d86e810` | 416 | 8,919,925 | 13,549,412 | 827,154 | 3,886 | 1,144 |
| Five objects rebuilt | 16 | 8,350,675 | 13,520,551 | 782,421 | 5,842 | 1,136 |

The aligned count includes address bytes and unequal tails. All 3,886 previously aligned starts stayed in place. Of the 1,960 pairs that were 400 bytes late, 1,953 now start at their retail offsets and cover 571,985 bytes. The other seven precede the first change. All 1,575 pairs that were 2,032 bytes early still have that displacement.

## The late run

In the control, `GetPassengerExitPoint` starts 496 bytes early at retail `0xb5cde0`. The extra code in this function, `SoundState_Update` and `ParseNPCPassengerSeat` adds 832, 48 and 16 bytes respectively after alignment. The next start at `0xb60d90` is 400 bytes late. Those three functions still differ. The five changes below correct earlier inlining decisions that together offset the vehicle excess.

| Object | What changed | Change in code bytes after alignment |
|---|---|---:|
| ai_behavior_actbusy.o | `SelectScheduleWhileNotBusy` inlines `FindActBusyHintNode` and one more `IsCombatActBusy` call. | +240 |
| func_tank.o | `CFuncTankCombineCannon::Precache` calls the base implementation. | -144 |
| nav_area.o | `SplitEdit` and `SpliceEdit` each inline another `GetZ` call. | +128 |
| nav_generate.o | `CreateNavAreasFromNodes` calls `MarkStairAreas`. | -48 |
| trains.o | `CFuncTrackChange::GoUp` and `GoDown` call `RotMove`. `CFuncTrackTrain::Use` calls `SetDirForward`. | -576 |

Seven of the eight functions that changed size now match strictly. `Use` shrank from 524 to 386 bytes. Retail has 378. The local neutral-speed branch still stores zero separately where retail jumps to an existing store. The settings reproduce specific compiler decisions. The original compiler parameters remain unknown.

At `large-unit-insns=14502` with 28 percent growth, `Precache` matched but `CMortarShell::Create` lost its match. At 14496 both matched. In nav_area, 19392 lost `ConnectTo` and `Disconnect`, and 19400 enlarged `ShouldHitEntity`. At 19397 only the two intended functions changed. A tighter train limit of 9898 lost three exact matches. I excluded the vehicle alignment trials because they lost four.

Between retail `0x8e26b0` and `0xb60d90`, raw differences within paired bodies rose by 93 bytes while aligned differences fell by 13,659. In the following interval up to `0xbf2b10`, raw differences within pairs fell from 557,031 to 12,555. The last 259 pairs previously 416 bytes late now start 16 bytes late.

## The early run

The 588,475 retail bytes at displacement -2,032 span several runs. The first starts at `0x43c450`. The deficit had already reached 880 bytes before `PhysicsSimulate`, which adds another 336 bytes of shortfall after alignment. The control calls `CVProfile::EnterScope` once more than retail there. By `CTakeDamageInfo::Init` at `0x3d4370` the gap is 1,312 bytes. The damage methods increase it to 2,160 bytes by `0x3d7410`.

I tested the existing `ClampVectorLength` implementation of `SetDamageForce` in a private copy of the damage header. It grew the default constructor from 467 to 548 bytes against retail's 564. It also expanded `GuessDamageForce` from an exact 161 bytes to 811. I dropped that trial.

The gap narrows to 1,984 bytes by `0x3fa230`, after the character file methods, which appear in a different order. The next two changes are in `CAI_BaseNPC`. `InputSetHealth` adds 16 bytes of shortfall and `DrawDebugGeometryOverlays` adds 32. Fixing only the early deficit would move the already aligned starts around `0x827a00` unless a later correction cancels it.

## Verification

The [named comparison](../linux/fnmatch_named.py) found 31,313 exact names covering 9,453,550 bytes. Search hits rose from 31,323 to 31,330. No exact name or hit disappeared. The retail survey leaves 64 of the seven new matches' 190 reference fields undecided. The debug companion and retail dedicated server resolved all of them. All three checks passed for these seven functions, including 34 literals. The full game comparison reported zero target or literal warnings.

The [linked comparison](../linux/linked_gaps.py) kept the same 31,526 named pairs and four shape candidates. All 8,043 identical bodies stayed identical. The 17-byte `CDmxElement::LockForChanges` fragment at `0x1fd818` also matched byte for byte. All 818 startup offsets still agree. I rechecked the addresses and sizes of all 12 [aliases](../maps/server.lnx.extra.map) and decoded the 110 previously warned branches in both game binaries. They still reach the expected addresses.

The control and new debug files have the same 31,883 sized function starts by name and input section. For equal-size bodies, 117,724 direct branches and 19,731 PLT branches kept their destinations. All 632 changed candidate code pointers led to paired starts. Nine unchanged candidates lacked paired starts. No other bytes changed outside candidate fields. This check cannot verify every data reference.

## Reproduction

Use the [private link procedure](linux-scout-server-activity.md#reproduction) with the retained 787-object link at `70d86e810`, the same archives and depot 362892, build 26713286. Use the current survey and supplemental map throughout. I left the control and maps read-only. Each job ran in the shared slot with one compiler or linker at a time and Docker `--cpus=0.65`.

1. Check the control hash prefix `9ac6449a0306`, debug link and code in the companion. Recompile the five objects with the logged release arguments and `-fdump-ipa-inline-details` for the control. Only `.debug_line` and `.rel.debug_line` differed from the retained objects.
2. Recompile the same sources with the new per-object flags. I checked the flags against the generated makefile's dry run. Replace only those five object paths in the link, keep the order and write all outputs to private storage. Run gendbg and strip. Compare the raw files, the debug link and all initializer offsets within `.text`.
3. Run the linked comparison and join on retail start. Compare names, pairing methods, identical bodies and signed displacements. Run the named comparison on the 787 selected objects with `--linked` pointing at the new debug companion. Compare exact names and search hits by symbol, size and retail address.

All 26 Linux comparison tests passed. I ran no full build or game. The [full ledger](linux-raw.tsv) still describes the earlier run.
