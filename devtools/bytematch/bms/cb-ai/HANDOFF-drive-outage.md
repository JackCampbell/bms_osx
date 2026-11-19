# bms-cb-ai-r3 handoff (external drives unmounted, 2026-11-18)

State: branch `bms-cb-ai-r3`, last code commit 832ed3b7. 1,309/1,684 functions exact (77.7%),
278,986/537,591 bytes (51.9%), 27/64 TUs. No build or matcher run was in progress; nothing uncommitted
belongs to this lane.

Working tree still has the uncommitted request overlay (other lanes' files, never commit them):
`game/server/ai_baseactor.h`, `game/server/ai_behavior.h`, `game/shared/bms/bms_basedetenator.h`,
`game/shared/bms/bms_gib_manager_shared.h`. Re-create with `devtools/bytematch/bms/cb-ai/overlay.sh` if lost.

The full Handoff (next steps, near misses, tool notes) is at the end of the lane report on the Storage drive
(`sco/bms-survey/lane-cb-ai.md`). In short, next in order:

1. Finish `attackcomponent_blastrain` (20/33): `LaunchBlastRainOnPoints`, `LaunchBlastRain`,
   `BlastRainAttackConfiguration`, and the `CNPC_Nihilanth` counters at +0x1a6ac / +0x1a67c / +0x1a684
   (request note to cb-npc2 in `requests/cb-ai-notes.md`).
2. `attackcomponent_psychokinesis` (0/50), `charactersystem` (0/26).
3. Marine switch layouts (`swtab.py`), `GenerateSpawnLocation`, `TraverseKeyValuesNode`, aviator near misses.

When the drives are back: the retail binary, Ghidra install/project and scratch data are under the Expansion
drive (`mac-ports/blackmesa-work/cb-ai/`); run `cb.py match` first to confirm the numbers above.
