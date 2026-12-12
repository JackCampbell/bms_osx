# Win32 engine order after the JPEG fix

Starting at `599c3e912`, I recompiled only `audio/private/voice.cpp` and `cl_sessionmanager.cpp` for the final link. I used the integration 12 FC Release engine flags, the matching cached audio and client precompiled headers, and the same SDK bitmap and VC10 SP1 JPEG archives as the [JPEG comparison](windows-layout.md). The linker used the current CRT ftol3 member. All other objects stayed the same. These are scoped comparisons with depot 362894 build 26713286.

| Engine link | Whole-file differences | Raw .text differences | Virtual .text size relative to retail | JPEG relocation differences |
|---|---:|---:|---:|---:|
| VC10 JPEG baseline | 3,444,201 | 2,618,604 | -160 | 203 |
| Voice change only | 3,324,665 | 2,541,893 | -192 | 218 |
| Voice, session manager and object order | 2,933,064 | 2,391,233 | -80 | 106 |

All 177 JPEG functions still match at their retail addresses outside COFF relocation fields. The final link matches 118 of them literally. File differences include build-specific PDB and timestamp fields.

* `Voice_ForceInit` checks the mixer and `voice_enable`. Removing the duplicate check in `VoiceTweak_StartVoiceTweakMode` shortens the function from 135 to 109 bytes. Its aligned size falls by 32 bytes. The five voice tweak functions still appear in a different order. They match at their individual retail locations after masking relocations. The next constructor, `CVoiceWriterData`, now starts at the retail address 0x100904c0.
* The session manager precedes `cl_demo.obj`. The switch in the name lookup keeps VC12 from folding the single-iteration loops. The type bounds and dirty bit also match the retail merge code. All eight bodies between the session constructor and the demo player match in place outside relocations. The demo player starts at 0x100a8110. The eight bodies exclude the separate initializer and exit handler.
* The two Workshop objects follow the last VGUI object. Moving them reduces the displacement of `CCS_Init` from 5,392 to 304 bytes. The first long run of displaced functions after the demo code starts near the light allocators in `cl_main.obj`. The rebuild still places many later functions 272 bytes late.

## Recheck the linked images

Set `RUN` to the shared build slot wrapper and `DLL` to the linked engine with its adjacent linker map. Set `OBJECTS` to the directory with the two recompiled engine objects, `JPEG` to the VC10 JPEG object directory and `RETAIL` to the reference engine DLL. The addresses below only select comparison ranges. The probe checks the linked bytes against the compiled bodies before accepting a match. It cannot establish the identity of every relocation target.

```sh
P=devtools/bytematch/bms/win9
"$RUN" python3.11 -B "$P/probe_jpeg.py" "$DLL" "$RETAIL" "$JPEG"
PYTHONPATH="$P" "$RUN" python3.11 -B - "$DLL" "$RETAIL" "$OBJECTS" <<'PY'
import hashlib, re, sys
from pathlib import Path
from probe_layout import Text, winmatch
from raw_pe import difference

dll, ref, objects = map(Path, sys.argv[1:])
built, retail = Text(dll.read_bytes()), Text(ref.read_bytes())
print(hashlib.sha256(built.data).hexdigest(), difference(built.data, retail.data))
symbols = dll.with_suffix(".map").read_text(errors="replace")
voice = {"GetControlFloat": 0x100902f0, "EndVoiceTweakMode": 0x100903c0,
         "IsStillTweaking": 0x100903e0, "StartVoiceTweakMode": 0x100903f0,
         "SetControlFloat": 0x10090460}
namer = winmatch.Namer()
for obj in ("voice.obj", "cl_sessionmanager.obj"):
    functions = {f["name"]: f["norm"] for f in winmatch.coff_functions(objects / obj, namer)}
    checked = set()
    total = raw = 0
    for name, addr, owner in re.findall(r"^ 0001:\w+\s+(\S+)\s+(\w+) f(?: i)?\s+(\S+)", symbols, re.M):
        va = int(addr, 16)
        if owner != obj or name not in functions or va in checked:
            continue
        if obj == "voice.obj" and name.startswith("?VoiceTweak_"):
            target = voice[name.split("@")[0].split("_", 1)[1]]
        elif obj == "cl_sessionmanager.obj" and 0x100a7e60 <= va < 0x100a8110:
            target = va
        else:
            continue
        code, fields = functions[name]
        a = bytearray(built.read(va, len(code)))
        b = bytearray(retail.read(target, len(code)))
        raw += difference(a, b)
        for off, size, *_ in fields:
            a[off:off+size] = b[off:off+size] = bytes(size)
        assert a == code == b, name
        total += len(code)
        checked.add(va)
    print(obj, len(checked), total, raw)
    assert len(checked) == (5 if obj == "voice.obj" else 8)
PY
```

The final raw .text SHA-256 was `a20656d924d7f05fc11729f35bae0616b91e58733af2721c099e6068cc29855c`. The voice comparison found 28 raw differences in 414 bytes. The session comparison found 41 in 613 bytes. All were in COFF relocation fields.

## Win32 light allocators and later shifts

I started at `2e467e4a7` and used the same engine inputs and retail build as above. The first follow-up link replaced seven engine objects. The last link also refreshed eight VGUI library members and one engine object from source already in that commit. These comparisons leave the full ledger unchanged.

| Scoped link | Whole-file differences | Raw .text differences | Virtual .text size relative to retail | JPEG literal matches | JPEG relocation differences |
|---|---:|---:|---:|---:|---:|
| Previous voice, session and Workshop order | 2,933,064 | 2,391,233 | -80 | 118 | 106 |
| Seven engine objects | 1,066,355 | 629,768 | -112 | 122 | 108 |
| Plus four VGUI sizing overrides | 1,055,309 | 618,381 | +16 | 122 | 76 |
| Plus all five objects with the old accessor in a linked virtual table | 536,032 | 158,518 | 0 | 177 | 0 |

All 77,255 JPEG function bytes now match literally. Declaring the five voice callbacks together puts them at the addresses listed above without changing their API table order. The table contents match, though the table starts 28 bytes early. All five voice and eight session bodies match in place outside COFF relocations. Their raw differences fell to 17 and 15 bytes respectively.

The retail `CVEfx` table has seven effects methods followed by the deleting destructor. The Win32 engine and client now use the same declaration for those slots. With the two unused wrappers gone, `/OPT:REF` drops both light allocators in `cl_main.obj` (288 aligned bytes) and the wrappers no longer occupy 64 bytes in `r_efx.obj`. Both images register the empty `cl_language` callback at 0x100bf7e0. Its 16-byte slot explains why most of the early drift was 272 bytes. The eight table pointers match literally, although the table itself is eight bytes late.

Checking the sign of the fixed-array index restores 32 bytes in the shadow cache. Its allocation, link and unlink methods match literally. Computing the squared weights separately and placing the ambient cube helper before `FastRejectLightSource` restores the next 16 bytes. The cube helper starts at 0x101d1bf0 and still differs in 73 of 513 bytes outside relocations.

The startup text height and loose-material check restore 240 bytes. All 14 startup functions match individually outside relocations, but their order differs. The Workshop initialization result check restores 16 bytes, placing the first app framework constructor at 0x10247840.

