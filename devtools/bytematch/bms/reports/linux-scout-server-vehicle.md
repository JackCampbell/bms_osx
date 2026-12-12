# Scout game server scripted sequence and vehicle offsets

All 1,164 paired starts from retail `0xadb8e0` through `0xb24300` now have their retail offsets. The [physics control](linux-scout-server-physics.md) put them 624 bytes early. The 388 starts beginning at `0xaaed50` were 288 bytes early and now align too.

| Link | Differing code bytes | Differing file bytes | Aligned differences | Starts at the same offset | Median absolute displacement |
|---|---:|---:|---:|---:|---:|
| Control at `d904d6791` | 7,634,683 | 13,512,224 | 769,667 | 8,248 | 624 |
| Six objects rebuilt | 6,785,077 | 13,504,274 | 743,013 | 11,449 | 368 |

Both private links and retail have 10,542,824 bytes of code. Relative to the start of each code section, 861,560 differing bytes became equal and 11,954 equal bytes began to differ. The net improvement is 849,606 bytes. At absolute file offsets, 173,688 bytes became equal and 165,738 began to differ. Retail code begins 80 bytes later in the file.

## Where the offsets changed

| Retail start | Function | Control size | New size | Retail size | Change after alignment |
|---|---|---:|---:|---:|---:|
| `0xa42020` | `CreateServerRagdollSubmodel` | 803 | 819 | 813 | +16 |
| `0xa42350` | `CreateServerRagdoll` | 5,102 | 5,110 | 5,110 | +16 |
| `0xa44630` | `CreateServerRagdollAttached` | 700 | 706 | 708 | +16 |
| `0xa48930` | `CPhysImpact::InputImpact` | 2,501 | 2,599 | 2,599 | +96 |
| `0xaa7ea0` | `BreakModelCreateSingle` | 1,883 | 2,026 | 2,033 | +144 |
| `0xad5d20` | `CAI_ScriptedSequence` constructor | absent | 334 | 334 | +336 |
| `0xb3f8a0` | `CTriggerHurt::HurtEntity` | 1,664 | 1,748 | 1,753 | +96 |
| `0xb59a90` | `PlaySound` fragment | absent | 128 | 128 | +128 |
| `0xb5c810` | `CheckCrash` fragment | 665 | 711 | 711 | +48 |
| `0xb5cde0` | `GetPassengerExitPoint` | 2,453 | 1,621 | 1,621 | -832 |
| `0xb5ff30` | `SoundState_Update` | 1,500 | 1,445 | 1,445 | -48 |
| `0xb60bc0` | `ParseNPCPassengerSeat` | 470 | 462 | 462 | -16 |

The [ragdoll functions](../../../../game/server/physics_prop_ragdoll.cpp) assign the clamped vector to a local variable on both paths. They keep the validity check, the length test, the normalization and the random limit. The two calls that clear a damage force in [physobj](../../../../game/server/physobj.cpp) and [triggers](../../../../game/server/triggers.cpp) now pass `vec3_origin` directly to the existing clamp. The ordinary Linux setter makes a local copy first. The five bodies still differ from retail.

The control placed `CPhysicsPropRespawnable::InputRespawn` 94,688 bytes early. Declaring the definition inline puts its 352 bytes between `CPhysSphere::CreateVPhysics` and `CDynamicProp_PlayerTouch::OnBreak`. In [props](../../../../game/server/props.cpp), GCC now inlines `CopyFadeFrom` in the prop creation path. Its inlining report ends at 30,161 units. The second reciprocal square root in `HandleInteractionStick` stays out of line. A branch hint made that function match but lost the existing match for `PropBreakablePrecacheAll`. I left the hint out.

The ragdoll, impact and prop size changes add 288 bytes. The other 336 bytes before `0xadb8e0` come from the missing [scripted sequence constructor](../../../../game/server/scripted.cpp). Moving its definition out of the class emits the retail body before `StartThink`. The default build keeps the constructor inline. The trigger change brings the total to 720 bytes before the vehicle code.

The [vehicle flags](../linux/tu_flags.mk) limit growth within a function. GCC 4.8 leaves both `AllocTempVector` calls and the last `UTIL_TraceHull` call in `GetPassengerExitPoint`. It also leaves a call to the `PlaySound` fragment in the sound state update. With only those limits the crash fragment stayed at 665 bytes. The separate limit on growth across the file stops inlining at 12,857 units and retains one more call in the crash fragment. Together the vehicle changes remove 720 bytes. These settings reproduce specific compiler decisions. The original compiler options remain unknown.

## Gains and losses

| Retail interval | Paired starts | Retail body bytes | Old aligned differences | New aligned differences |
|---|---:|---:|---:|---:|
| From `0xaaed50` to before `0xad1160` | 388 | 137,296 | 5,252 | 2,598 |
| `0xadb8e0` through `0xb24300` | 1,164 | 284,635 | 16,652 | 10,929 |
| From `0xb60d90` onward | 2,303 | 680,456 | 13,145 | 13,014 |

Of the original pairs, 3,200 gained their retail offsets, covering 880,705 retail bytes. Two lost them. `CreateServerRagdoll` now starts 16 bytes late because the submodel function crossed the next alignment boundary. The `CTriggerCDAudio` destructor at `0xb44ad0` starts 240 bytes late. All three new pairs align. Every signed displacement from `0xb60d90` onward stayed the same, including 2,291 aligned starts.

