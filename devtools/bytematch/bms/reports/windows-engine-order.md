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
