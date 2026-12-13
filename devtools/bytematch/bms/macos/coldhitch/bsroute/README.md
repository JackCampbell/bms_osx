# Blue Shift start route, cold vs warm (lane bms-r17-coldhitch)

Frame-time spikes on bs_c0m0a → bs_c0m0b → bs_c0m0c (the tram ride; no input needed), attributed with the
engine's `[frame] hitch` and tometal's `hitch` lines.

- `run.py <name> <stage> <game dir> <cfg> <timeout> [--cold-mtl] [--cold-bs] [-- args]`: one background run
  (nofocus `launch.sh`, offline Steam stub, `engine_no_focus_sleep 0` so hitch lines log unfocused).
  `--cold-mtl` clears the stage's private Metal cache (the bundle id must not be the retail one), `--cold-bs`
  deletes the game dir's `mtlpipelines*` and `mtlshadercache*`. The game dir's `console.log` is linked to
  /dev/null: `-condebug`'s per-frame flushes to the USB disk stalled the main thread up to 1 s (a test
  artifact). The console comes through stdout, a pipe, each line stamped on arrival (`stdout.log`).
- `r17.cfg` / `r17post.cfg`: `map bs_c0m0a`; the game dir's `cfg/skill_manifest.cfg` must end with
  `exec r17post` (run on every map load). After bs_c0m0c it waits, dumps `mtl_test_frametimes` with
  timestamps and quits.
- `coldpair.sh <name> <before|after>`: uncached content (`../coldcontent.py` APFS clones of the stage's and the
  Workshop folder's VPKs), cold Metal cache and pipelines, one run with filesystem_stdio `before` or `after`.
- `analyze.py <run dir> [--list MS]`: per map, play frames only (from "Redownloading all lightmaps" + 2 s to
  the next level shutdown): counts over 50/100/250/500 ms, worst, p99, and the hitch lines summed by cause.
- `bsphdr.py <dir.vpk> <path>`: a BSP's lump table read from a VPK (which lumps are LZMA-compressed).