The first four refreshed VGUI members supplied the missing sizing overrides from `1ea9581cd`. That left the old `IsDataChanged` in six derived virtual tables while `TextEntry` itself used `HasDataChanged`. The duplicate accessor added 16 bytes. Refreshing the objects that own those tables removes the old copy. All seven tables now point to 0x100cb7f0. The four sizing methods match literally at their retail addresses.

The final link still has 82,030 raw differences in the range `[0x101054f0, 0x1011a780)`, starting at `DrawOpaqueBrushModel`. Many functions there start 16 bytes early. The offsets agree again after `StudioSetupLighting`. The raw .text SHA-256 was `f22ced3f36fb53ece9820b76c4093d401e61fa4b6d470bd6918ac7822a3d06d0`.

To repeat the scoped link, use the integration 12 FC Release flags with /Z7 and the response file for the previous voice, session and Workshop order. Compile the following objects separately.

* Add `/DBMS_WIN32` to the engine flags. Recompile `voice`, `cl_main`, `r_efx`, `shadowmgr`, `lightcache`, `startupscreen` and `CBlackMesaWorkshopClient`. I used the cached audio and client precompiled headers for voice and cl_main. I omitted /Yu and /Fp for shadowmgr so it reads the changed fixed-memory template.
* For the VGUI refresh, also compile `cl_texturelistpanel` without /Yu or /Fp. Recreate a private `vgui_controls.lib` in the logged member order. Use the original library flags and replace only `TextEntry`, `Button`, `Frame`, `Label`, `ComboBox`, `FileOpenDialog`, `TreeView` and `BuildModeDialog` with fresh objects.
* Keep the previous session object. Run the checks above with the new voice object and require `va == target` for every voice callback. For a clean build, recreate the precompiled headers with the project flags. The Win32 builder now defines `BMS_WIN32` for the engine and client together.

## Win32 brush rendering and engine helper order

Starting at `4b456377e`, I relinked the retained engine against depot 362894 build 26713286. These are scoped links. The full ledgers are unchanged.

| Scoped link | Whole-file differences | Raw .text differences | Differences in [0x101054f0, 0x1011a780) |
|---|---:|---:|---:|
| Retained engine | 536,032 | 158,518 | 82,030 |
| Rendering, wave cache and tier1 order | 319,406 | 43,279 | 501 |
| Plus mixer, startup and reliable temp entity order | 308,419 | 32,889 | 501 |
| Plus save reader and Workshop client order | 304,607 | 29,186 | 501 |

The final .text has the retail virtual size of 3,265,402 bytes and raw size of 3,265,536 bytes. Its raw SHA-256 is `7e3d90b3f4cb6ecd3fdce26b8e49b1d6198ce65d837f92d6a7568ef13c9e3538`.

Initializing the surface index before mesh construction and testing the four depth modes together makes VC12 keep zero in EBX through material setup. The 1,956-byte `DrawOpaqueBrushModel` now ends in the correct alignment slot. Scaling the ambient color into a temporary vector shortens `StudioSetupLighting` to 4,665 bytes at 0x10119540. The next routine still starts at 0x1011a780. Both bodies match outside COFF relocation fields, with 14 and 11 raw differences respectively.

The helper names under `BMS_WIN32` control VC12's function order. The retail texture and normal builder starts at 0x10104780 and the texture-only builder at 0x101048a0. The depth fill with normals follows the ordinary depth fill. Reading the normal index after writing the position restores the inner loop. All 180 linked functions checked in `gl_rsurf.obj` match in place outside relocations.

Of 241 distinct function starts in the rendering range, 130 match literally and 239 match outside COFF relocation fields. Of the 501 differing bytes, 437 are in those fields. The remaining 60 bytes in `DrawStaticPropArrayFast` and four in `StaticPropColorMeshCallback` differ in instruction scheduling and loop addressing. The callback now advances through the color components and adds the fourth component's comparison result directly to the count.

Requesting the existing `_CreateInterface` export before the engine objects makes LINK extract `interface.obj` before `strtools.obj` from tier1. This reduces raw differences in [0x10270d90, 0x10273260) from 9,271 to 21. The wave cache method keeps its virtual slot. It starts at 0x1008b2a0, putting 103 following functions back at retail addresses. All 146 linked wave source functions match outside relocations. The helper names reflect inferred order and behavior. The retail DLL does not establish their original spelling.

All 12,001 previously literal map entries checked still match at the same address through the next distinct function start. One already differing interval regressed. The CRT `__cenvarg` interval has nine raw differences, up from seven. The reference at 0x103159f6 points to the same "=" string at 0x103c0800 instead of 0x103c07f8. The four VGUI sizing methods and the three shadow cache methods remain literal. All 177 JPEG bodies still match literally in place. The five voice and eight session addresses and matches are unchanged, with 17 and 15 raw differences respectively.

### Repeat the scoped check

Use the previous refresh link as the baseline. Keep its libraries, including the refreshed VGUI archive, and retain its voice and session objects. Use the integration 12 FC Release engine flags with /Z7 and /DBMS_WIN32 in a private Jenkins tree. Keep the project-relative Release output paths for precompiled headers and objects.

1. Recreate the audio, render and client precompiled headers. Replace their three objects in the response file.
2. Recompile `snd_wave_source`, `snd_dma`, `gl_rsurf`, `l_studio` and `cl_main` with their project headers. Also recompile `CBlackMesaWorkshopBase`, `CBlackMesaWorkshopClient`, `startupscreen` and `vengineserver_impl` with their logged flags.
3. Replace those nine objects in place and add `/INCLUDE:_CreateInterface` before the first object. The scoped link issued 78 LNK4206 warnings because retained objects still reference earlier precompiled debug types. The resulting PDB omits debug information for those objects.
4. Run the JPEG, voice and session checks above. For the rendering counts, group map entries by function address in the half-open range. Resolve each body by owner and symbol in its COFF object, including aliases at the same address. Compare the unmodified linked bytes to retail at that address first. Then clear only the object's relocation fields on both sides and require the linked body to agree with the compiled body before counting a match.

All 59 win9 tests passed. With includes stripped, the preprocessed tokens in all 11 changed C++ files and headers agree with the parent under Scout, Darwin and ordinary VC12 x86 defines. This check did not build or run those platforms.

## Win32 engine with consistent precompiled headers

I compared the scoped link from `2524cbc85` with depot 362894 build 26713286 and kept its libraries and link order. Rebuilding the three precompiled headers and their consumers eliminated all 78 LNK4206 warnings. With /Z7 and /DEBUG still enabled, the PDB grew from 30,740,480 to 35,663,872 bytes on the first rebuild.

| Scoped engine link | Whole-file differences | Raw .text differences | Differences in [0x101054f0, 0x1011a780) | Previously literal map entries lost |
|---|---:|---:|---:|---:|
| Retained link | 304,607 | 29,186 | 501 | 0 |
| Consistent headers, unchanged source | 300,617 | 24,880 | 374 | 1,490 |
| Client method order, mixer globals and net_time | 291,910 | 16,393 | 314 | 26 |
| Command, host and audio globals | 284,388 | 13,382 | 240 | 0 |
| Cvar table, mixer methods and Workshop order | 279,562 | 11,036 | 235 | 0 |

