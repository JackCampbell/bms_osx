# Lane bms-r12-flicker: tools

Black flicker with the flashlight at 8x MSAA on Metal. Report: `bms-survey/lane-bms-r12-flicker.md`. Paths point at the
lane folder `/Volumes/Expansion/mac-ports/blackmesa-work/bms-r12-flicker` (stages there are APFS clones of `base`:
int30's game, int31's libtometal, the user's cfgs and saves).

- `flick.py mkstage <name> <id> <libtometal>`: a private stage (bundle id `com.crowbarcollective.bmsmtl<id>`, checked; its
  Metal cache removed).
- `flick.py run <stage> <name> [opts]`: the user's settings (8x MSAA, FXAA, HiDPI, vsync off, 1920x1200 windowed), a save
  (`--save autosave01` has the flashlight on), a turning walk; `--record N` records N frames with tometal's
  `-mtl_test_record` (unsynchronised, as rendered), `--hf ms` fixes the game's frame time, `--noshadow 1` turns the
  flashlight's shadows off, `--fence`, `--queue`, `--msaa`, `--renderer gl`.
- `recstats.py <rec dir>`: black-flicker frames (a block of the view black in a frame and lit in the frames around it)
  and single-frame glitches. `hitches.py`: frame times of the walk. `glitchtimes.py`: frame times around given frames.
- `bestmatch.py <A> <B>`: each jpeg of one deterministic run against its closest of another (Metal vs GL, before vs
  after).
- `scenes/fast_aa8.json`: the deterministic before/after (parity `capture.sh --scene-file`): 100 ms game frames, a fast
  turn by walls with the flashlight on, 8x MSAA. `fl8.json`: the frozen flashlight scene (identity check).
- `recipes.py`, `variants.py`: decode a `mtlpipelines.bin`; how many of its MSAA recipes are shipped 1x recipes.
- `linux_proof.sh` / `linux_run.sh`: `newrenderer.o` against integration 22 (bms-r12-msaa's script, PCHs kept warm).
