# Scout game server link order

The [Scout makefile](../linux/tu_flags.mk) now links the game server's 785 project objects in [server_bms.vpc](../../../../game/server/server_bms.vpc) order. Of 31,528 paired functions, two now sit more than 1 MiB from their retail offsets in `.text`. The [DMX control](linux-scout-dmx.md) had 28,092. At equal section offsets, 10,088,773 code bytes still differ. Even a small shift puts different instructions side by side.

VPC sorts the flat project's source paths when it generates `CPPFILES`. That put most server objects ahead of shared code. The checked-in project preserves the [reconstructed ordering](../manifest-server/server_link_order.txt), including four early server files before the achievements code and several groups within the BMS directories. The allocator comes from the base project. I placed its object after studio.o, at the end of the public sources. The makefile checks the input set and rejects duplicates. The change applies only to the PIC game server. It leaves archive selection, compile flags, the dedicated build and the [different Win32 order](windows-server-order.md) alone.

## Private links

I replayed the original link and reproduced the retained DMX server and its debug companion byte for byte. All three links had the same object arguments and identical library and flag sequences. The directory trial grouped common, game/shared, public and game/server in that order and kept the generated order within each directory. I compared each output against depot 362892, build 26713286. The whole-file and code counts include the longer side's tail.

| Link | Code bytes | Differing code bytes | Differing file bytes | File SHA-256 prefix |
|---|---:|---:|---:|---|
| Control | 10,547,656 | 10,176,452 | 13,944,820 | `7b20f9c6cba7` |
| Directory groups | 10,547,688 | 10,165,396 | 13,902,973 | `4fe5385221bd` |
| Project list | 10,547,672 | 10,088,773 | 13,803,912 | `f21215e4276d` |
| Retail | 10,542,824 | 0 | 0 | `995495486128` |

The project list removes 87,679 code differences and 140,908 file differences. Its code exceeds retail by 4,848 bytes, up 16 from the control. All three file hashes differ from retail. The [full ledgers](linux-raw.tsv) still describe the earlier whole-tree run.

## Function placement

I used the [linked comparison](linux-linked-gaps.md) without changing its pairing or field rules. The control and project links have exactly the same retail starts and name sets, with 31,524 named pairs and four additional shape candidates. The aligned count compares each body at its paired start, including address bytes and unequal tails. It excludes unpaired code and padding.

| Measure | Control | Project list |
|---|---:|---:|
| Median absolute displacement within `.text` | 1,703,808 | 976 |
| Pairs within 4 KiB | 463 | 28,758 |
| Pairs at the same offset | 1 | 16 |
| Longest subsequence in retail order | 23,406 | 29,793 |
| Identical bodies | 8,037 | 8,039 |
| Differences confined to candidate address fields | 23,094 | 23,099 |
| Unequal sizes | 298 | 291 |
| Other equal-size differences | 99 | 99 |
| Differing bytes at paired starts | 1,177,676 | 939,354 |

The directory trial still had 149 displacements above 1 MiB and a median of 44,784 bytes. The two remaining outliers in project order are the ten-byte `CBaseViewModel::IsViewModel` and a 75-byte `CUtlMemory::Purge` specialization. The first matches exactly. The second differs in six candidate address bytes. The previously displaced `CGameMovement::LadderMove` is now 2,384 bytes early within the section. Its size still differs.

All 8,037 identical pairs stayed identical. Two more now match byte for byte. On the same 31,131 pairs that were identical or differed only in candidate address fields before the change, aligned differences fell from 703,574 to 477,044. The seven newly equal-size pairs add 52 differing bytes in candidate address fields. This diagnostic alone cannot establish target identity.

## Changes in selected functions

The link maps contain the same 10,912 nonempty input text sections. Of these, 629 changed object owner. Seven changed size, for a net increase of three bytes before padding. Each new size agrees with retail.

| Function | Previous bytes | New bytes | New owner |
|---|---:|---:|---|
| CCallQueue destructor | 471 | 298 | physics_main_shared.o |
| CUtlVector of entity handles, GrowVector | 229 | 245 | bms_basedetenator.o |
| CUtlVector of ints, GrowVector | 229 | 245 | soundenvelope.o |
| CGameEventListener deleting destructor | 87 | 94 | achievementmgr.o |
| CGameEventListener destructor | 79 | 99 | achievementmgr.o |
| CFailableAchievement::OnActivationEvent | 35 | 101 | baseachievement.o |
| CFailableAchievement::IsActive | 62 | 113 | baseachievement.o |

I ran the default [object matcher](../linux/fnmatch_named.py) twice with the respective debug companion to select between copies. It resolved all 103 names with competing code. Where several copies share masked bytes the matcher can list a different object. The table uses the actual link map owners.

