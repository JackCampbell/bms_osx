# Black Mesa Mac playtest

Run on the Mac with Cua Driver Accessibility and Screen Recording permission, Swift, Python 3.9 or later with Pillow, and Steam signed in to an account that owns app 362890. The runner opens Black Mesa in the foreground. The windowing suite uses system shortcuts and captures Mission Control.

Pass the full native arm64 game stage from the build lane. Include `run.sh`, `bms_osx`, the native client and server dylibs, engine modules, Qt and Steamworks, and the 26768221 content. The runner makes a private stage in each run directory. It links the staged VPKs and dylibs and copies other files. Console logs, settings and saves go into the private stage.

```sh
playtest=devtools/bytematch/bms/macos/playtest
game=/Volumes/Expansion/mac-ports/blackmesa-work/bms-m1-build/staged/game
python3 "$playtest/run.py" "$game" smoke
python3 "$playtest/run.py" "$game" levels --map bm_c1a0a --map bm_c4a1a --map dm_crossfire
python3 "$playtest/run.py" "$game" all
```

`smoke` checks the main menu and plays one map. `levels` tours the retail maplist and all other packed BSPs, including the multiplayer maps. `ui` walks the default English QML theme and checks the new game, save, load and in-game paths. `windowing` checks display modes, focus, graphics settings and restart. `all` runs the four suites in separate game sessions. Increase `--timeout` for a cold shader translation run. The runner exits 1 for failed rows. Review rows need inspection.

Every run writes `index.html`, `index.md` and `results.json` under `/Volumes/Expansion/mac-ports/blackmesa-work/playtest/`. `launcher.log` captures launcher startup and `game/bms/console.log` contains the engine log. The level tour pairs the client status and position acknowledgement with engine readback and Cua screenshots. FPS comes from OCR of `cl_showfps 2`. A failed OCR read or a suspect frame is flagged for review. BSP entity positions can fall inside geometry, so check the recorded position and neighboring views before attributing a suspect screenshot to the renderer. A transient white or high-contrast frame is visible in the screenshot sequence even when its cause is unknown.

The run writes two Source cfg files. F8 runs the current command cfg. If the game menu intercepts F8, the runner opens the developer console on F9 and enters the `exec` command with Cua. The log markers identify each command and detect delivery failures. The wrapper's exit status distinguishes an exited process from an unacknowledged command. The runner closes its process group even on error.

## Offline checks

```sh
export PYTHONDONTWRITEBYTECODE=1
python3 "$playtest/content.py"
python3 "$playtest/content.py" qml
python3 "$playtest/prove_window.py"
```

The fixture opens a 640×360-point OpenGL view. Its report shows Cua pixel input, Quartz capture, resize, native full-screen Space, backing scale across displays and quit. It measures the fixture's actual OpenGL backing pixels in `fixture/app.log`. For Black Mesa, CGWindow bounds and the capture give the window scale. The engine JPEG provides a separate framebuffer-size measurement.
