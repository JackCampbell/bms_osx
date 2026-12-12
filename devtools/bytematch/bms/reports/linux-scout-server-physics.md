# Scout game server physics and train offsets

All 283 paired starts between retail `0xa25620` and `0xa42350` now match their retail offsets. They cover 120,884 bytes. The [navigation control](linux-scout-server-navigation.md) placed them 1,344 bytes early. Two train functions now match retail and the compiler emits `OutputVPhysicsDebugInfo` in its original position in `.text`.

| Link | Differing code bytes | Differing file bytes | Aligned differences | Starts at the same offset | Median absolute displacement |
|---|---:|---:|---:|---:|---:|
| Control at `f50f9b497` | 7,786,259 | 13,520,360 | 776,246 | 7,875 | 912 |
| Three objects rebuilt | 7,634,683 | 13,512,224 | 769,667 | 8,248 | 624 |

Both private links and retail have 10,542,824 bytes of code. Comparing each file from its own `.text` start gives 151,576 fewer differing bytes. The file comparison uses absolute offsets, where retail code starts 80 bytes later. At those positions, differences fell by 8,643 bytes in the code range and rose by 1,576 across `.eh_frame_hdr` and `.eh_frame`. Aligned differences count bytes after pairing functions by retail start.

## Changes in function size

| Retail start | Function | Control size | New size | Retail size | Change after alignment |
|---|---|---:|---:|---:|---:|
| `0xa1ba60` | `CCollisionEvent::FrameUpdate` | 548 | 1,874 | 1,876 | +1,328 |
| `0xa21a30` | `CCollisionEvent::ShouldFreezeObject` | 956 | 966 | 964 | +16 |
| `0xaa9c80` | `CBreakableProp::HandleInteractionStick` | 805 | 775 | 783 | -32 |
| `0xb28360` | `CFuncTrain::Wait` | 1,589 | 1,224 | 1,224 | -368 |
| `0xb2d120` | `DataMapInit<CFuncTrackTrain>` | 948 | 580 | 580 | -368 |
| `0xb2d370` | `DataMapInit<CFuncPlat>` | 1,148 | 572 | 588 | -576 |

The physics changes add 1,344 bytes. The change in props removes 32 and the train changes remove the other 1,312. All signed displacements from `0xb2d880` onward stayed the same. Of the 2,303 pairs starting at or after `0xb60d90`, 2,291 still start at their retail offsets.

## Compiler decisions

The [physics source](../../../../game/server/physics.cpp) asks GCC 4.8 to inline both queue drains in `FrameUpdate`. The `noinline` attributes keep the touch, penetration and damage handlers as calls. The [per-object flags](../linux/tu_flags.mk) cap the general inliner at 190 so it leaves the queue fragment out of line in the other callers. `FlushQueuedOperations` stays at 202 bytes.

With those changes alone, `FrameUpdate` took 1,830 bytes. GCC put the first drain directly after its count test. Retail branches past the ordinary work to reach the drain. A trial with profile estimation disabled for this function changed the block order and produced 1,866 bytes. The final build also disables induction variable optimization for this function. Its event loops changed and the body grew to 1,874 bytes. The two pass names and the mangled selector are specific to this compiler. The original compiler options remain unknown.

I also tried delaying inlining for `FrameUpdate`. That produced 1,876 bytes with ten differences outside the relocation mask. GCC stopped specializing the separate queue fragment for the global queue. The change lost `FlushQueuedOperations`, `PostSimulationFrame` and `PhysOnCleanupDeleteList`. Calling the existing `PostSimulationFrame` from the delayed version restored the specialization but left both queue drains out of line in `FrameUpdate`.

When `FindMaxContact` fails, `ShouldFreezeObject` now returns true immediately in the Scout build. Previously it skipped the body and returned true at the end. The exit changes register allocation. The branch order still differs from retail. Aligned differences fell from 849 to 668 in this function and from 1,856 to 1,812 in `FrameUpdate`. Neither body matches. The assembler now emits the short branch at offset `+0x107` of `OutputVPhysicsDebugInfo` in the ordinary code section, so the source no longer requests a separate section.

In props, GCC inlined both reciprocal square roots in `HandleInteractionStick`. Retail inlines the first one and calls the second one. The new limit stops GCC at 30,139 units in its inlining report, just after the network change in `CPhysicsPropMultiplayer`. This leaves the second `_SSE_RSqrtInline` call intact. The function still differs from retail.

In trains, GCC now calls `CServerNetworkProperty::NetworkStateChanged` in `Wait`. It inlines one `GenerateName` call in each of the four-name data maps. The track-train map and `Wait` match. For `CFuncPlat`, GCC inlines the call for `PlatUse` where retail inlines the call for `CallHitBottom`. The resulting function is 16 bytes short. The two-name `CFuncTrain` map still matches.

