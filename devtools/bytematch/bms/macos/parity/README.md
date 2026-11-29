# GL-vs-Metal parity harness

A fixed set of scenes, a tool that captures them from any Mac stage with any extra launch arguments, and a tool that
judges one capture against the noise floor of reference captures. It contains no renderer code.

## Capture

```sh
parity=devtools/bytematch/bms/macos/parity
L=/Volumes/Expansion/mac-ports/blackmesa-work/<your lane>
$parity/capture.sh $L/mac-game/game $L/parity/metal -- -metal          # every scene
$parity/capture.sh $L/mac-game/game $L/parity/one --scenes decals,xen_fog -- -metal
$parity/capture.sh --list
```

- `<stage>` is a staged game directory (the one holding `bms_osx`). It is only read: scenes run in an APFS clone at
  `<outdir>/work-stage`, deleted afterwards (`--keep-stage` keeps it). Put `<outdir>` on the stage's volume, so the
  clone is instant, and never inside the stage.
- Everything after `--` is added to the game's command line.
- The work stage's `bms_osx` gets a private bundle identifier (`com.crowbarcollective.par` + 6 hex digits of the work
  stage's path, the same length as the retail one), patched into its embedded Info.plist and re-signed with the same
  entitlements. macOS keys the per-application Metal pipeline cache on that identifier, so a capture never reads or
  writes the user's own Black Mesa cache. The private cache starts empty, fills during the capture (the first scene
  is the coldest) and is deleted at the end unless `--keep-metal-cache` is given. The tool refuses to launch if it
  cannot rename the stage, and it only ever deletes a cache whose name matches its own pattern. **Do the same in any
  other tool that runs a test game** (or copy `isolate_identifier` from `capture.py`).
- Games start only through `playtest/nofocus/launch.sh` (windowed, invisible, silent, Steam app 480), one at a time.
  The offline Steam stand-in is forced (`BMS_STEAMSTUB=1`) so results do not depend on the Steam client; set the
  variable yourself to override. A run fails if `frontwatch` ever sees the game frontmost.
- Expect 20 seconds to a few minutes per scene. Almost all of it is map loading from the USB disk, so it depends on
  what else is reading that disk. The three reference runs took 15 to 20 minutes each, with other lanes active.

Output:

| file | content |
|---|---|
| `<outdir>/<scene>.png` | the engine's lossless `screenshot` (TGA converted to PNG) |
| `<outdir>/<scene>/console.log`, `stdout.log` | engine and launcher logs |
| `<outdir>/<scene>/parity_boot.cfg` | the generated cfg that drove the scene |
| `<outdir>/<scene>/frames.txt` | one timestamp per presented frame |
| `<outdir>/<scene>/parity_<scene>_late.png` | a second shot after the timing window |
| `<outdir>/stats.json`, `stats.md` | status, size, frame times, drift, load average, other games running |

The exit status is non-zero if any scene failed to produce a good capture (a skipped Retina scene is not a failure).

## Compare

```sh
refs=/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-parity/refs/gl
$parity/compare.py $refs $L/parity/metal                # report in $L/parity/metal/compare/
$parity/compare.py $refs                                # the GL noise floor table
```

`compare.py` writes `report.md`, `report.json`, and per scene `<scene>_heat.png` and `<scene>_side.png`. The noise
floor of a scene is the worst value of each metric over all pairs of reference runs (`run1`, `run2`, `run3`). A test
image is measured against every reference run and keeps its best value of each metric. A scene passes when, against
the floor *f*:

| metric | limit |
|---|---|
| mean absolute difference | max(1.25 f, f + 0.5) |
| pixels differing by more than 2/255 | max(1.25 f, f + 0.25 percentage points) |
| pixels differing by more than 8/255 | max(1.25 f, f + 0.02 percentage points) |
| worst 16x16 block, mean absolute difference | max(1.25 f, f + 3) |
| PSNR | at least min(f - 2 dB, 45 dB) |
| SSIM | at least min(f - 0.002, 0.995) |

Maximum absolute difference is reported and not gated (one pixel on a polygon edge decides it). The block and
over-8 limits are what catch a small localized fault, such as a missing icon or sprite, that a mean would hide. The
report also gives the over-8 share on *stable* pixels, those on which the reference runs agree; use it to separate a
real difference from the scene's own noise. Frame times are tabled side by side and never gated.

Exit status: 0 every scene passes, 1 a scene fails or is missing, 2 usage error. A capture of a subset of the scenes
is judged on that subset.

### How tight it is

Checked on the references of 2026-11-28. A fourth GL capture, taken apart from the references, passes all 20 scenes.
Each of these injected faults fails: colour correction toggled, cheap water in place of expensive, flashlight shadows
off, one 15x15 pixel icon blacked out, the whole image shifted by half a pixel, 3 % too bright, 1/255 added to every
channel of every pixel, and the dispel ring scene captured after its ring has gone. Rounding differences of 1/255
pass while the mean stays under 0.5, that is, about half of all channel values.

