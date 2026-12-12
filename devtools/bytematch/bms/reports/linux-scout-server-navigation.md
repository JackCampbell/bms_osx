# Scout game server navigation and physics offsets

The private game server link has 274,198 fewer differing code bytes and 2,706 fewer differing file bytes than the [conveyor control](linux-scout-server-conveyor.md). Between retail `0x9cd0d0` and `0xa1b870`, all 899 paired functions that began 688 bytes early now start at their retail offsets. They cover 269,236 retail bytes. The server still differs from retail.

| Link | Differing code bytes | Differing file bytes | Aligned differences | Starts at the same offset | Median absolute displacement |
|---|---:|---:|---:|---:|---:|
| Control at `f6ed44981` | 8,060,457 | 13,523,066 | 782,873 | 6,976 | 1,136 |
| Three objects rebuilt | 7,786,259 | 13,520,360 | 776,246 | 7,875 | 912 |

Both links and retail have 10,542,824 code bytes. The code comparison starts at each file's own `.text` section. The file comparison uses absolute positions. Retail's code begins 80 bytes later in the file.

## Where the offsets change

| Retail start | Function | Control size | New size | Retail size | Change to the next start |
|---|---|---:|---:|---:|---:|
| `0x9878f0` | `CNavMesh::Dump` | 1,464 | 1,455 | 1,472 | -16 |
| `0x988b50` | `IsStairs.part.48` | 1,572 | 1,900 | 1,900 | +320 |
| `0x98b550` | `CNavMesh::TestArea` | 1,621 | 2,012 | 2,012 | +384 |
| `0xa1b870` | `CCollisionEvent::FlushQueuedOperations` | 883 | 202 | 202 | -688 |

The first three changes add 688 bytes after alignment. The fourth removes them. `PhysOnCleanupDeleteList` and `FrameUpdate` still start at their retail offsets. `FrameUpdate` remains 548 bytes against 1,876 in retail.

At `0x982f20`, `TestFilesWritable` still takes 734 bytes against retail's 709. Combining the existence and permission checks increased it to 776 bytes and lost the exact `Save`. Keeping a result variable and nesting the successful length check produced 704 bytes but also lost `Save`. A hint on the short-name case alone produced 670 bytes.

In [Dump](../../../../game/server/nav_file.cpp), GCC now treats a path shorter than five characters as unlikely. The normal path includes the map directory and the `.nav` suffix. The error still warns and returns false. The hint changes block order and saves 16 bytes after alignment. Aligned differences in this function rose from 466 to 860. Both filename functions still differ from retail.

## Navigation

The [stair test](../../../../game/server/nav_generate.cpp) used integer `abs` on two differences in height. GCC converted each difference to an integer, took its absolute value and converted back to a float. The game and dedicated servers preserve the fraction in both the endpoint test and the step test. Scout now uses `fabs` in those two places.

GCC already inlined `UTIL_TraceHull` inside the sampling loop. The new limit also lets it inline the initial trace. With the original arithmetic and 28 percent growth, `large-unit-insns=13316` produced a 1,924-byte stair test. It also enlarged `CreateNavAreasFromNodes` from 997 to 1,045 bytes. At 13315 that function matched again. With floating-point absolute values and 13312 the stair test matched.

`TestArea` calls `CheckObstacles` four times in source. GCC inlined the first two calls. It gave the second and third calls the same priority of -416, despite frequency estimates of 0.081 and 0.077. Retail inlines the two checks inside the loops and calls the helper after each loop. A branch hint on the southern edge selected the right calls but moved blocks and produced 2,026 bytes. The [compiler limit](../linux/tu_flags.mk) of 225 for `max-inline-insns-single` selected those calls and matched all 2,012 bytes after relocation checks. The two direct calls are at offsets `+0x175` and `+0x562`. The original build parameters remain unknown.

## Physics

GCC inlined the queue drain in [FlushQueuedOperations](../../../../game/server/physics.cpp) but left both copies in `FrameUpdate` out of line. The retail game made the opposite choices. This change recovers only `FlushQueuedOperations`. Its body shrank from 883 to 202 bytes. This offsets the 688 bytes added earlier in the link.