Exact names rose from 31,201 to 31,208 of 31,681 and exact bytes from 9,245,646 to 9,246,841. Name-independent hits rose from 31,303 to 31,309 of 31,719. No previous exact name or search hit disappeared. Both GrowVector functions and OnActivationEvent already had search hits at their previous sizes. The same 84 target warnings retained their offsets and destinations. Neither run reported a literal warning.

The seven gains have 29 reference fields and one literal. The stripped survey leaves 15 references undecided. Those seven functions and both [DMX element methods](linux-scout-dmx.md) passed the strict checks with no undecided fields against the new debug companion and retail server_srv.so. The [supplemental map](../maps/server.lnx.extra.map) still lists 79 bytes for the CGameEventListener D1 alias and 471 for CCallQueue D2. The primary survey names at those starts agree with the unwind sizes. I left the map unchanged and counted no extra alias matches.

## Link and startup checks

I resolved the `.init_array` pointers in each debug companion and the retail dedicated server. Each slot had a relative relocation. Both game server links contain the same 816 entries. Retail has 818, including initializers for achievements_hlx.cpp and weapon_parse.cpp absent from both links. After omitting those two only for the sequence comparison, 38 control entries, 55 directory entries and all 816 project entries occupy their retail positions.

The game server survey names 816 of the 818 retail pointers. All agree with the dedicated server at the same index. The first is unnamed in the survey and has the frame_dummy prologue. The other, at index 612, pairs by shape with the 287-byte mapentities.cpp initializer between logic_navigation and maprules. The dedicated initializer at this index is only 123 bytes. I used the dedicated symbol to check the sequence and the game binary to compare code.

I paired 31,894 distinct starts of sized functions in the two debug companions. For plain, startup and unlikely text sections, I used the input object, section and offset in the GNU link map. For individual function sections, I used the section name and offset so that a change of owner could still pair. All name sets agreed. The debug-symbol count and the unwind count cover different sets.

For the equal-size bodies I decoded the control's candidate address fields with [linked_gaps.fields](../linux/linked_gaps.py) and compared the operands at the same offsets in the new link. All 117,882 direct branches outside their own body pointed to corresponding functions or input section starts, including the PC thunks. All 19,746 PLT branches resolved to the same imports via the jump slot relocations. Of those two groups, 100,105 and 19,718 displacements changed respectively. All 2,794 changed GOT-relative code references led to paired starts. Nine unchanged candidate references had no paired start. No other bytes outside candidate fields changed. Both links have the same ordered dependencies. This check cannot establish the identity of every referenced data object.

## Reproduction

Use source at `8e5deb946` with this change, the [retained Scout paths and map arrays](linux-linked-gaps.md#recheck-the-measurements) and a new scratch directory. Run one command per shared slot. I used the i386 Scout image and `--cpus=0.65` for each private link. The old build, archive and depot stayed read-only.

1. Follow the [server replay](linux-scout-dmx.md#reproduction) with `/tmp/bms-dmx.Z9u2wcEr/after/dmxloader.a` (SHA-256 prefix `c049cf54bc49`) in every link. Keep the logged compiler arguments and library order. Redirect the map and binary to private output paths. For the control keep the original object sequence.
2. To get the project order, run make in game/server with the generated `server_linux32_bms.mak`, then the current make fragment mounted at `/tu_flags.mk`, then a makefile with a `show` target that prints `$(OBJS)`. Set `BMS_MAK=server_linux32_bms.mak CFG=release OBJ_DIR=./obj_fresh` and use the other [Scout make variables](../linux/build_in_image.sh). I checked that the result exactly matched the project trial's object arguments. For the directory trial, group the generated release `CPPFILES` by the four path prefixes above and replace each source with its logged object by basename. Assert that each sequence sorts to the same 785 arguments as the control. Replace only the consecutive object arguments.
3. Run [gendbg.sh](../../../gendbg.sh) on each private server.so with `STEAM_RUNTIME_PATH=/usr`, then `strip -x -S`. Check [raw_hashes.compare](../linux/raw_hashes.py), [verify_ledger.check_pair](../linux/verify_ledger.py), the debug link CRC and identical code in each companion. Run [linked_gaps.py](../linux/linked_gaps.py) with the two server maps and a separate `--pairs` file per link. Join on the retail start, compare the name sets and kinds, sum `aligned` and take the absolute value of `offset_delta` for displacement.
4. Run [fnmatch_named.py](../linux/fnmatch_named.py) on the retained game/server/obj_fresh directory with both server maps, `--linked` pointing to each server.so.dbg and separate `--json` output. Compare exact names, search hits and target warnings separately. Run `python3 -m unittest discover -s "$L"` for the [order tests](../linux/test_server_order.py) and the rest of the Linux comparison suite.

All 24 tests passed. I ran no full build or game. The offline checks cover placement and selected targets. Runtime initialization remains untested.
