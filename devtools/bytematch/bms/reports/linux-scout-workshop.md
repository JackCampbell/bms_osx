# Workshop downloads in the two Scout engines

The [Scout change](../linux/tu_flags.mk) narrows the [shared engine gap](linux-linked-gaps.md#confirmed-object-differences) in [DownloadSubscribedUGCs](../../../../engine/sv_steamauth.cpp). Neither engine gained an exact match. Both keep all previous named matches and masked search hits.

GCC 4.8 now saves the workshop initialization flag for the early return and uses a conditional move after adding a search path. The source checks logon first and marks the missing workshop interface or initialization as unlikely. The loop still attempts every installed item and preserves a previous failure. Only the two Scout engine makefiles define `BMS_SCOUT_WORKSHOP`, only for `sv_steamauth.o`.

| DownloadSubscribedUGCs | Before | After | Retail |
|---|---:|---:|---:|
| Body bytes in either engine | 1,206 | 1,238 | 1,240 |
| Differing object bytes outside relocation masks, either engine | 929 | 314 | 0 |
| Differing linked bytes at paired starts in engine | 1,044 | 395 | 0 |
| Differing linked bytes at paired starts in engine_srv | 1,043 | 380 | 0 |

Each count includes the unmatched tail. The object comparison ignores 134 masked bytes on each side of the change. The linked rows compare every byte including addresses. The function starts stayed at `0x481df0` and `0x1b3b70` respectively. The retail addresses are `0x513ec0` (map confidence 0.85) and `0x1b31b0` (symbol table). GCC still duplicates the loop increment after the conditional move and lays out the vector insertion differently. A scratch version with three separate checks reached 1,240 bytes but changed register allocation and failed the masked comparison.

## Object and target checks

The default [matcher](../linux/fnmatch_named.py) gives the same results before and after for every other function in the object. Engine keeps 104/105 exact names and 18,654 exact bytes. Dedicated keeps 106/107 and 17,972 bytes. Both keep 107/108 search hits. No target or literal warning appeared. The stripped engine still has 276 undecided fields among the exact names. Dedicated has none.

The matcher skips target and literal checks for a size mismatch. For this function I separately paired the 19 direct calls in instruction order and the 12 memory operands with four-byte displacements off EBX in instruction order. I checked the resulting 23 target fields and eight literals using the matcher's target and literal tests. Both versions pass all eight literal checks. Dedicated resolves all targets. In the stripped engine, three fields remain unnamed. The thunk body matches the object's `__x86.get_pc_thunk.bx`. The Steam UGC context address `0xb054b4` and filesystem GOT slot `0xafdc04` agree with both exact `InitializeUGC` and `AddUGCToSearchPath`. Both new debug companions pass the strict object check with no undecided fields for this function.

## Private links

| Module | Code bytes before / after | Differing code bytes before / after | Differing file bytes before / after | New file SHA-256 prefix |
|---|---:|---:|---:|---|
| engine | 5,545,636 / 5,545,668 | 6,910,220 / 6,909,209 | 10,808,303 / 10,808,063 | `4a1063d77e91` |
| engine_srv | 2,346,260 / 2,346,292 | 1,966,475 / 1,966,732 | 3,433,580 / 3,433,687 | `3eb4bff5fb80` |

Both links grew by 32 code bytes. At identical section offsets the dedicated engine regressed by 257 code bytes and 107 file bytes. Its code now exceeds retail by 2,176 bytes. Engine is 1,620,640 bytes short. Both whole-file hashes still differ from retail.

## DMX checks

I reproduced the [prior object](linux-scout-dmx.md) with debug info disabled and an IPA inline dump. All function sizes, masked code, named references and literals agreed. The dump gives multiple cleanup calls equal priority at the growth limit. The prior trials did not yield a budget that selects the retail calls. Against the unstripped server, the regular return path in `Serialize` should inline the binary block vector destructor and leave the bool, int, color and matrix vector destructors and the byte purge out of line. In `FreeDataMemory` both element pointer purges should inline and one Vector2D purge should stay out of line. These remain open.

The new engine link uses the unchanged DMX archive. Both element methods passed the strict check against its debug companion. I rechecked the retained JSON for 125/127 exact names in engine and client, 108/114 in server and 125/127 search hits in each. Client and server needed no new links.

## Reproduction

Use parent `89feb52d8` with the source and makefile edits, the [retained inputs and slot](linux-linked-gaps.md#recheck-the-measurements), and one command per slot. Run Scout i386 containers with one compiler or linker and `--cpus=0.65`. Keep the retained trees read-only.

1. Take the `sv_steamauth.cpp` commands from the two engine release compile logs. Keep the options before `-MMD`, append `-DBMS_SCOUT_WORKSHOP` and compile to a private object in each case. The SHA-256 prefixes were `0b82d7c8b3de` and `e0f24b6a2468` for engine and dedicated. I checked the make expansions for both targets, a sibling and the DMX archive.
2. Run the default matcher with JSON output on each retained and new object separately. Use the three engine maps for engine and no maps for dedicated. Compare JSON by name. For the size mismatch, count offsets in the common length where the object's mask is set and the bytes differ, then add the absolute length difference.
3. Replay the two retained engine link commands with private output and map paths, replacing only the workshop object relative to each control. For engine, use the [DMX archive](linux-scout-dmx.md#incremental-links) in both links (control file prefix `5fc799c65042`). Dedicated uses its original archive and the full ledger control. Save debug companions and add the debug links before stripping with `-x -S` for engine and `-S` for dedicated.
4. Compare the function spans at the starts above with [raw_hashes.differing_bytes](../linux/raw_hashes.py). Use the same module's `compare` and [verify_ledger.check_pair](../linux/verify_ledger.py) on each file pair. Check each companion's code against the stripped file. All 21 Linux comparison tests passed. I ran no game or full build.