Recompiling `shadowmgr` with its project header moved later zero-initialized data eight bytes earlier. A control link without that header reduced the 1,490 losses to 16. The final build keeps the header. Declaring `net_error` before `net_time` changes VC12's alignment of the double and restores downstream addresses. The command filters, host flags and mixer variables account for other misplaced references. Seven retail references to the channel count point to an initial value of 64. Eleven references to the Steam voice flag point to true. The Win32 initializers now agree. The variables still start 4 and 20 bytes early respectively.

All 163 `CEngineClient` table entries match at 0x10329b18. Counting from one, slot 151 jumps to `Steam3Client` and slot 152 returns with 12 bytes of stack cleanup. The three unsigned arguments are placeholders. The DLL establishes the stack size and function order but leaves the parameter types and original names unknown. The mixer lookup checks for a null channel and uses the Windows path separator. Both mixer tables match at 0x10320dd8 and 0x10320df4. The channel slots return position, sample count, duration and sample rate in that order. Moving the empty Workshop update after the preview download restores the first socket thunk at 0x102477b2. All 13 Workshop table pointers match at 0x10333f20. The Workshop range [0x10246d60, 0x10247840) fell from 369 differences to 31.

The final link keeps all 13,361 literal map entries and all 44,840 exact HIGHLOW fields from the retained link. It has 16,217 literal entries, measured to the next distinct function address. All 177 JPEG functions match literally. All five voice and eight session functions match at their original addresses outside COFF relocations, with 12 and 13 raw differences respectively. The rendering range has 239 of 241 matching bodies outside relocations. Of 11,036 raw .text differences, 10,186 lie in shared HIGHLOW fields. References into [0x109f0000, 0x10a10000) alone account for 2,428 differing bytes with targets eight bytes late.

The earlier increase from seven to nine differences in `__cenvarg` comes from the pooled "=" string in VGUI's `Panel.obj`. At 0x103c07f8 the engine puts "9" and "R" before "=". Retail puts them after "RequestFocus". Both layouts meet at the Panel table at 0x103c089c. Before the tier1 reorder this pool started eight bytes early, so the pointer at 0x103159f6 happened to match. This remains the only previously exact HIGHLOW field lost against the older VGUI refresh. The CRT and VGUI archive are unchanged.

To repeat the link, use the preceding response file and integration 12 FC Release flags with /DBMS_WIN32. In a private engine Release directory rebuild the audio, client and render header creators and all 85 consumers, including `cl_texturelistpanel` and `shadowmgr`. Recompile `CBlackMesaWorkshopBase`, `CBlackMesaWorkshopClient`, `startupscreen`, `vengineserver_impl`, `EngineMixerClient`, `cmd`, `cvar`, `host`, `host_cmd`, `net_ws` and `sys_getmodes`. Replace these 99 objects in place. Keep the server header group together. Run the preceding byte checks and compare HIGHLOW values at the intersection of the two .text relocation sets.

The final raw .text SHA-256 was `85a8fde1cd1f84b43fa60e4e62a02f83f1271b61a9bc1a52f507c5585af27d94`. All 59 win9 tests passed. With includes stripped, the changed sources preprocess to the same tokens as the parent under Linux, Darwin and ordinary VC12 x86 defines. Other platforms were not built. The full ledgers are unchanged.

## Win32 engine archive refresh and global order

I started from the consistent-header link at `ee277bfca` and compared scoped links with depot 362894 build 26713286. The full ledgers are unchanged. Each row includes the changes above it. The HIGHLOW byte count uses only sites in both .text relocation sets. The literal count uses map symbols through the next distinct function address.

| Scoped link | Whole-file differences | Raw .text differences | Differing HIGHLOW bytes | Exact HIGHLOW fields | Literal map entries |
|---|---:|---:|---:|---:|---:|
| Verified baseline | 279,562 | 11,036 | 10,186 | 56,639 | 16,217 |
| Fresh mathlib, interfaces and Panel members | 276,405 | 8,082 | 7,267 | 59,475 | 16,933 |
| DirectSound GUID order | 133,432 | 7,405 | 6,590 | 59,985 | 17,223 |
| Model and Steam string order | 97,615 | 5,724 | 4,909 | 61,497 | 17,779 |
| Render globals and map filename | 96,543 | 4,677 | 3,862 | 62,464 | 18,058 |
| Microphone clock | 96,289 | 4,423 | 3,608 | 62,616 | 18,095 |
| Client DLL globals | 96,007 | 4,141 | 3,326 | 62,898 | 18,219 |
| DSP IDs, effect arrays and mixer diagnostics | 95,226 | 3,360 | 2,545 | 63,267 | 18,263 |

Rebuilding the existing mathlib source put `SinCosTable` at 0x109ee1a0, `vec3_origin` at 0x109ee5a4 and the private initialization flag after `vec3_angle`. I tracked the 2,364 baseline HIGHLOW sites whose values in [0x109f0000, 0x10a10000) exceeded retail by eight. All 2,428 differing bytes at those sites now match.

The 160 bytes of Panel strings at 0x103c07f8 match literally. The pool begins with "=" and ends with "RequestFocus", "9" and "R". The 967-byte `__cenvarg` interval now matches, including the reference at 0x103159f6. The RTTI pointer at 0x103c0898 still differs in two bytes. The Panel table starts at 0x103c089c.

Sorting `dxguid.lib` with the engine project references places the three DirectSound GUIDs at 0x103b9918, 0x103b9928 and 0x103b9938. Moving the parallax filename helper alone shifted later strings and lost literal matches. Pairing it with the Steam registration, callback and Workshop order puts `maps/%s.pcv` at 0x10345078, the Steam log prefix at 0x1034cc64 and `subscribed_file_ids.txt` at 0x1034d250.

The BSP data maps precede the model loader pointer at 0x103f94c0. The map load counter, 128-byte filename and hunk flag start at 0x108ec67c, 0x108ec680 and 0x108ec700. The microphone clock at 0x1045cc70 precedes the voice codec handle at 0x104782d0. Early declarations in the client header put the factory at 0x1047ac88 and the Workshop importer at 0x1047acb8.

Moving the processor ID declarations out of the audio precompiled header keeps the delay lines together. The room ID follows the automatic ID at 0x1042ed44. The five other IDs start at 0x10439d48. Declaring the chorus and amplifier arrays there places them before `dsp_room` at 0x1043b760. Making the arrays file-local instead moved the console variables and lost 371 exact HIGHLOW fields. The final link keeps external linkage. All 212 DSP and 85 mixer bodies checked match outside COFF relocations.

### Client compatibility

The music manager now includes `engine/IEngineMixer.h`. Its private Win32 names described the count and duration slots as sample rate and playback rate. Retail `ComputeTimeToNextMeasure` at 0x1022c8e0 checks validity at byte offset 20, reads sample count at 8 and position at 4, then multiplies absolute position divided by sample count by duration at 12. It does not read the rate at 16. Lookup by name and release use mixer client offsets 8 and 12. The client factory still requests `IEngineMixerClient001`.

