# DMX element serialization on Linux Scout

The [Scout build change](../linux/tu_flags.mk) fixes two of the four [shared DMX differences](linux-linked-gaps.md#confirmed-object-differences). Each of the three modules gains 4,195 bytes of exact named functions in the default object matcher. No previous named match or name-independent hit disappeared.

| CDmxAttribute method | Previous bytes | New bytes | Retail bytes | Result in all three modules |
|---|---:|---:|---:|---|
| SerializeElement | 1,182 | 1,216 | 1,216 | Exact |
| UnserializeElement | 2,849 | 2,979 | 2,979 | Exact |
| Serialize | 2,493 | 2,732 | 2,679 | Still differs |
| FreeDataMemory | 1,082 | 942 | 978 | Still differs |

GCC 4.8 hit its inlining limit in this file. Increasing only `inline-unit-growth` to 31 lost two engine matches, including the array reader for binary blocks. The new limits let GCC inline the binary block cleanup in `SerializeElement` and the insertion in `UnserializeElement`. The string insertion and the array reader's `GetType<int>` call stay out of line. The compiler dropped the separate binary block insertion helper. Its old body had no masked hit in any of the three modules.

The remaining two methods still differ in which cleanup calls GCC inlines. For example, the new `FreeDataMemory` calls `CUtlMemory<CDmxElement*>::Purge` twice where the unstripped server counterpart inlines both calls. It also inlines one more `Vector2D` purge than that counterpart. Neither remaining body passed the masked search.

## Object checks

I compared only `dmxattribute.o` using [fnmatch_named.py](../linux/fnmatch_named.py) with the same depot build 26713286 and maps as the original report. Map confidence for the two gains is 0.85 in engine and client and 0.99 in server.

| Module | Exact names before | Exact names after | Exact bytes before | Exact bytes after |
|---|---:|---:|---:|---:|
| engine | 123/127 | 125/127 | 42,962 | 47,157 |
| client | 123/127 | 125/127 | 42,962 | 47,157 |
| server | 106/114 | 108/114 | 39,579 | 43,774 |

All three searches went from 123/128 to 125/127 hits. I compared the names in the JSON results and checked that the four existing server target warnings retained the same targets and offsets. No literal check failed.

The two gains have 39 and 65 target fields respectively and no mergeable literals. The stripped maps leave three fields undecided per module. I checked the two unnamed branch destinations against the object's `__x86.get_pc_thunk.bx` body and the unnamed data reference against all 116 bytes of `s_pAttributeSize`. I also checked each GOT base and both switch tables. For each of the 13 entries per table, the object's relocated case offset relative to the function start agreed with the linked and retail offsets. Both methods passed the strict check with no undecided targets against the new debug companions and retail `server_srv.so`.

## Incremental links

I verified the retained file comparisons against [linux-raw.tsv](linux-raw.tsv). I replaced only `dmxattribute.o` in a private copy of `dmxloader.a`, checked member order and replayed the saved links. Each new code section grew by 112 bytes. All three file hashes differ from retail. Same-offset differences increased in some comparisons despite the two new matches.

| Module | Differing code bytes before | After | Differing file bytes before | After | New file SHA-256 prefix |
|---|---:|---:|---:|---:|---|
| engine | 6,911,745 | 6,910,220 | 10,807,933 | 10,808,303 | `5fc799c65042` |
| client | 7,547,933 | 7,548,293 | 11,637,409 | 11,640,021 | `46b77d845d4c` |
| server | 10,176,404 | 10,176,452 | 13,945,348 | 13,944,820 | `7b20f9c6cba7` |

## Reproduction

Use the [retained inputs, slot and map arrays](linux-linked-gaps.md#recheck-the-measurements) with source at `501b5031d` and this makefile change. The control object's code, data and relocations matched the retained object. Only debug sections differed. The retained object SHA-256 starts with `bac7b4b0704a`. The new one starts with `fe0165e33f41`.

1. Take the `g++-4.8` command for `dmxattribute.cpp` from `$T/obj_bms/linux27/compile-logs/dmxloader__dmxloader_linux32.log`. Keep the arguments before `-MMD`. In the same Scout i386 image, mount the current source read-only at `/workspace/src` and private scratch at `/out`. Run in `/workspace/src/dmxloader` with the target flags from `tu_flags.mk` and `-o /out/dmxattribute.o -c /workspace/src/dmxloader/dmxattribute.cpp`. I checked that make added no flags to the sibling object, dedicated build or non-PIC build.
2. Run the original three stripped-object commands with just the retained DMX object, then just the new object, writing separate JSON files. Compare the names with `status == "exact"` and the names with `found == true` separately.
3. In scratch, use `ar rs dmxloader.a dmxattribute.o` on a copy of `$T/obj_bms/linux27/fresh/lib/public/linux32/dmxloader.a`. Follow the engine control recipe for each module, substituting this archive and private output paths. Read the game commands from `game_client__client_linux32_bms.log` and `game_server__server_linux32_bms.log` under `$T/obj_bms/linux27/link-logs`. Run them in `game/client` and `game/server` respectively. Run one compile or link per slot with `--cpus=0.65`. Use [raw_hashes.compare](../linux/raw_hashes.py) and [verify_ledger.check_pair](../linux/verify_ledger.py) for each output. Check that the debug companion has identical code.

These were offline compiler and link tests. I did not launch the game.
