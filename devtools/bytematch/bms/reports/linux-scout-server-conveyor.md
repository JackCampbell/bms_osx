# Scout game server conveyor and network offsets

Three changes to the PIC game server remove 195,982 differing code bytes and 327 differing file bytes. The private link keeps all 6,181 previously aligned starts and adds 795. The server still differs from retail.

| Link | Code bytes | Differing code bytes | Differing file bytes | Aligned differences | Starts at the same offset | Median absolute displacement |
|---|---:|---:|---:|---:|---:|---:|
| [Control at `c674ba081`](linux-scout-server-particles.md) | 10,542,824 | 8,256,439 | 13,523,393 | 786,304 | 6,181 | 1,136 |
| Three objects rebuilt | 10,542,824 | 8,060,457 | 13,523,066 | 782,873 | 6,976 | 1,136 |

All 773 starts that were 32 bytes early now align. They account for 197,527 retail bytes. Another 21 existing starts now align, including seven that were 160 bytes late. The linked comparison gained two pairs. The conveyor proxy starts at its retail offset. The handle setter still starts 368 bytes early. Both match byte for byte.

## Where the offsets change

The game server survey names a 20-byte `SendProxy_CropFlagsToConveyorFlagBitsLength` at `0x8c28b0`. The dedicated server has the same name and body at `0x8c2410`. The function masks the input integer with `0x1fff` and writes it to the output variant. The retail send table passes a null callback for `m_fFlags`. I restored the [proxy definition](../../../../game/server/func_movelinear.cpp) and kept the table unchanged. The next function starts 32 bytes later.

In [ShouldTransmit](../../../../game/server/hl2/func_tank.cpp), the first condition now calls the existing `IsPlayerManned` helper. GCC 4.8 splits off the second condition before it inlines the helper. This puts `ShouldTransmit` after the airboat override of `Activate`, where it occurs in retail. Its body grows from 191 to 198 bytes, adding 16 bytes after alignment. Using both helpers as in the Windows build also matched this body, but changed three exact functions and renumbered the exact `FuncTankPostThink` fragment. I excluded that version.

In [proto_sniper.cpp](../../../../game/server/hl2/proto_sniper.cpp), the [compiler limit](../linux/tu_flags.mk) keeps the last call to `LaserOff` in `RunTask`. With `large-unit-insns=9893`, GCC still inlined the handle setter. The body was 2,277 bytes. At 9887 the compiler emits the 27-byte `CBaseHandle::Set` fragment at the position corresponding to retail `0x91c700`. The fragment takes 32 bytes up to the next function. `RunTask` shrinks from 2,359 to the retail 2,278 bytes, saving 80 after alignment. The changes cancel at the next paired start, `0x926c80`.

## The earlier gap

The 1,575 starts that were 2,032 bytes early still have that displacement. Of those, 1,569 fall in two runs of 267 and 1,302 starts between `0x43c450` and `0x4cd450`, inclusive. The other six are scattered through later objects. The three intervening methods starting at `0x45ff00` occupy the same total space in both links. Changing their order alone cannot close the gap. The deficit was already 1,312 bytes at `0x3d4370`. The damage methods widen the gap by 848 bytes. The extra `CountCharacters` body narrows it by 176, then two NPC methods widen it by 48. I found no matching 2,032-byte reduction that preserved the exact matches and the next aligned start at `0x756d10`. I left those objects alone.

## Remaining differences

Four starts moved farther from retail. The two velocity callbacks at `0x8c3e60` and `0x8c3f00` and `BeginRestoreEntities` at `0x8cb1e0` moved another 32 bytes late. The factory at `0x905dc0` moved another 48 bytes late. From `0x926c80` onward, aligned differences rose by 11 bytes to 148,311 even though all 9,413 paired starts stayed fixed.

The code count compares bytes relative to each file's own `.text` start. The file count compares absolute positions. Retail's code begins 80 bytes later in the file. At retail's file offsets, differences in the code range fell by 1,975 bytes. Differences in `.eh_frame_hdr` and `.eh_frame` rose by 748 and 843 bytes respectively. The exception table added another 131 differences.

`FindDecoyObject` still differs. It now calls the same handle setter as retail. Aligned differences fell from 143 to 44. The eight differences outside the object's relocation mask come from reversed operands in two equality tests and a load and store in the opposite order. The instructions use distinct stack slots.

## Verification

The [named comparison](../linux/fnmatch_named.py) retained all 31,313 exact names and 31,330 search hits. The proxy, `ShouldTransmit`, the handle setter and `RunTask` bring those totals to 31,317 exact names covering 9,456,073 bytes and 31,334 search hits. The game object check reported zero target or literal warnings. The game survey leaves 17 of the four gains' 45 reference fields unresolved. Both the new debug companion and the retail dedicated server resolve all 45. The unchanged particle archive still has three separate alias warnings. I checked those branch destinations in both links and both retail servers.

The [linked comparison](../linux/linked_gaps.py) kept all 31,530 previous pairs by retail start, name and pairing method. All 8,047 byte-identical pairs stayed identical. The two new pairs and `CStringTableSaveRestoreOps::Restore` bring that count to 8,050. All 818 initializer offsets still match retail, and the initializer names agree with the dedicated server. Dependencies and PLT entries stayed the same. I rechecked the 12 aliases and 110 branches. Among equal-size bodies, the field comparison found changes outside candidate address fields only in `FindDecoyObject`. The nine unpaired pointer candidates at `0xb72f74` kept their values.

## Reproduction

Use the [private link procedure](linux-scout-server-particles.md#reproduction) with depot 362892, build 26713286. The SHA-256 prefixes are `090a2a400a20` for the control, `cbac3937cf65` for the new link and `995495486128` for retail.

1. Compile only `func_movelinear.cpp`, `hl2/func_tank.cpp` and `hl2/proto_sniper.cpp` with the Scout GCC 4.8 release arguments. Check the per-object flags against the generated makefile's dry run. Use `-fdump-ipa-inline-details` to inspect the split and inline decisions.
2. Replace only those object paths in the 787-object control link. Mount the control's rebuilt particle archive read-only at `/workspace/src/lib/public/linux32/particles.a`. Generate the debug companion and strip the private output. Check the debug link and compare the code with its companion.
3. Use the unchanged game survey and supplemental map for both comparisons. Join linked pairs on retail start. Compare exact names and search hits separately by name, size and retail address with `--linked` pointing to the new companion.

All 27 Linux tests passed. The changes apply only to the PIC game server. I changed no shared client source and ran no client build, full build or game. Each substantial job ran in the shared slot with one compiler or linker at a time and Docker `--cpus=0.65`. The full ledgers are unchanged.