I compiled the two client objects before and after the change with the integration 12 FB Release flags, /DBMS_WIN32 and the same private client precompiled header. All 118 music functions and 253 client interface functions retained their raw COFF code and relocation records. Matching against retail `bms/bin/client.dll` with only the recorded relocation fields excluded gave one hit each for the measure calculation, shutdown at 0x1022d680, play at 0x1022d9f0, restore at 0x1022dd90, stop at 0x1022eb50, `CHLClient::Init` at 0x100f2770 and `OnRenderStart` at 0x100f3530. The last calls offset 0x260, one-based slot 153, through the light update wrapper. Slots 151 and 152 still jump to `Steam3Client` and return with 12 bytes of stack cleanup respectively. The client check establishes no further parameter types. I did not link a full client.

### Repeat the scoped link

1. Start from the preceding verified response file. In private copies of the integration 12 FC Release archives, rebuild `mathlib_base` with ordinary mathlib flags, `interfaces` and VGUI `Panel` from the checkout. Keep the logged member order and the eight earlier VGUI replacements. Keep `dsound.lib` explicit and put `dxguid.lib` between `dmxloader.lib` and `interfaces.lib`.
2. Use /Z7 and /DBMS_WIN32 for the engine. Recreate the audio, render and client precompiled headers and compile their 22, 26 and 37 consumers respectively. Replace the creators and consumers together. Recompile `staticpropmgr` and `sv_steamauth` with their logged flags. Keep the server header group intact. Link with /DEBUG. The link had no LNK4206 warnings. The two existing DirectSound macro redefinition warnings remain.
3. Repeat the preceding interval, shared HIGHLOW, COFF and JPEG checks. Compare the original addresses and bytes of every baseline literal interval and exact HIGHLOW site against the new DLL. Both loss counts were zero. The shared set contains 65,280 sites. The raw .text SHA-256 is `eadadb396c3ed90aac24a763d2aec9aaddd586da2389d66f9e05f64786814a67` with virtual size 3,265,402 and raw size 3,265,536.

All 177 JPEG bodies and five voice callbacks match literally in place. All eight session functions match in place outside relocations with 13 raw differences. The six channel, four mixer client, 163 engine client and 13 Workshop table pointers match at their previous retail addresses. The rendering range has 119 raw differences, down from 235. Of 241 bodies, 218 match literally and 239 match outside relocations. The two remaining bodies still differ by 60 and four bytes. References into [0x10310000, 0x10320000) account for 687 of the remaining 2,545 differing HIGHLOW bytes. Another 815 differing bytes lie outside shared HIGHLOW fields.

All 60 win9 tests passed. I compared preprocessed tokens under Scout, Darwin and ordinary VC12 x86 defines, expanding the new Steam includes and mixer header and omitting unrelated includes. For the client factory comparison I supplied the same mixer declarations on both sides and allowed the redundant `class` keyword on the old pointer. The tokens agreed. I did not build those platforms.

## Win32 engine imports, instruction order and audio state

The scoped link from `3a4b6a407` had 3,360 differing .text bytes against depot 362894 build 26713286. The new link has 835. Both images use 3,265,402 virtual and 3,265,536 raw bytes of .text. The new raw SHA-256 is `5437efe900599df73889e9dab808d2fb81accdfc9ad0e4d9e0cf80c23c251e1e`.

| Cumulative link | Whole-file differences | Raw .text differences | Differing shared HIGHLOW bytes | Exact HIGHLOW fields | Literal map entries |
|---|---:|---:|---:|---:|---:|
| Archive refresh baseline | 95,226 | 3,360 | 2,545 | 63,267 | 18,263 |
| Frame sync, tags, window, decals and ListViewPanel | 94,909 | 3,047 | 2,545 | 63,269 | 18,268 |
| Client declarations and engine VGUI | 94,662 | 2,808 | 2,503 | 63,292 | 18,280 |
| Dynamic depth cases and engine globals | 94,285 | 2,471 | 2,170 | 63,590 | 18,393 |
| RPC imports in the engine's tier1 archive | 93,585 | 1,786 | 1,485 | 64,211 | 18,699 |
| Steam shutdown declaration and save globals | 93,495 | 1,716 | 1,415 | 64,281 | 18,727 |
| Client and channel RTTI, snapshot and wave cache | 59,848 | 1,502 | 1,201 | 64,424 | 18,795 |
| DSP parameter tables | 58,494 | 1,390 | 1,089 | 64,524 | 18,838 |
| Playback state, empty tag and world lights | 58,218 | 1,048 | 828 | 64,664 | 18,892 |
| Background saves and startup artwork | 57,288 | 835 | 615 | 64,790 | 18,932 |

All 18,263 baseline literal entries still match at their original addresses through the next distinct function start. All 63,267 previously exact HIGHLOW fields still match. The final .text relocation sets agree at all 65,285 locations. The baseline shared 65,280 locations with retail.

### Imports and data targets

All 687 differing bytes targeting [0x10310000, 0x10320000) came from imports. The baseline had the right DLL and symbol or ordinal at each call site, but 186 of 432 import slots had moved. The librarian in `tier1.vpc` includes `Rpcrt4.lib`. Adding another copy to the engine link did not reproduce the archive's extraction order. In the private combined archive, `uniqueid.obj` picks up `UuidToStringA` and `RpcStringFreeA` on the tier1 pass. The explicit RPC library still supplies `UuidCreate` for the engine. This fixed 685 bytes. Declaring `SteamGameServer_Shutdown` with the existing SDK declaration before `SteamInternal_GameServer_Init` fixed the last two. All 4,576 import references and all 5,889 HIGHLOW targets in the range now match.

The playback counters at 0x10408288 and 0x1040828c have external linkage on Win32. The active channel list starts at 0x104082b8, the mix thread handle at 0x104083c0 and the sample clock at 0x10420c18. All 16 references to the clock and 23 to the channel list match. The first header rebuild displaced the DSP arrays and lost 256 exact fields. Declaring the shared processor IDs and arrays before the envelope follower parameter table restored their order. The 3,220 bytes of DSP data at 0x103f7220 and all 212 DSP and 85 mixer bodies match literally. All 36 references to `wavedatacache` at 0x103f7ee0 and 68 to `saverestore` at 0x103fb8f8 match.

The engine assigns `g_pFileSystem` from `g_pFullFileSystem` during initialization. Retail reads the latter at 0x109edfd4 for six save header operations and eleven background chapter operations. Six startup artwork operations read the former at 0x10979fe4. All 1,041 references to these two pointers now match. Moving the existing commands and layer helpers into conditional includes restores the 576-byte string block at 0x10335130 and 256 bytes at 0x10365690. The ranges [0x100c0580, 0x100c0ac0) and [0x100c34f0, 0x100c3a70) now match literally.

### Code and interface checks

* The 320 bytes at 0x1005c580 include the frame sync exception handler at 0x1005c630. The next frame offset is local to the extended check. The 176 bytes of `UpdateTags` at 0x10172da0 include the call through offset 0x54 after fetching the tag string. Both intervals match.
* At 0x10224da0 the game detaches from the window at 0x102248a0 and tail calls the attach routine at 0x10224320. The VGUI getter at 0x1023b2a0 reads the byte at offset 0xb5. Its Win32 name reflects the observed function order. The old spelling remains a forwarding method. The 19 game, 46 engine VGUI and 237 list view table entries match at 0x10368064, 0x1036e8d8 and 0x103cc114.
* In `Shader_DrawDynamicChain`, mode 4 reaches the G-buffer builder at 0x10109cc0. Modes 5 and 6 reach the texture and normal builder at 0x10109b80. All 1,136 bytes at 0x1010be90 match. The version-zero world light conversion writes a new hunk allocation separate from the input lump. Marking the output pointer `RESTRICT` fixed 81 bytes and the full 928-byte interval at 0x1012a460 now matches.
* The retail RTTI hierarchy at 0x103e6ae0 contains only `CEngineClient` and `IVEngineClient`. Win32 keeps `IVEngineClient013` as a type alias. The 163 client slots match at 0x10329b18. The six channel, four mixer client and 13 Workshop pointers also match at their previous addresses. Rebuilding the FB client header and the two mixer consumers retained the code and COFF relocations of all 118 music and 253 client interface functions. The seven retail matches from the previous check remain, including the call through offset 0x260.

