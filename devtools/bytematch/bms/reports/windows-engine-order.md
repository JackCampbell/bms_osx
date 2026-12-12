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
