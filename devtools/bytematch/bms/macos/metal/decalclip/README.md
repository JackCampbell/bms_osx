# Lane bms-r13-decalclip: the OXYGEN label on the cylinder store's door vanishes with distance (bm_c2a5c)

Report: /Volumes/Storage/sco/bms-survey/lane-bms-r13-decalclip.md. Lane files: /Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-decalclip/.

| tool | use |
|---|---|
| `../blackgrass/grass.py <lane> <run> routes/<route>.json --source int38/mac-game/game --save decal [--gl] [--build <lane>/darwin-arm64 --libs bin/libtometal.dylib]` | the background pose runs (private bundle id, offline Steam stand-in, invisible window, the user's settings) |
| `routes/axis.json` | on-axis poses 450..750 units in front of the label (x -13220, facing -y) |
| `routes/far.json` | on-axis and off-axis (x -13360) poses 450..850 units, aimed at the label |
| `routes/ab.json` | `mtl_precise_depth 1` then `0` in one session at 450..600 units (on-axis and off-axis) |
| `routes/side.json` | side-effect check, fix on/off: floor blood decals by the dead marine, a wide view, the save pose with the viewmodel and tripmine beams, the tank |
| `bsp.py <map> <word> [out.bsp]` | extracts a map from the VPKs; lists texdata names and info_overlays matching a word |
| `vvd.py <file.vvd> u0 v0 u1 v1` | a model's LOD0 vertices whose UV falls in a rectangle (finds the label quad: local x 9.8, door panel 9.75) |
| `zsim.py` | fp32 emulation of model -> world -> clip for the label and door vertices: label-door depth gap vs. rounding noise per distance |
| `build_step.sh [clone]` | APFS clone of int38/darwin-arm64 + `waf build --targets=libtometal`, detached; rc in `<lane>/build.done` |
| `linux/linux.sh`, `linux/dc_post.cfg` | retail Linux i386 under Xvfb + llvmpipe at the same poses (from bms-r12-flashshadow); stalled at "Redownloading all lightmaps" |