The rendering range has 105 raw differences, down from 119. Of 241 bodies, 222 match literally and 239 match outside COFF relocations. All 177 JPEG bodies and five voice callbacks remain literal. The eight session functions still match outside relocations with 13 raw differences.

Of the 835 remaining code bytes, 615 are in shared HIGHLOW fields. These include 135 bytes with targets 24 bytes late in the 0x103f0000 block and 25 references to `audiosourcecache` four bytes early. The other 220 bytes span seven functions.

| Function | Address | Differing bytes outside shared HIGHLOW fields |
|---|---|---:|
| EvaluateAmbientCube | 0x101d1bf0 | 73 |
| DrawStaticPropArrayFast | 0x10115080 | 60 |
| IntersectRayWithBoxBrush | 0x10189580 | 46 |
| DispInfo_ClearDecalFlags | 0x100f11e0 | 19 |
| Mod_LoadVertNormals | 0x1012a010 | 16 |
| StaticPropColorMeshCallback | 0x10118fc0 | 4 |
| S_Update | 0x10070180 | 2 |

### Repeat the scoped link

1. Keep the preceding response file and inputs read-only. Rebuild `ListViewPanel` in a private VGUI archive with the previous replacements and member order. Run the VC12 librarian with the original tier1 archive followed by `Rpcrt4.lib` and a private `tier1.lib` output. Replace both archives in place in the new response file. Retain the explicit RPC library.
2. Use the integration 12 FC Release flags with /Z7 and /DBMS_WIN32. Recreate the audio and client precompiled headers and all 22 and 37 consumers respectively. Use the matching retained render header for `disp_interface`, `gl_rsurf` and `modelloader`. Recompile `MPAHeader`, `baseserver`, `host`, `host_saverestore`, `net_chan`, `startupscreen`, `sv_steamauth`, `sys_dll`, `sys_dll2` and `sys_mainwind`. Keep the remaining groups and object order. Link with /DEBUG.
3. Repeat the preceding interval, JPEG, COFF, interface and client checks. Compare imports by address, DLL and symbol or ordinal at every shared code relocation pointing into either import table. For each image use its own sorted distinct map starts to measure literal intervals. Check the original literal intervals separately against the new image.

The link emitted no LNK4206 warnings. The librarian reported LNK4221 for `newbitbuf.obj`. The compiles reported the two DirectSound macro redefinitions and C4127 in the Steam SDK header. All 61 win9 tests passed. Preprocessed tokens agreed with the parent under Scout and Darwin with SDL and ordinary VC12 x86 defines, expanding the local inline files and omitting unrelated includes. I did not build those platforms, link a full client or run the game. The full ledgers are unchanged.

## Win32 ambient lighting, RTTI and data order

Starting at `8d3f1ec6f`, the scoped VC12 link reduced the raw .text difference against depot 362894 build 26713286 from 835 bytes to 261. The section still has 3,265,402 virtual bytes and 3,265,536 raw bytes. Its raw SHA-256 is `36ddf263efd48c01ff5bcf6ac8b50b52c205ce740990ddac593ed5d6ac1d35b5`.

| Cumulative link | Whole-file differences | Raw .text differences | Differing shared HIGHLOW bytes | Exact HIGHLOW fields | Literal map entries |
|---|---:|---:|---:|---:|---:|
| Previous engine link | 57,288 | 835 | 615 | 64,790 | 18,932 |
| Session, music, commands, system globals and VGUI RTTI | 16,700 | 495 | 275 | 65,062 | 19,099 |
| Ambient cube, campaign debug output and VTF | 16,331 | 377 | 230 | 65,097 | 19,108 |
| Render declarations, allocation labels and Workshop | 15,176 | 287 | 140 | 65,168 | 19,141 |
| Client slot and campaign vtables | 14,727 | 270 | 123 | 65,181 | 19,153 |
| Recompiled matrix and ConVar members | 14,718 | 261 | 114 | 65,184 | 19,155 |

### Instruction differences

In `EvaluateAmbientCube`, spelling out the two X comparisons and keeping `Max` and `Min` for Y and Z gives VC12 the retail instruction order. Using the helpers on all three axes differed by 73 bytes. Using comparisons throughout differed by 34. The complete 528-byte interval at 0x101d1bf0 now matches through the start of `FastRejectLightSource`.

The remaining 147 bytes outside shared HIGHLOW fields are in six functions. The source trials changed expression order, local lifetimes, vector loads, indexing and mask operands. None improved these intervals without other differences.

| Function | Address | Bytes | Observed difference |
|---|---|---:|---|
| DrawStaticPropArrayFast | 0x10115080 | 60 | The first cube sum adds X before Y and Z. Retail adds X last. |
| IntersectRayWithBoxBrush | 0x10189580 | 46 | XMM6 and XMM7 trade places. |
| DispInfo_ClearDecalFlags | 0x100f11e0 | 19 | The loop assigns EAX, ECX and EDX differently. |
| Mod_LoadVertNormals | 0x1012a010 | 16 | EAX and ECX trade places. |
| StaticPropColorMeshCallback | 0x10118fc0 | 4 | The pointer base, displacements and operand order differ. |
| S_Update | 0x10070180 | 2 | The mask operation differs. |

### Data and archive order

The older VGUI objects supplied an extra 28-byte base class descriptor for `IForceVirtualInheritancePanel` at 0x103eacac. Its attributes were 0x50. The existing Win32 declaration in `Panel.h` produces the private virtual base descriptor at 0x103e71f0 with attributes 0x5d. Recompiling the stale contributors left 735 base descriptors, 655 complete object locators and 682 class hierarchies, matching retail. This also corrected the 24-byte shift in the aligned exception data. The .rdata virtual size now matches at 0xd70d0.

The session lookup precedes the manager declarations. All eight session functions now match across 613 bytes. Moving the Workshop helpers to their Win32 definition order fixed all 31 differences in [0x10246d60, 0x10247840). The render header places `g_pToolBSPTree` at 0x103f9310, followed by the leaf count and flat color. The dynamic and static allocation labels now start at 0x10342374 and 0x10342390. Rebuilding VTF placed the base header data map at 0x103ff8fc. The existing matrix pivot threshold and vector angle conversion in the checkout fixed the last nine bytes in the archive refresh.

Of the 114 remaining HIGHLOW bytes, 40 refer to save data maps, 31 to audio cache state, 20 to mathlib state, 11 to the video interface, 10 to language tables and two to world enumerator vtables. The save header trial displaced all 68 previously correct references to `saverestore`. The audio header trials either retained the wrong cache pointer or moved the flush counter. The final link keeps the original save and audio headers.