Overall, 3,825 starts moved closer to retail and 144 moved farther away. Of the latter, 70 went from 192 to 336 bytes late and 45 went from 288 to 432 bytes late. The separate group of 1,575 starts that were 2,032 bytes early stayed there.

Aligned differences fell by 27,475 bytes across 3,745 original pairs and rose by 779 across 382. The three new pairs account for 42 more differences. The largest improvement was in `GetPassengerExitPoint`, from 2,028 to 29. The largest increase was in `CreateServerRagdollSubmodel`, from 534 to 551.

## Verification

The named comparison kept every exact name and search hit. The five new exact names are the scripted sequence constructor, the `PlaySound` fragment, `GetPassengerExitPoint`, `SoundState_Update` and `ParseNPCPassengerSeat`. The total rose from 31,322 to 31,327, covering 9,465,981 bytes. Search hits rose from 31,339 to 31,346. The other two hits are the constructor's C2 alias and the `CheckCrash` fragment.

The survey names the crash fragment `.part.47` and GCC emits `.part.43`. The linked comparison paired it by shape at `0xb5c810`. Its 711 bytes passed the strict comparison at that address. Across the six bodies, the game survey leaves 29 of 67 reference fields unresolved. The retail dedicated server and the new debug companion resolve all 67. The checks passed for both, including 25 literals.

All 31,532 previous pairs retained their names and pairing methods. The two new name pairs and one new shape pair bring the totals to 31,530 and five. All 8,052 byte-identical pairs stayed identical. All 818 initializer offsets match retail, and the initializer names agree with the dedicated server. Dependencies and PLT entries stayed the same.

After pairing `InputRespawn` across sections, the input section check accounted for all 31,885 original sized starts and two additions. In equal-size bodies, 117,732 direct branches and 19,703 PLT branches kept their destinations. All 307 changed candidate code pointers led to corresponding starts. Nine unpaired candidates kept the value `0xb72f74`. No bytes changed outside candidate address fields in equal-size bodies. This check cannot verify every data reference.

Game objects had zero target and literal warnings. I rechecked all 12 [aliases](../maps/server.lnx.extra.map) and 110 branches. Separately, the unchanged particle archive still has three destructor alias warnings, two for `CSheet` and one for `CMaterialReference`. Their destinations agree across both private links and both retail servers.

## Reproduction

Use the [private link procedure](linux-scout-server-physics.md#reproduction) for depot 362892, build 26713286. The SHA-256 prefixes are `68334e46daee` for the control, `cda8f1778e4c` for this link and `995495486128` for retail.

1. Check the generated makefile with `make -n`. Compile only `physics_prop_ragdoll.cpp`, `physobj.cpp`, `props.cpp`, `scripted.cpp`, `triggers.cpp` and `vehicle_baseserver.cpp` with the Scout GCC 4.8 release flags. The [makefile fragment](../linux/tu_flags.mk) defines `BMS_SCOUT_GAME_SERVER` across the PIC game server so that the shared declarations agree. Use `-fdump-ipa-inline-details` to inspect the inlining decisions.
2. Substitute the six objects in the control link. Keep the other 781 objects in place and mount the rebuilt particle archive read-only at `/workspace/src/lib/public/linux32/particles.a`. Generate the debug companion, strip the private server and verify the debug link and code sections.
3. Run [linked_gaps.py](../linux/linked_gaps.py) and [fnmatch_named.py](../linux/fnmatch_named.py) with the unchanged game survey and supplemental map. Pass the new debug companion to `--linked`. Compare pairs by retail start and compare exact names and search hits by symbol, size and retail start.

All 28 Linux tests passed, including the [flag tests](../linux/test_server_order.py). Each substantial Linux job ran in the shared slot with one compiler or linker at a time. Docker used `--cpus=0.65`. I ran no full build or game and left the full ledgers unchanged.

## Why the file offsets differ

Retail and both private links place `.rel.dyn` at file offset 9,172. Retail has 259,048 eight-byte entries. The rebuild has 259,039. This difference of 72 bytes becomes 80 after alignment before `.plt`. The code starts at 2,086,416 in retail and 2,086,336 in both builds. Comparing the same absolute file positions across retail's code range shows only 4,198 fewer differing bytes.

I grouped the type 8 relative relocations by the section containing the pointer and the section containing its target. The rebuilt `.data` has 99 fewer pointers into `.rodata`, and `.data.rel.ro` has 90 more. The latter also has one fewer pointer to code. The global offset table has one extra relative relocation overall.

For a closer comparison, read each pointer into `.rodata` from `.data` and `.data.rel.ro` and count the null-terminated strings across both source sections. Retail has 11 extra occurrences and the rebuild has two. Retail has five extra labels near `0xe7e118`, a `_multiplayer` string at `0xe7e218`, a third `muzzle` pointer and four extra model paths at `0xfa4fc4`. The rebuild has `SinglePlayer` and `MultiPlayer` in the table at `0xe7e0ec`. The link map assigns that table to `bm_params_manager.o`. The counts identify possible sources of the displacement. They do not establish which declarations should change.
