# Intel (x86_64) tests

The Intel build always renders with OpenGL. The Metal renderer is built for Apple silicon only (see
`launcher/launcher.cpp`, `MacMetalUnavailable`). Build and stage the x86_64 slice as described in
[the build notes](../build/README.md#intel-and-universal-stages).

## Rosetta on Apple silicon

`intel_probe.py` runs short cfg-driven checks of one slice of a stage. Each check runs in the background
through `playtest/launch.sh`: no focus, muted, windowed, the offline Steam stub, and app 480. Each run gets
a private clone of the stage with its own bundle identifier.

```sh
INTEL_LANE=$lane python3 intel_probe.py x86_64 "$lane/universal" menu-metal saveload transition
```

`$lane/tools` needs universal builds of the no-focus shim (`tools/nofocus/libnofocus.dylib`) and the Steam stub
(`tools/steamstub/libsteam_api.dylib`). `launch.sh` refuses to start a slice that one of them lacks.

| Scenario | Checks |
| --- | --- |
| `menu-metal` | The menu with `-metal`. The launcher must log why Metal is unavailable and run OpenGL. |
| `saveload` | `bm_c1a0a`: save, load the save, frame after the restore. |
| `transition` | `bm_c1a0a` to `bm_c1a0b` through the map's own `trigger_changelevel` and landmark, with the player at the end of the lift ride. |

Every scenario ends with `quit` and passes only on exit 0, all frames written, and no Black Mesa
focus event.

## An Intel Mac

```sh
./make_kit.sh "$lane/stage-x86_64/game" "$lane/intel-kit"        # about 180 MB, no game content
rsync -a "$lane/intel-kit/" intel-mac:bms-intel-kit/
ssh intel-mac 'bms-intel-kit/run_test.sh "$HOME/Library/Application Support/Steam/steamapps/common/Black Mesa"'
```

`run_test.sh` links that Mac's own Black Mesa install into a private stage under the kit. The install is only
read. The script records `sw_vers` and `system_profiler SPDisplaysDataType` in `machine.txt`, then runs the
three scenarios. Results are in `evidence/`.