### Repeat the scoped link

1. Start with the previous `menus.rsp` and preserve its object and archive order. Use private copies and the logged integration 12 FC Release flags. Keep /Z7 and /DBMS_WIN32 for engine sources. Rebuild the render precompiled header and all 26 consumers, including `shadowmgr`. Use the previous matching audio and client headers for `snd_dma` and `cl_sessionmanager`.
2. Recompile both Workshop sources, `cmd`, `gametype`, `language`, `lightcache` and `sys_dll`. Refresh `bugreporter`, `vgui_askconnectpanel`, `vgui_basebudgetpanel`, `vgui_budgetbargraphpanel`, `vgui_budgethistorypanel` and `vgui_budgetpanelshared` against the current panel header.
3. Keep the earlier VGUI replacements. Rebuild the linked members that still supplied the public virtual base descriptor. In matsys_controls these were `curveeditorpanel` and `proceduraltexturepanel`. Recompile these 35 vgui_controls members.

   `AnimatingImagePanel`, `AnimationController`, `BitmapImagePanel`, `CheckButton`, `CircularProgressBar`, `CvarToggleCheckButton`, `DirectorySelectDialog`, `Divider`, `EditablePanel`, `ExpandButton`, `GraphPanel`, `ImagePanel`, `InputDialog`, `ListPanel`, `ListViewItem`, `Menu`, `MenuBar`, `MenuButton`, `MenuItem`, `MessageBox`, `PanelListPanel`, `ProgressBar`, `PropertyDialog`, `PropertyPage`, `PropertySheet`, `RadioButton`, `RichText`, `ScalableImagePanel`, `ScrollBar`, `ScrollBarSlider`, `Slider`, `ToggleButton`, `ToolWindow`, `TreeViewListControl` and `URLLabel`.

4. Recompile `vtf`, `vmatrix` and `convar` in their respective archives with the logged library flags and member order. Retain the previous `mathlib_base`. Combine the new tier1 archive with `Rpcrt4.lib` as before. Substitute the private archives in the response file and link with /DEBUG.

### Verification

All 19,212 map entries retained their addresses. The check compared all 18,932 previous literal intervals at their original addresses and all 64,790 previously exact HIGHLOW values. None regressed. The relocation sets agree at all 65,285 sites. All 432 import slots, 4,576 import references and 5,889 targets in [0x10310000, 0x10320000) still match. The channel, mixer client, engine client, Workshop, game, engine VGUI and list view tables retain their 6, 4, 163, 13, 19, 46 and 237 exact entries respectively.

The rendering range dropped from 105 to 64 raw differences. Of 241 bodies, 239 match literally and the same 239 match outside COFF relocations. All 177 JPEG bodies, five voice callbacks, 212 DSP functions and 85 mixer functions remain literal.

The link emitted no LNK4206. The librarian reported LNK4221 for `newbitbuf.obj`. Compiles reported C4189 in RichText, C4355 in Workshop, C4800 in gl_lightmap and C4389 in l_studio. All 61 win9 tests passed. The edited sources retained the parent tokens and include order under Scout, Darwin and ordinary VC12 x86 defines after expanding local inline files and treating other includes as references. This check did not build those platforms. No full build or game run was performed. The full ledgers are unchanged.

## Win32 engine relocation targets and three instruction matches

The scoped VC12 link started at `557636591` with the preceding `final.rsp`. All 65,285 .text HIGHLOW sites now have the retail addresses and values. The 101 corrections account for all 114 differing address bytes. The remaining 95 code bytes are outside relocations. The raw .text SHA-256 is `8096296ad8b5363f545c8cfc3e7c6e2ccdc0b5da812b7122bf0669fe7f7dee2a`.

| Cumulative link | Whole-file differences | Raw .text differences | Differing HIGHLOW bytes | Literal map intervals |
|---|---:|---:|---:|---:|
| Previous `final` | 14,718 | 261 | 114 | 19,155 |
| `pinned`, data and declaration order | 10,976 | 147 | 0 | 19,205 |
| `meshreal`, color mesh stride | 10,972 | 143 | 0 | 19,206 |
| `pass2`, channel index and collision interval | 10,924 | 95 | 0 | 19,208 |

### Data layout

| Original differing address bytes | Source change and linked result |
|---:|---|
| 40 | Declare `GAME_HEADER` after `host_cmd.h` and include `gl_model_private.h` before `cdll_int.h`. The order is `decallist_t` at 0x103fb8c8, `levellist_t` at 0x103fb8e0, `saverestore` at 0x103fb8f8, `GAME_HEADER` at 0x103fb8fc and `musicsave_t` at 0x103fb914. All 68 references to `saverestore` still match. |
| 31 | Declare the audio cache handle before the cached info and define `Get` after the cache interface. Include the source header before the channels header in the audio PCH. The 15 flush counter references at 0x103f7f68, six type references at 0x103f7f6c and 25 cache pointer references at 0x103f7f70 all match. |
| 20 | Use the existing StudioRender math variant for the engine. `s_bMathlibInitialized` precedes `vec3_origin` at 0x109ee5a2 and 0x109ee5a4. `lastExponent` is at 0x109ee5bc and the CPU flags start at 0x109ee5c0. |
| 11 | Declare `g_pVideo` after the network interface in the engine's interfaces archive. The video pointer is at 0x109ee058. |
| 10 | Declare the language count before the table, check its length at compile time and include the allocation debug wrappers after the table. The supported languages and `s_LanguageNames` start at 0x1035d870 and 0x1035d8f0. |
| 2 | Define `CTouchLinks_ClientSide` before `CTriggerMoved`. Their vtables start at 0x1036945c and 0x10369468. A forward declaration alone left both addresses wrong. |

The render PCH forward declarations, the position of `SVC_SetPauseTimed` and the earlier `inetmessage.h` include in `EngineSoundServer` restored RTTI order. The private archive keys `mathlib_studio` and `interfaces_engine` keep the engine's choices out of the default math and interfaces archives.

Two rejected links illustrate why the previous exact fields need separate checks. Moving the language table to an early inline file displaced it by eight bytes and moved `lightcache_maxmiss` back four bytes. A later link fixed all original targets but lost 40 previously correct fields and 26 literal intervals. Declaring `total_channels` before the audio source header recovered 18 fields in `snd_dma`. Grouping the Portal and HL2 demo flags recovered the other 22 in `cl_main`, including references to the active lights.

### Instruction changes and unsuccessful trials

* `StaticPropColorMeshCallback` now indexes the fourth component with the vertex's component count as the stride. This fixed four bytes. Unsigned loop counters changed the signed branches and still missed one or two bytes.
* `S_Update` shares one signed channel index across the full and round-robin loops. This fixed two bytes in the mask calculation. Initializing it before the mask and omitting the loop initializer instead raised the difference to 29. Reordering the mask operands alone did not help.
* `IntersectRayWithBoxBrush` gives the epsilon-expanded first exit and last entry their own scope. This fixed all 46 bytes involving XMM6 and XMM7. Reordering the initial SIMD calculations or separating the axis times alone left the registers swapped.

