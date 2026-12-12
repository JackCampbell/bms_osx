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