At 30 percent growth and `large-unit-insns=9703`, GCC lost `HitTop`, `Blocked` and `UpdateTrainVelocity`. Both 9704 and 9705 still lost `UpdateTrainVelocity`. At 28 percent and 9855 the budget allows both platform sound calls but leaves the spline remap call out of line. This keeps the later vector length and speed notification calls in `UpdateTrainVelocity`.

## Remaining differences

The new link aligns 375 previously displaced starts covering 156,736 retail bytes. Two previously aligned starts moved, for a net gain of 373. GCC placed `PhysOnCleanupDeleteList` after `FrameUpdate`, `PhysFrame` and the post-entity hook. The cleanup function now starts 3,280 bytes late and `FrameUpdate` starts 288 bytes early. The 278-byte cleanup body still matches under the named comparison. Moving its source definition before `FrameUpdate` had no effect. Forcing GCC to inline the flush early lost the specialized queue code.

Two other starts moved farther from retail. `CBasePlayer::EntSelectSpawnPoint` went from 1,136 to 2,480 bytes late. The `CFuncPlat` data map went from 480 to 1,200 bytes early. The change in the data map reduced aligned differences from 1,049 to 480.

| Retail interval | Paired starts | Old displacement | New displacement | Old aligned differences | New aligned differences |
|---|---:|---:|---:|---:|---:|
| `0xa25620` through `0xa42350` | 283 | -1,344 | 0 | 10,256 | 8,814 |
| Starting at `0xaaed50` | 388 | -1,600 | -288 | 5,324 | 5,252 |
| `0xadb8e0` through `0xb24300` | 1,164 | -1,936 | -624 | 16,340 | 16,652 |

In the last interval, the largest increases came from `ServerClassInit` for `DT_SmokeStack` and `DT_RocketTrail`. Each gained 17 differing bytes. `CFuncTrackTrain::SoundUpdate` also gained 15 outside that interval. The 1,575 starts that were 2,032 bytes early stayed there.

## Verification

The [named comparison](../linux/fnmatch_named.py) kept all 31,320 exact names and 31,337 search hits. The two gains bring the totals to 31,322 exact names covering 9,461,991 bytes and 31,339 search hits. Game objects had no target or literal warnings. The game survey leaves 45 of the two train functions' 83 reference fields unresolved. The retail dedicated server and the new debug companion resolve all 83. All three checks passed, including seven literals.

The [linked comparison](../linux/linked_gaps.py) kept the same 31,528 named pairs and four shape pairs. All 8,051 byte-identical pairs stayed identical. The thunk for `ShouldFreezeObject` at `0xa21e00` also became byte-identical. All 818 initializer offsets match retail. Initializer names agree with the dedicated server. Dependencies and PLT entries stayed the same.

The check by input section found one move. The pointer in `physics_debug_entity` changed from `0xa24e30` to `0xa1f010`. Both point to the 595-byte `OutputVPhysicsDebugInfo` in their respective links. Pairing that symbol across sections accounted for all 31,885 sized starts. In equal-size bodies, 117,791 direct branches and 19,697 PLT branches kept their destinations. All 274 changed candidate code pointers led to corresponding starts. Nine unpaired candidates at `0xb72f74` kept their values. No bytes changed outside candidate address fields in equal-size bodies. This check cannot verify every data reference.

I rechecked all 12 [aliases](../maps/server.lnx.extra.map) and 110 branches. The unchanged particle archive still has three separate destructor alias warnings. Their destinations agree across both private links and both retail servers.

## Reproduction

Use the [private link procedure](linux-scout-server-conveyor.md#reproduction) for depot 362892, build 26713286. The SHA-256 prefixes are `c2ce787f8427` for the control, `68334e46daee` for this link and `995495486128` for retail.

1. Check the generated makefile's dry run. Compile only `physics.cpp`, `props.cpp` and `trains.cpp` with the Scout GCC 4.8 release arguments and the [object flags](../linux/tu_flags.mk). Add `-fdump-ipa-inline-details` to inspect the inliner.
2. Replace those three objects in the control's 787-object link. Keep the other 784 inputs, their order and the archives. Mount the rebuilt particle archive read-only at `/workspace/src/lib/public/linux32/particles.a`. Generate the debug companion, strip the private output and check the debug link and code sections.
3. Compare with the unchanged game survey and supplemental map. Join linked pairs by retail address and compare names, pairing methods, identical bodies and signed displacements. Compare the exact names and search hits separately by symbol, size and retail address. Pass the new debug companion to `--linked`.

I recompiled props and trains with the checkout's original `takedamageinfo.h` to rule out an inactive conditional in a private test header. Both objects were byte-identical to the link inputs.

All 27 Linux tests passed. The [flag tests](../linux/test_server_order.py) confirm that these changes apply only to the PIC game server. Each substantial command used the shared slot. Docker ran with `--cpus=0.65` and one compiler or linker at a time. I ran no full build or game and left the full ledgers unchanged.