| Remaining function | Address | Differing bytes | Evidence from disassembly and COFF probes |
|---|---|---:|---|
| `DrawStaticPropArrayFast` | 0x10115080 | 60 | Retail adds Y and Z before X for the first decal ambient vector and reverses the X operands. Component temporaries, vector helpers, pointer walks, loop peeling and changes to the state or index scope all tied or worsened the result. |
| `DispInfo_ClearDecalFlags` | 0x100f11e0 | 19 | Retail uses EAX for the outer index, ECX for the decal and EDX for the sentinel and scaled offset. Moving the handle, sentinel or flag mask, changing the loop form and caching the count did not recover that allocation. |
| `Mod_LoadVertNormals` | 0x1012a010 | 16 | Retail uses ECX for the advancing normal pointer and EAX for the rounding index. Sharing or separating the component indices, changing pointer and reference lifetimes, and factoring the rounding expression left at least 16 bytes different. |

### Whole-file accounting

Counts compare the unmodified files at fixed offsets, including the length difference. The unsigned DLL has 4,476,416 bytes and SHA-256 `8071f40af730c5dbc540c3eaf53b472a5eb78220ed73ece25c7d07f10fb4517f`. Retail has 4,486,760 bytes.

| Region | Differing bytes | Attribution |
|---|---:|---|
| PE headers | 426 | The Rich build records differ. The NT headers start at 0x148 locally and 0x150 in retail. Comparing the 448 bytes from each NT signature separately leaves four timestamp bytes, three checksum bytes and four certificate directory bytes. This diagnostic does not change the raw count. |
| .text | 95 | The three instruction sequences above. |
| .rdata | 40 | Two debug timestamps contribute eight bytes, the RSDS GUID and age 17, and the export timestamp four. The `sys_dll2` compile date and time contribute nine. The type 12 debug record at 0x103e45e8 contributes two. Its five DWORDs are (76, 710, 698, 0, 0) locally and (76, 709, 697, 0, 0) in retail. |
| .data | 19 | Compiler-generated anonymous namespace suffixes in RTTI names. `GripPanel` and `CaptionGripPanel` in `Frame.obj` contribute 12 bytes and `ScrollBarButton` in `ScrollBar.obj` contributes seven. |
| .rsrc and .reloc | 0 | Both sections match literally. |
| Retail certificate | 10,344 | The Authenticode table runs from file offset 0x444e00 to the retail end of file. There is no other overlay. |
| Total | 10,924 | All five sections retain their virtual addresses, raw offsets, virtual and raw sizes, and characteristics. |

The raw data comparison still counts the build strings, feature counters and compiler-generated type names. No other table or initialized data bytes differ. No identity fields or certificate bytes were substituted.

### Repeat the scoped link and checks

1. Keep the previous `final.rsp` library and object order, /DEBUG and the integration 12 FC Release flags. Recompile `mathlib_base` with /DBMS_WIN_STUDIO_MATH and `interfaces.cpp` with /DBMS_WIN32. Recreate the private libraries in logged member order, retaining the previous `vmatrix` and other math members.
2. Use /Z7 and /DBMS_WIN32 for engine sources. Recreate the audio, client and render PCHs and their 22, 37 and 26 consumers respectively. Recompile `CBlackMesaWorkshopBase`, `EngineSoundClient`, `EngineSoundServer`, `cmodel`, `host`, `host_state`, `host_saverestore`, `language` and `world`. Keep the other objects and archives from the previous link.
3. Compare all 19,212 map entries by symbol, object and address. All retained their addresses. The last start has no following boundary. All 19,155 prior literal intervals and all 65,184 prior exact HIGHLOW fields survived. All 432 import slots match by address, DLL and name or ordinal. The 4,576 import references and 5,889 targets in [0x10310000, 0x10320000) match.
4. Check the channel, mixer client, engine client, Workshop, game, engine VGUI and list view tables at their previous addresses. Their 6, 4, 163, 13, 19, 46 and 237 entries match. The 528 bytes at 0x101d1bf0, eight session bodies, 177 JPEG bodies, five voice callbacks, 212 DSP and 85 mixer bodies remain literal. In [0x101054f0, 0x1011a780), 240 of 241 distinct rendering bodies match and the other has 60 differences.

The link emitted no LNK4206. All 63 win9 tests passed, including the private dependency and clean archive directory checks. The changed translation units and headers retained the parent tokens and include order under Scout, Darwin and ordinary VC12 x86 defines after expanding the local inline files and treating other includes as references. No full project build, other-platform build or game run was performed. The full ledgers are unchanged.

## Win32 decal traversal and ambient cube inputs

Starting at `97b97689c`, the scoped VC12 engine link reduced the raw .text difference against depot 362894 build 26713286 from 95 bytes to 53. The section has 3,265,402 virtual bytes and 3,265,536 raw bytes. Its SHA-256 is `50ec5e621e45bcdda21b427dcffb951b637d13804e90b6357766d372f7c46aef`.

| Scoped link | Whole-file differences | Raw .text differences | Literal map intervals |
|---|---:|---:|---:|
| Rebuilt baseline | 10,924 | 95 | 19,208 |
| Skip displacements with no decals | 10,905 | 76 | 19,209 |
| Bind both ambient cube inputs by reference | 10,882 | 53 | 19,209 |

### Instruction order

`DispInfo_ClearDecalFlags` now checks `m_FirstDecal` before declaring the traversal handle, as the adjacent batch loop does. A guard after the handle initialization left 19 differences. The earlier guard lets VC12 assign EAX to the displacement index, ECX to the decal and EDX to the sentinel and scaled offset. All 128 bytes at 0x100f11e0 match.

In `DrawStaticPropArrayFast`, binding the instance color and then the cached color to separate const references fixed 23 bytes. VC12 now loads the destination into EDX at 0x10115e99, where retail does. The first cube vector still differs in 37 bytes. VC12 loads cached X first and adds the instance X component, then loads instance Y and Z and adds the cached components. Retail starts with cached Y and Z and adds X last. The stores at 0x10115e9f and the rest of the function match. Swapping the operands after binding both references tied this result. Binding the cached color first increased the function size by 16 bytes.

`Mod_LoadVertNormals` still differs in 16 bytes at 0x1012a010. Retail advances the normal pointer in ECX and rounds components using EAX as the index. Inline helpers, separate loop guards, explicit curl components and equivalent length and normalization calls did not recover those registers. The checkout keeps the original function.

### Compiler trials

Disabling /Zo, compiling without a PCH under /Z7 or /Zi, and disabling /Gw and /Zc:inline together all retained the original three function bodies. The last combination emitted additional functions. /arch:SSE2 changed 12, 37 and 34 existing function bodies in `disp_interface`, `modelloader` and `l_studio` respectively. That probe used the SSE PCH and VC12 warned about the changed `_M_IX86_FP` definition. The final build uses the original options.

Recompiling the two VGUI sources with bare filenames, dot-relative paths or absolute Jenkins paths produced the same anonymous namespace suffixes. Removing /FC or replacing /Z7 with /Zi also retained `c378ce29` in Frame and `6bfc7e13` in ScrollBar. Retail uses `f188b5d9` and `69555f38`. The link keeps the previous VGUI archive and counts all 19 differing .data bytes.

### Reproduce the scoped result

