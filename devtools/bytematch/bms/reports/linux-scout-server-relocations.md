# Scout game server code now starts at the retail file offset

The private link and retail both start `.text` at file offset 2,086,416 (`0x1fd610`). The four rebuilt objects add nine relative relocations overall. The extra 72 bytes in `.rel.dyn` and eight bytes of linker alignment before `.plt` account for the entire 80-byte shift.

| Comparison with retail | [Vehicle control](linux-scout-server-vehicle.md) | Four objects rebuilt |
|---|---:|---:|
| Dynamic relocations | 259,039 | 259,048 |
| Differing bytes at absolute file positions | 13,504,274 | 10,077,367 |
| Differing bytes relative to the start of each code section | 6,785,077 | 6,764,121 |
| Differences after aligning paired functions | 743,013 | 710,963 |
| Byte-identical pairs | 8,052 | 9,772 |
| Starts at the same offset within the code section | 11,449 | 11,449 |
| Median absolute displacement within the section | 368 | 368 |

The relocation count and the counts by type match. Comparing each eight-byte `.rel.dyn` record in order gives 1,495 identical records out of 259,048. Ignoring order and counting duplicates gives 239,504 shared records. In total, 515,663 bytes differ in this section. Each record holds a relocation site and an information word. Checking these records alone does not establish that the pointers resolve to the same objects.

All three code sections contain 10,542,824 bytes. The 31,535 paired functions kept their sizes, names, pairing methods and signed displacements within the section. Each private address rose by 80 bytes. The 51 starts that previously matched at absolute addresses now sit 80 bytes late. All 11,449 starts that agreed within the section now also agree at absolute addresses. The 1,575 starts that were 2,032 bytes early remain there.

## Gains and losses

At absolute file positions, 3,859,061 bytes became equal and 432,154 began to differ. The retail code range alone went from 10,034,893 differences to 6,764,121. Comparing each code section from its own start gives 21,345 gains and 389 losses.

After aligning paired bodies, 13,119 pairs improved by 33,003 bytes and 912 worsened by 953. The biggest gain was 753 bytes in `ActivityList_RegisterSharedActivities`. No pair worsened by more than three bytes. All 8,052 previously identical pairs stayed identical. The 1,720 new identical pairs had differed only in candidate address fields.

## Which tables account for the nine relocations?

I rebuilt six objects from the unmodified checkout using the release commands from `make -n`. Their allocated sections and code relocations matched the control byte for byte. This included `npc_barrel_cactus.o` and `npc_beneathticle.o`, the next two inputs after `npc_barnacle.o`. The current shared definitions file includes two files that the older build tree had inline. That change did not affect the comparison.

I used the dedicated server's symbol table to identify the objects, then checked the game server's own pointers, strings and references. The table shows virtual addresses for build 26713286. Counts refer to relative relocations into `.rodata`.

| Data | Retail game | Retail dedicated | Change in pointers |
|---|---:|---:|---:|
| [Damage class names](../../../../game/shared/bms/bms_shareddefs.cpp) | `0xe7e040` | `0xe7d040` | +5 |
| [DMX suffixes](../../../../game/shared/bms/bm_params_manager.cpp) | `0xe7e214` | `0xe7d214` | -1 |
| [Melee grunt attachment](../../../../game/server/bms/npc_alien_grunt_melee.cpp) | `0xfa2f08` | `0xfa1f08` | +1 |
| [Global model names](../../../../game/server/bms/npc_barnacle.cpp) | `0xfa4fc4` | `0xfa3fc4` | +4 |

Both damage lookups load the same 32-entry table. The null name at index 26 still ends both searches and supplies `DMG_AIRBOAT` when a name is missing. The five subsequent name and value pairs occupy bits 26 through 30. The independent 31-entry debug table in `takedamageinfo.cpp` already matched.

The dedicated server defines three muzzle pointers. The ordinary and elite grunts load theirs in `RangeAttack`. The melee version has a five-byte body and does not load the pointer. Its attachment lies between the right claw and the model name in both retail libraries.

The dedicated server defines `m_szGibNames` as a 16-byte global immediately after the 12-byte global `m_sbzBoneList`. I placed both in the barnacle file because `AttachTongueToTarget` reads that bone list. The binaries establish the layout but do not identify the original source file for the unused global. Neither retail library has a direct GOT-relative displacement or a relocated pointer to the extra model entries or the melee muzzle pointer.

Barnacle precaching and death handling still read the class array at retail game address `0xfa4f44`. Beneathticle death handling and `SpawnDeathGibs` read the other class array at `0xfa5380`. No caller switched to the global array.

## Loading gameplay parameters

The constructor sets mode 1. `LevelInitPreEntity` stores the result of `maxClients > 1` at byte offset `0x48` and calls `InitInstances` if it changes. In both retail libraries `LoadParamsInstance` reads that field and indexes the suffix array at function offset `0x279`. The call at offset `0x2a6` passes the selected pointer as the last argument to [UnpackIntoStructure](../../../../dmxloader/dmxelement.cpp).

Single-player uses a null pointer and looks up the base name. Multiplayer tries the name with `_multiplayer` appended and falls back to the base name if the lookup fails. Recursive unpacking passes the same suffix to child structures. The control mistakenly used the log labels `SinglePlayer` and `MultiPlayer` as suffixes. The Scout fix changes which existing attributes load. It leaves the log messages, mode selection and parameter files alone.

I checked all 16 DMX files under `scripts/gameplay` in depot 362891's `bms_misc_dir.vpk` for the same build. Fifteen contain a total of 32 override keys. Applying the suffix rules to the key names selected zero overrides in single-player and 32 in multiplayer for both retail servers and the rebuild. The control selected zero in both modes. I tested key selection offline.