At 27 percent growth and `large-unit-insns=13414`, four exact matches disappeared. At 28 percent and `large-unit-insns=13435`, only `OutputVPhysicsDebugInfo` still lost its match. Its branch over the loop at offset `+0x107` grew from two to six bytes. The loop still began at `+0x110`. Moving the source definition of the wrapper for `GetListOfPenetratingEntities` had no effect on the emitted order. Compiling all functions into separate sections kept the short jump but changed two exact thunks and two exact callbacks. Giving only the debug function its own section kept the short jump and all prior matches.

## Other displacements

The linker placed `OutputVPhysicsDebugInfo` 25,424 bytes later. Its start went from 1,328 bytes early to 24,096 bytes late. Another 66 paired starts through retail `0xa25530` moved 608 bytes earlier. Together with 12 starts after `Dump` and 49 in the region that moved forward by 688 bytes, 128 starts moved farther from retail. They cover 91,148 retail bytes. From `0xa1b940` to the end of the code, aligned differences rose by 77.

The link has 6,627 fewer aligned differences overall. The three new exact matches removed 4,078, the changed `Dump` added 394 and equal-size bodies removed 2,943. Of the original 933 starts that were 688 bytes early, the 34 outside the target interval stayed there. All 1,575 starts that were 2,032 bytes early kept that displacement.

At absolute retail file positions, differences fell by 2,175 bytes in the code range and by 600 across `.eh_frame_hdr` and `.eh_frame`. Differences in `.data.rel.ro` rose by 250.

## Verification

The [named comparison](../linux/fnmatch_named.py) kept all 31,317 exact names and 31,334 search hits. The three gains bring the totals to 31,320 exact names covering 9,460,187 bytes and 31,337 search hits. The game object check found no target or literal warnings. The game survey leaves 15 of the gains' 28 reference fields unresolved. The new debug companion and the retail dedicated server resolve all 28. All three checks passed, including 50 literals.

The [linked comparison](../linux/linked_gaps.py) kept the same 31,528 named pairs and four shape pairs. All 6,976 previously aligned starts remained aligned. All 8,050 byte-identical pairs stayed identical. The 36-byte `IsStairs` wrapper at retail `0x98a530` also became byte-identical. All 818 initializer offsets match retail, and the initializer names agree with the dedicated server. Dependencies and PLT entries stayed the same.

The independent check by input section flagged one move. The pointer in `physics_debug_entity` changed from `0xa1eae0` to `0xa24e30`. Both addresses name the 595-byte `OutputVPhysicsDebugInfo` in their respective debug companions. Pairing that function across the two input sections accounted for all 31,885 sized starts. Among equal-size bodies, 117,824 direct branches and 19,722 PLT branches kept their destinations. All 177 changed candidate code pointers led to corresponding starts. The nine unpaired candidates at `0xb72f74` kept their values. No bytes changed outside candidate address fields in equal-size bodies. This check cannot verify every data reference.

I rechecked all 12 [aliases](../maps/server.lnx.extra.map) and 110 branches. The unchanged particle archive still has its three separate destructor alias warnings. I checked their destinations in both private links and both retail servers. The maps and scores retain the warnings.

## Reproduction

Use the [private link procedure](linux-scout-server-conveyor.md#reproduction) for depot 362892, build 26713286. The SHA-256 prefixes are `cbac3937cf65` for the control, `c2ce787f8427` for this link and `995495486128` for retail.

1. Check the generated makefile's dry run and compile only `nav_file.cpp`, `nav_generate.cpp` and `physics.cpp` with the Scout GCC 4.8 release arguments and the per-object flags. Use `-fdump-ipa-inline-details` to inspect the inlining order.
2. Substitute those three objects in the control's 787-object link. Keep the other 784 objects, link order and archives. Mount the rebuilt particle archive read-only at `/workspace/src/lib/public/linux32/particles.a`. Generate the debug companion, strip the private output and check the debug link and both copies of the code.
3. Use the unchanged game survey and supplemental map. Join the linked pairs by retail start and compare names, pairing methods, identical bodies and signed displacements. Compare exact names and search hits separately by symbol, size and retail address with `--linked` pointing at the new companion.

All 27 Linux tests passed. The [flag tests](../linux/test_server_order.py) confirm that the changes apply only to the PIC game server. Each substantial job ran in the shared slot, with one compiler or linker at a time and Docker `--cpus=0.65`. I ran no full build or game and left the full ledgers unchanged.
