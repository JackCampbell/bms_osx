# Scout server startup and text offsets

All 818 initializer pointers now land at their retail offsets within `.text`. The server has 463,354 fewer differing code bytes and 219,002 fewer differing file bytes than the [project-order control](linux-scout-server-order.md). Its SHA-256 still differs from depot 362892, build 26713286.

| Server link | Excess code | Differing code bytes | Differing file bytes | Differences at paired starts | Pairs at the same offset |
|---|---:|---:|---:|---:|---:|
| Control | 4,848 | 10,088,773 | 13,803,912 | 939,354 | 16 |
| Startup and string pools | 1,376 | 9,705,646 | 13,589,800 | 927,029 | 993 |
| With ally manager | 1,376 | 9,625,419 | 13,584,910 | 924,446 | 1,295 |

## Startup

The [manifest](../manifest-server/server_link_order.txt) includes [achievements_hlx.cpp](../../../../game/shared/achievements_hlx.cpp) and [weapon_parse.cpp](../../../../game/shared/weapon_parse.cpp). The common project dropped both in `a6647d341` because retail lacks the HL2 achievements and client parser. Both files still construct four local vector constants. The [Scout makefile](../linux/tu_flags.mk) restores the two objects at their manifest positions. It undefines `HL2_DLL` only for achievements_hlx. The existing `GAME_DLL` guard excludes the parser.

Each file produces one 123-byte function, occupying 128 bytes up to the next aligned start. Both pass strict checks at retail addresses `0x1fe490` and `0x20f640`. The stripped survey leaves twelve stores per function unresolved. The dedicated symbols identify the destinations as components of the 2D and 4D origin and invalid vectors.

The last 16-byte shift began after [npc_sentry_ceiling.cpp](../../../../game/server/bms/npc_sentry_ceiling.cpp). Retail passes an empty help string for `sk_sentry_light_color` and constructs the four AI ID spaces before the data map and entity factory. That change takes the initializer from 973 to 983 bytes. The other 266 object functions retain their masked code.

All 818 slots have relative relocations. The names match the dedicated server in order. The game survey names 816 and leaves the [same two gaps](linux-scout-server-order.md#link-and-startup-checks).

## Ordinary code

Including [ai_behavior.h](../../../../game/server/ai_behavior.h) in the [ally manager](../../../../game/server/bms/ai_allymanager.cpp) moves 23 function starts for 24 `CAI_BehaviorBase` names out of prop_xen_healingpool.o to their retail positions. The first displaced pair now starts at retail `0x28a3d0`, 192 bytes early. The preceding `ActivityList_RegisterSharedActivities` is 184 bytes shorter. Two pairs remain over 1 MiB away.

After `CStringPool::Find`, the control interleaved unused `CCountedStringPool` methods and container helpers with the ordinary pool. By `RotateLeft` at retail `0xb88e00`, the offset had risen from +1,088 to +4,832 bytes. The Scout PIC Tier1 archive now compiles [stringpool.cpp](../../../../tier1/stringpool.cpp) into separate members. Both implementations remain available. Only the ordinary pool links into the server. The 1,335 pairs previously at +4,832 now sit at +1,360.

## Verification and regression

[Named matches](../linux/fnmatch_named.py) rose from 31,208 to 31,211 and search hits from 31,309 to 31,312. All previous hits and 8,039 identical linked bodies stayed exact. The same 84 target warnings retained their offsets and destinations. Neither run reported a literal warning. All three new matches passed strict checks with no unresolved fields against the new debug companion and retail dedicated server.

Among equal-size control and final bodies, 117,837 direct branches and 19,727 PLT calls retained their targets. All 2,794 changed candidate code pointers led to corresponding starts. Nine unchanged candidates lacked paired starts. The [field check](../linux/linked_gaps.py) found no other byte changes in those bodies. It cannot verify every data reference.

The only other retained consumer of this PIC archive member was Linux `filesystem_stdio.so`. Splitting the pools restores their relative layout but widens the module's code shortfall from 27,312 to 31,360 bytes. Differing code bytes rise by 543 to 1,336,811, differing file bytes by 972 to 2,037,579 and differences at paired starts by 40 to 148,984. All 1,478 identical bodies and all 18 named pool matches remain.

## Recheck

Follow the [private link recipe](linux-scout-server-order.md#reproduction) at `75f7ecd36` with the retained DMX archive. I reproduced the control server and debug companion and the control filesystem file byte for byte. I kept the retained inputs read-only and used one shared slot per job with Docker `--cpus=0.65`.

1. Apply this change and use the [release make variables](../linux/build_in_image.sh) with private object directories. Build the four affected server objects and both pool objects. Run `ar rs tier1.a stringpool.o countedstringpool.o` on a private PIC archive copy. Check the other members' order and contents.
2. Replay the server link with the new archive and the 787 objects in make order. For the first trial keep the original ally manager object. Replay the filesystem link with only the archive substitution. Generate debug companions and strip each private output.
3. Compare files, paired starts and initializer slots as in the control. Use the final 787 objects and debug companion for the named checks. For filesystem use `filesystem_stdio.lnx.map.r3g`. The final server hash starts with `45cac7abf955` and retail's with `995495486128`.

All 26 tests passed with `python3 -m unittest discover -s "$L"`. I ran no full build or game. The [whole-tree ledger](linux-raw.tsv) still records the earlier run.
