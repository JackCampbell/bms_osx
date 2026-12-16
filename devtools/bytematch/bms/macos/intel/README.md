# Intel (x86_64) tests

The Intel build has both renderers. Metal needs macOS 11; tometal takes the paths of Intel and AMD GPUs (no colour
attachment reads, no packed 16-bit formats, managed IOSurface textures and static buffers on discrete GPUs) from the
device at run time (`tometal/DESIGN.md`, Other GPUs). Build and stage the x86_64 slice as described in
[the build notes](../build/README.md#intel-and-universal-stages).

## Scenarios

`intel_probe.py <arch> <stage game> <scenario>...` runs each scenario as one background game in a private clone of
the stage with its own bundle identifier, through `playtest/launch.sh`: hidden, unfocused, muted, windowed, the
offline Steam stub, app 480. The cfg chain is run from `skill_manifest.cfg` at each map load; frames are taken with the
engine's `jpeg`. A scenario is `<route>-<renderer>`:

| Route | |
| --- | --- |
| `menu` | The main menu and its background map. |
| `bm` | The menu, then `bm_c1a0a` (the tram), two frames 900 frames apart. |
| `bs` | Blue Shift's `bs_c0m0a` (needs the stage's `bshift` folder; skipped without it). |
| `saveload` | `bm_c1a0a`: save, load the save, the frame after the restore. |

Renderers: `gl`, `metal`, `emu` (`-metal -mtl_emulate_nonapple`: the Intel and AMD paths on an Apple GPU). A scenario
passes on exit 0, every frame written, the expected renderer and no Black Mesa focus event. Results:
`$INTEL_LANE/evidence/<arch>-<scenario>/` (frames, logs, `result.json` with tometal's device line).

`$INTEL_LANE/tools` needs universal builds of the no-focus shim (`tools/nofocus/libnofocus.dylib`) and the Steam stub
(`tools/steamstub/libsteam_api.dylib`); `launch.sh` refuses to start a slice that one of them lacks.

```sh
INTEL_LANE=$lane python3 intel_probe.py x86_64 "$lane/universal" menu-metal bm-metal bm-emu bs-metal   # Rosetta
INTEL_LANE=$lane python3 intel_probe.py arm64 "$lane/universal" bm-metal bm-emu
```

## An Intel Mac

```sh
./intel_mac_test.sh "$lane/universal" "$lane/intel-mac-results"
```

It packs the kit (`make_kit.sh`: the x86_64 runtime and the tools, no game content), copies it to the Intel Mac
(`INTEL_HOST`, default `wikiwoo@192.168.1.120`) and runs `run_test.sh` there over ssh, then copies `evidence/` and
`machine.txt` (`sw_vers`, CPU, `system_profiler SPDisplaysDataType`) back. `run_test.sh` links that Mac's own Black
Mesa install (`INTEL_CONTENT`, default Steam's) and Blue Shift's Workshop folder into a private stage; both are only
read. It refuses to start while a Black Mesa game runs there. Default scenarios: `menu-gl menu-metal bm-gl bm-metal
bs-gl bs-metal saveload-metal`.