1. Start with a private copy of the preceding `pass2.rsp`. Keep the retained render PCH, VC12 integration 12 FC Release flags, /Z7, /DBMS_WIN32 and /DEBUG. Rebuilding the three original translation units at `97b97689c` reproduced the previous raw .text SHA-256 of `8096296ad8b5363f545c8cfc3e7c6e2ccdc0b5da812b7122bf0669fe7f7dee2a`.
2. Compile the edited `disp_interface.cpp` and `l_studio.cpp` into a fresh directory. Substitute only those two object paths in the 339-line link response. The two objects contain 138 and 361 COFF functions respectively. Only the two target bodies changed. Their sizes remain 117 and 6,711 bytes and their COFF relocation records agree with the originals.
3. Compare the linked image with the one built using all three recompiled objects. Both produced the same raw .text, .data, .rsrc and .reloc. The two files differed by 24 bytes. The linker timestamps account for eight and the CodeView GUID for 16. The second unsigned DLL has SHA-256 `7177d11659a97d8b8fc58b48c969d8185cf2a458f4ac945ccff75101da0e489a`. The whole-file comparison with retail includes all metadata and the 10,344-byte retail certificate.

All 19,212 map entries kept their addresses. All 19,208 prior literal intervals and every previously matching .text byte survived. The new code differs from the baseline at 78 byte positions. Of these, 42 now match retail and 36 still differ. The rendering range retains 240 of 241 literal bodies. All 65,285 HIGHLOW locations and values, 432 import slots, 4,576 import references and 5,889 targets in [0x10310000, 0x10320000) match retail. The channel, mixer client, engine client, Workshop, game, engine VGUI and list view tables retain their 6, 4, 163, 13, 19, 46 and 237 matching entries. All five section layouts agree.

All 63 win9 tests passed. The two sources retained the parent tokens and include order under Scout, Darwin and ordinary VC12 x86 defines with local inline files expanded and other includes treated as references. The compile retained C4389 in `l_studio`. The link emitted no LNK4206. No client, other platform or full project build ran. The client mixer, full ledgers and retained inputs are unchanged.

## Buffer aliasing and component access trials

At `c674ba081` a private link replacing just `l_studio.obj` and `modelloader.obj` in the preceding 339-line response reproduced the raw .text SHA-256 of `50ec5e621e45bcdda21b427dcffb951b637d13804e90b6357766d372f7c46aef`. Use the same render PCH and flags as above. The link preserved all 19,209 literal intervals, 65,285 HIGHLOW sites and values, 432 imports, seven checked tables and 177 literal JPEG procedures.

I tried the world-light loader's separate input and output pointers with `RESTRICT`, keeping the pointer returned by `memcpy`, and separating the original normal from its curled value. Restricting only the input retained the 16 differing register bytes. Using the copy result introduced 22 more differences. For the decal sum, the `AsVector2D` and `Vector2DAdd` pattern from `gl_rsurf` left the first vector's 37 differences. Capturing just the cached Y and Z components before binding the instance color also failed to improve the result. These trials used private copies of the functions and compared the COFF bodies against an unchanged copy compiled alongside them. No engine edits survived. The [server order follow-up](windows-server-order.md#server-objects-before-the-navigation-mesh) uses separate link inputs.

## Win32 engine project inputs and compiler counts

At `2336db85b` I recompiled `l_studio.cpp` and `modelloader.cpp` with the retained render PCH, /Z7 and /DBMS_WIN32. The control link reproduced the 53 differing code bytes and raw .text SHA-256 `50ec5e621e45bcdda21b427dcffb951b637d13804e90b6357766d372f7c46aef`. All 361 COFF bodies in `l_studio.obj` and 387 in `modelloader.obj` kept their bytes and relocation records.

Two input changes together removed the last two differences in the compiler feature record. Either change alone moved the PE signature eight bytes earlier and increased whole-file differences. Counts below include the headers and the 10,344-byte retail certificate.

| Private engine link | PE signature offset | Header differences | .rdata differences | Whole-file differences |
|---|---:|---:|---:|---:|
| Control | 0x148 | 426 | 40 | 10,882 |
| Omit cl_null.obj | 0x140 | 458 | 38 | 10,912 |
| Steamworks 1.52 import library | 0x140 | 458 | 40 | 10,914 |
| Both changes | 0x148 | 426 | 38 | 10,880 |

The client PCH group in `engine.vpc` marks `cl_null.cpp` with `[$DEDICATED]`. The Win32 VPC reader joins the continued lines and applies the last condition to the entire group. That includes the dedicated stub in a client build even though its definitions require SWDS. Omitting it reduced the VC12 C++ count from 408 to the retail 407. The type 12 debug record at 0x103e45e8 now matches all five retail values (76, 709, 697, 0, 0).

The [Steamworks 1.52 x86 import library](https://github.com/rlabrecque/SteamworksSDK/blob/99411b13b18d6e7f275da62d5557fac34b52d330/redistributable_bin/steam_api.lib) supplies the same 24 Steam imports and hints as the locally generated archive. Its two linked import records bring the Rich counts for 221/40629 and 257/29918 to the retail four and two. The Rich records still differ for the assembler and older C++ inputs. The NT headers still start eight bytes before retail.

### Repeat the scoped comparison

Set `BMS_WIN_ENGINE_SDK` to the Steamworks 1.52 SDK root for the Win32 engine builder. It checks the SHA-256 of `redistributable_bin/steam_api.lib` against `9209583d27793c3533c873c593a4698b5f8938ff09e87aba816686dea682f603` and excludes the stub from compilation and linking. Leaving the variable unset preserves the previous build. Other projects keep their existing inputs.

For an incremental recheck, use a private copy of the preceding 339-line response. Remove `cl_null.obj` and replace the generated `steam_api.lib` in place, between replay_common and tier0. Keep the CRT member, VC10 SP1 JPEG archive, /DEBUG and all other inputs. I checked the builder's object list against the retained objects, including an existing `cl_null.obj`. All 276 remaining project objects kept their order. I linked once with the retained code and once with the two fresh control objects.

All 19,212 function symbols kept their addresses in both links. The checks preserved 19,209 literal intervals and all 65,285 HIGHLOW locations and values. All 432 import slots and hints, 4,576 import references, 5,889 targets in [0x10310000, 0x10320000) and the seven checked tables match retail. All 177 JPEG functions, five voice callbacks and eight session bodies still match literally. All five section layouts match retail. The final unsigned DLL has SHA-256 `43c951860b658b14fc866ef49f107ee35921e07d44fb315fc5fea7319ae8f48b`.

### Remaining code and RTTI differences

In `DrawStaticPropArrayFast`, I split the X and YZ inputs between the two colors, varied the order of the partial sums and bound the cache state at separate points around the decal branch. An inline helper with precise floating-point control changed the function layout. Under /fp:fast, all eight helper variants still differed in 37 bytes before the first store. In `Mod_LoadVertNormals`, indexing the output array directly in the rounding loop gave ECX to the normal pointer, but VC12 advanced a second pointer in EAX and counted down in EDX. The original reference form still came closest at 16 differing bytes.

Compiling minimal anonymous classes with the same Jenkins paths and filenames reproduced both local VGUI suffixes. Converting the two original sources to CRLF also left them unchanged. All 19 RTTI differences remain. No C++ changes survived. All 67 win9 and six win tests passed. I ran no full build or game and changed no survey, map or ledger.
