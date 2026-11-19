# Handoff: ccl-world-a-r2 at the drive outage (2026-11-18 17:49)

Branch `bms-ccl-world-a-r2`; lane work committed up to `807ab193` (this note is committed on top).
No build or matcher run was in progress when the drives went away.

Last measured (before the outage): 572/1045 functions (54.7%), 67,050/282,967 bytes (23.7%),
16/51 full TUs; any lane object 664 functions, 74,603 bytes. The lane report
`lane-ccl-world-a.md` on /Volumes/Storage was updated with these numbers before the outage;
check that it survived once the drive is back.

Uncommitted overlays (other owners' files; patches saved under `overlay/`, and the TU 288 one
also in `../requests/`):
- `game/client/bms/init_0288_bm_load_fade_time.cpp` (`ccl-world-a-loadfade-outofline-288.patch`)
- `game/shared/bms/bm_mp_gamerules.h`, `bm_mp_teamplay_gamerules.h`
  (`ccl-world-a-mp-gamerules-client-vtable.patch`)
- `game/shared/bms/BotAIAnimationLayer.h` (`ccl-world-a-botai-animlayer-client.patch`)
Never commit them; stage lane paths explicitly.

When the drives return:
1. Check the retail client.so and the symbol map are readable (lane.py needs both).
2. `JOBS=3 devtools/bytematch/bms/ccl-world-a/build.sh` and confirm the numbers above.
3. Continue from the Handoff section of the lane report: TU 283/284/285/286/289 near-misses,
   then TU 242, TU 240, TU 265.
