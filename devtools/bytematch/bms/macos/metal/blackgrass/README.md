# Lane bms-r13-blackgrass: dark squares instead of cattails at the dam (bm_c2a5a)

Report: /Volumes/Storage/sco/bms-survey/lane-bms-r13-blackgrass.md. Lane files: /Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-blackgrass/.

| tool | use |
|---|---|
| `grass.py <lane> <run> <route.json> [--gl] [--pre cmds] [--custom dir] [--build dir --libs a,b]` | one invisible background game on a private stage (bundle id `com.crowbarcollective.bg*******`, offline Steam stand-in) cloned from int36/mac-game, loads a copy of the user's save (`bms-080` by default) at the user's settings (1920x1200, 8x MSAA, queue mode 2), runs the route and quits. Adapted from the bms-r13-occlusion lane's `occl.py`. `--custom` copies loose content to `bms/custom/lane` (searched before the VPKs), `--build` swaps in dylibs from a build dir. |
| `sprp.py <map.bsp> x y z [radius] [yaw]` | lists the BSP's static props (index for `r_DrawSpecificStaticProp`, model, fade) near a pose |
| `vtf.py <file.vtf> <out-prefix> <mips>` | decodes DXT mips of a VTF to colour + alpha PNGs and prints the alpha-test pass share |
| `sheet.py out.jpg label=img ...` | labelled two-column contact sheet |
| `build_step.sh [clone]` | APFS clone of int36/darwin-arm64 + `waf build --targets=stdshader_dx9`, detached |
| `linux_step.sh` | `linux_proof.sh` for gbprop.cpp / gbprop_debug.cpp against integration 22's objects |
| `routes/*.json` | the poses: `pose1` the save pose, `water` the water-fog toggles, `toggles` the prop-type toggles |
