# Lane bms-r13-waterpixel: blocky water reflection (bm_c2a5i canal, $forcecheap water)

Report: /Volumes/Storage/sco/bms-survey/lane-bms-r13-waterpixel.md. Lane files: /Volumes/Expansion/mac-ports/blackmesa-work/bms-r13-waterpixel/.

| tool | use |
|---|---|
| `water.py <lane> <run> <route.json> [--gl] [--cfg "a; b"] [--build dir --libs a,b]` | the bms-r13-blackgrass pose driver (`grass.py`) on int42/mac-game with the user's save `bms-107`; `--cfg` appends startup lines to config.cfg |
| `routes/pose.json` | the save pose held above the water with noclip (`higher` is the bug shot) |
| `ctab.py <depot> <shader>` | sampler/constant registers of every combo of a retail VCS, from its CTAB |
| `vpkcat.py <depot> <regex> [outdir]` | lists or extracts files from the depot's VPKs |
| `build_step.sh [clone]` | APFS clone of int42/darwin-arm64 + `waf build --targets=materialsystem`, detached |