## Scenes and determinism

`scenes.json` holds the video settings and convars written into the stage before every launch, and the scenes: a map,
steps of console commands with waits, and options. `--list` prints what each one covers.

Black Mesa runs `cfg/skill_manifest.cfg` on every map load; the harness appends an alias there that starts the scene's
chain. The chain sets `sv_cheats`, `god`, `notarget`, `fps_max 0`, `mat_vsync 0` and `host_framerate 0.015`, so each
frame advances the game by one tick whatever the frame rate. It places the camera with `setpos_exact`/`setang_exact`,
waits, pauses the game, waits for auto exposure to settle, takes `screenshot`, then leaves 300 frames for timing.
Launches add `-random_invariant`. `wait N` counts command-buffer ticks, about two per rendered frame.

Scene options: `video` and `convars` override the defaults; `args` adds launch arguments; `cfg` writes extra cfg files
(for commands that need quotes); `freeze` is `pause` (default), `clock` or `none`; `converge` is the wait after
freezing; `retina` moves the invisible window to a 2x display and expects a doubled image; `expect_log` lists lines the console log
or stdout must contain (`msaa4` checks that the device really has 4 samples, which also needs a build that allows
MSAA: retail caps `mat_antialias` at 0); `qml_patches` installs
loose-file edits of the stage's own QML under `bms/custom` (the loading screen scene holds the screen up after the
load and stops its spinner).

### What the proxy holds still

Some sources of variation have no console setting. The proxy below changes them in memory, equally for every renderer;
no file of the game changes, and each run checks that the change took.

- **Shader clock.** Many shaders read the wall clock through `IShaderDynamicAPI::CurrentTime` (foliage sway, scrolling
  HUD scan lines, noise), even in a paused game. The two vtable slots of `CShaderAPIDx8::CurrentTime` in
  `shaderapidx9.dylib` are redirected to a constant (`--shader-time`, default 100 s). The engine's clocks and
  shaderapidx9's own timing are untouched.
- **Particle seeds.** `CParticleCollection::Init` seeds each system with `(int)this + Plat_MSTime()`. The `Plat_MSTime`
  import of `client.dylib` is redirected so that this one call returns `seed - (int)this` (`--particle-seed`); every
  other caller gets the real time. All particle systems then use one seed.

- **Screen shake.** Its camera offsets are random. The `CViewEffects::ApplyShake` slot in `client.dylib` is
  redirected to a function that does nothing. Random view kicks cannot be switched off (the convar for it is
  development-only), so the one scene that is attacked looks through a fixed `point_viewcontrol` camera.

`--live-randomness` leaves all of them alone. Never compare captures taken with different values. The cfg chain also sets
`cl_clock_correction 0`, so the client clock does not chase the server's by a load-dependent amount, and
`mat_hdr_manual_tonemap_rate 4`, so auto exposure reaches its target before the screenshot.

## Frame times

`parity_proxy.m` is built into the work stage as a stand-in for `libSDL2-2.0.0.dylib`: it re-exports the real SDL2
and timestamps `SDL_GL_SwapWindow` (GL) and `-[CAMetalLayer nextDrawable]` (Metal). The statistics are the median,
99th percentile and maximum of 300 frame intervals after the screenshot, with the scene frozen. `--no-proxy` leaves
SDL2 untouched (no frame times, live shader clock, random particles). The numbers depend on what else the machine is doing; `stats.md`
records the load average and how many other games ran.

A Metal renderer is timed correctly if it takes one drawable per presented frame. If it presents some other way, add
that hook to the proxy.

### What still varies

| scene | what differs between launches |
|---|---|
| `vort_dispel_ring` | the lightning's paths and end points are random; the ring, the ripple and the camera repeat |
| `xen_portal_beams` | the same, for the portals' beams and the marks they leave |
| `sky_csm_desert` | up to 0.2 % of pixels, among them the overhead cables |
| `flashlight_shadows` | up to 0.16 % of pixels, speckle in the lit area and along a shadow edge |

All other scenes repeated exactly or within a few stray pixels. For the first two the floor is wide, so look at
`<scene>_side.png` as well as the verdict.

Left out on purpose: bullet-hole decals from a fired weapon (random pellet spread) and the startup menu background
(a sparking cable). The loading screen is the real one after a real map load, held by a patched copy of the QML; the
frames drawn *during* a load cannot be captured, because the engine only takes screenshots from its normal frame.

## Needs

macOS arm64, Xcode command line tools, Python 3. `venv.sh` creates a venv with the versions in `requirements.txt` at
`/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-parity/venv` (override with `PARITY_VENV`).