I verified the recursive call, both attribute lookups and the `%s%s` format in the linked code. Across all four binaries the constructor, mode change, load, unpack and attribute getter matched outside address fields. Both damage lookups and the melee grunt range attack passed the same check.

## Remaining differences

Across `.data` and `.data.rel.ro`, all 17,264 string pointers now match retail by string value and frequency. The sections still differ. Retail keeps 91 more of those pointers in `.data` and 91 fewer in `.data.rel.ro`. Retail also has one extra code pointer in `.data.rel.ro`. Its GOT has one more relative pointer into `.data` and one fewer each into `.bss` and `.data.rel.ro`.

## Verification

The named check retained all 31,327 exact names and 31,346 search hits. All 818 startup offsets match retail, and the names agree with the dedicated server. The nine dependencies stayed the same. All 200 PLT entries moved by 80 bytes and now match retail by address and name.

In 31,887 sized functions, the comparison found no changes outside candidate address fields. All 117,854 direct branches, 19,727 PLT branches and 2,795 changed code pointers kept their destinations. The nine unchanged candidates at `0xb72f74` come from UTF-8 arithmetic. The decoder uses `lea` with a displacement of `-0x400080`. Adding the GOT base to that displacement produces a spurious code address.

Of 83 changed references into `.data` and `.data.rel.ro`, 82 kept the symbol and offset. The other one now points to the global bone list with the same three names. Of 49,321 changed references into `.rodata`, 49,107 matched at least the first word or the string through its terminator. The other 214 led to words that rose by 80. These checks do not establish the full contents of every referenced object.

Game objects had zero target or literal warnings. All 12 [aliases](../maps/server.lnx.extra.map) and 110 branches passed. The unchanged particle archive has three separate destructor alias warnings. Two calls reach `CSheet` at `0xc01e70` and one reaches `CMaterialReference` at `0xc01f90` in both the rebuild and retail game server. I checked the corresponding destinations in the control and dedicated server too.

## Reproduction

Use the [vehicle link procedure](linux-scout-server-vehicle.md#reproduction) for depot 362892, build 26713286. The SHA-256 prefixes are `cda8f1778e4c` for the control, `a280020f6c1d` for this link and `995495486128` for retail.

1. Use the release arguments from the generated makefile with [tu_flags.mk](../linux/tu_flags.mk) and GCC 4.8. Replace only `bm_params_manager.o`, `bms_shareddefs.o`, `npc_alien_grunt_melee.o` and `npc_barnacle.o` in the 787-object link. Keep the rebuilt particle archive mounted read-only at `/workspace/src/lib/public/linux32/particles.a`.
2. Verify the stripped file against its debug companion. Run [linked_gaps.py](../linux/linked_gaps.py) and [fnmatch_named.py](../linux/fnmatch_named.py) with the unchanged survey and supplemental map. Compare pairs by retail start and check exact names and search hits by name, size and retail start.
3. Count type 8 relocations in `.rel.dyn` by source and target section. Resolve each string through the target section's file offset. To check the suffix array, add the signed displacement at `LoadParamsInstance + 0x27c` to the address of `.got.plt` in each library. Check the first word for zero and the second for a relative relocation to `_multiplayer`.

All 28 Linux tests passed. Each substantial command used the shared slot with one compiler or linker at a time. Docker ran with `--cpus=0.65`. I ran no full build or game and left the surveys and full ledgers unchanged.

## Shared multiplayer settings

Both Windows retail DLLs use the same suffixes as Scout. In build 26713286, the retail server's `CParamsManager::LoadParamsInstance` at `0x1046e100` indexes the two pointers at `0x1080c7ac`. The retail client's function at `0x1025a370` indexes `0x1055e534`. Both arrays contain a null pointer and a pointer to `_multiplayer`. The Scout client indexes the same pair at `0xb31f20`. Its displacement operand is at `0x2b33fc`.

The [shared loader](../../../../game/shared/bms/bm_params_manager.cpp) now uses that pair on every platform. The former labels still appear in console output. I checked the 16 gameplay DMX files in depot 362891 again. Nine distinct attribute names account for the 32 multiplayer overrides. None of the keys end in the old suffixes. The Mac arm64 client and server both compiled the updated file. I used the server project's compile flags from `bm_nav_area.cpp` because the compile database listed the shared file only once, under the client.

The private Win32 server link used the [bot and locomotion build](windows-server-order.md#win32-server-bot-and-locomotion-order-at-7e04ef92f) with only `bm_params_manager.obj` recompiled. Both links locate the array at `0x1080c76c`. The new array contains the retail values. All 5,456 startup pointers remain exact. The 39,035 procedure records kept the same names, owners, addresses and lengths.

The Win32 `.rdata` section grew 16 bytes to match the retail virtual size of 1,965,410 bytes. At fixed offsets the updated DLL differs from retail in 1,479,300 code bytes and 3,302,118 file bytes. The previous build differed in 1,476,342 and 3,214,298 respectively. The new code SHA-256 is `8d7af675b9645f61f1339fb3b9a74fa9bfb4cca2fe8db08c45838ad5c34ccb40`. The comparison uses cached dependencies. I did not link a new Windows client or run a multiplayer session.

The two Win32 links have identical code outside relocation fields. All 6,543 changed code bytes lie in 6,119 HIGHLOW operands. Of those, 6,111 targets moved forward 16 bytes, six moved back 12 and two moved forward 120. I kept the correct key selection despite the increase in raw differences.
