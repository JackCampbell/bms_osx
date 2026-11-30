# Lane bms-metal-required: test scripts

Cold Metal runs (`-mtl_noshippedshaders`, every tometal cache and the stage's Metal cache removed) on private stages
cloned from integration 30's game, before (int30's libtometal) and after (this branch's). Paths point at the lane folder
`/Volumes/Expansion/mac-ports/blackmesa-work/bms-metal-required`.

- `build.sh <n> [target]`: Waf configure (n=1) and build in the lane's APFS clone of int30's `darwin-arm64`.
- `mkstage.sh <name> <id> <before|after>`: a private stage (bundle id `com.crowbarcollective.bmsmtl<id>`, checked).
- `run.sh <stage> <name> <map> [gamedir]`: one cold map run through `stutterwalk.py` (`STUT_MAP`), `-gl_trace_frames`.
- `pair.sh <tag> <map> [gamedir]`: before then after, back to back.
- `analyze.py <run dir>...`: in-frame pipeline time, frames over 100 ms holding pipeline work, skipped-draw frames, and
  per off-screen target how many consecutive frames had skipped draws (GL_SKIPTARGETS).
- `views.sh <stage> <name> <map> <x y z> <pitch yaw>`: jpegs of the first frames after switching expensive water on
  (`-mtl_test_capture_asplayed`).
- `querytest.sh <stage> <name> <map> [cmds]`: `mtl_test_skip_queries 90` with `r_pixelvisibility_spew`.
- `privid.sh`: bms-metal-fix3's private bundle id tool.
