# bms-server-r2 handoff (drive outage, 2026-11-18 17:49)

Worktree `~/.t3/worktrees/source-engine/t3-02fc78f3-75f2560f452133b5`, branch `bms-server-r2`.
The lane report `/Volumes/Storage/sco/bms-survey/lane-server-r2.md` was not updated this session;
copy the numbers and notes below into it when the drives are back.

**Not committed yet:** the worktree's git directory is in /Volumes/Storage/sco/source-engine/.git, so
nothing could be committed during the outage. When the drives are back, commit (own paths only):
this file, `devtools/bytematch/bms/server/tablediff.py`, and the refreshed
`devtools/bytematch/bms/requests/server-r2-networkvar-flags.patch` (FORCEINLINE). f4eeed6e and
17aabdc4 were committed before the outage.

## Done this session

- Resumed on `bms-server-r2` from be1efc49; merged bms-xengine d3b3a46c, bms-headers-r2 1f8ac8d2,
  bms-tier-r3 b431fffd.
- Baseline `sr2-b0` (clean rebuild with overlays): server_srv 21,940 / 24,628 named exact (89.1%),
  bytes 69.8%.
- f4eeed6e: CS:GO network-var flags in SENDINFO offsets (bits 20+). Game side committed (CBaseEntity
  m_vecOrigin XY_SeparateZ, m_angRotation QAngleXYZ, m_vecVelocity/m_vecViewOffset XYZForDerived,
  CTEParticleSystem m_vecOrigin XYZ, three-argument SENDINFO_STRUCTELEM call sites). Header side is
  `devtools/bytematch/bms/requests/server-r2-networkvar-flags.patch` for bms-headers-r2;
  `game/server/cbase.h` falls back to the old macros until it lands. `netvarflags.py` compares our
  flags with retail: every flagged prop of our built tables matches except Crowbar ones (below).
- 17aabdc4: requests taken: CNodeListFilterSimple + INodeListFilter in ai_network.h (cb-ai-r3; their
  local copies in ai_basemarine.cpp must go when they merge), protected members (cb-ai-r3, cb-npc2-r2),
  cb-world-r2's GiveNamedItemPre/PostSpawn + UTIL_GetClosestPlayer (exact), client cl_pred_checkstuck
  and CParticleProperty::Create definition (ccl-npc-weapons). New UTIL_FindSendProp (near) and both
  UTIL_ToggleSendProp overloads (exact). Already present before: ListNodesInBox public,
  UTIL_IsGroundLevel declaration, client-r2 quick-switch / slot 458 / hl2mp signatures.
- Full build `sr2-p1` (both commits): 21,964 / 24,636 (89.2%), bytes 70.3%; 16 more
  ServerClassInit<DT_*> exact; util.o +2 afterwards.
- Uncommitted but in the request patch (refreshed in the next commit): CS:GO `FORCEINLINE` on all
  CNetworkVarBase members. Subset of 10 network-var-heavy TUs vs sr2-p1: +71 / -10 (net +61, +55 KB
  exact bytes). CS:GO NetworkParanoidUnequal in Set was tried and is much worse (-112): keep `!=`.
- Full build `sr2-p2` (with FORCEINLINE) died twice: first a container stopped at 511/785 TUs with
  exit 0, then the drive outage. Not measured yet.

## Overlays (uncommitted, other owners' files)

`public/networkvar.h`, `public/networkvar_vector.h` (new), `public/dt_send.h` (=
requests/server-r2-networkvar-flags.patch) and `game/shared/bms/bms_gib_manager_shared.h`
(requests/server-r2-gibcriteria-damage.patch). Reapply after any reset with
`devtools/bytematch/bms/server/overlay.sh`. Never use `git stash`: refs/stash is shared by every
worktree (this session popped bms-ccl-hud's stash by accident and put it back as stash@{0}).

## Next steps

1. Rebuild `sr2-p2` full (`SNAPROOT=$HOME/.cache/bms-server-r2-snap JOBS=3 snapbuild.sh sr2-p2
   server_linux32_bms.mak` as a backgrounded tool command, not `nohup &`, which the tool reaps),
   measure, compare with `ownres.py obj_logs/res/sr2-p1.json obj_logs/res/sr2-p2.json --list`.
   `obj_logs/server_cmds.log` is regenerated from the sr2-b0 log for `retu.sh`.
2. Send tables: `tablediff.py --all` (new) diffs our tables against the datatables lane's retail C++.
   Biggest real difference: CS:GO uses SPROP_COORD_MP where we have SPROP_COORD (TE tables, DT_WORLD,
   DT_BaseEntity, DT_BaseFlex, ...). Remaining noise: expression macros, `#if` branches, client
   RecvProps, ROUNDDOWN ranges recorded after adjustment. 58 non-exact ServerClassInit are in this
   lane's files. DT_BasePlayer is CS:GO's (m_vecLadderNormal, m_ladderSurfaceProps, m_hViewEntity,
   m_bShouldDrawPlayerWhileUsingViewEntity; no m_AttributeList / m_hMyWearables).
3. Losses to look at after p2: CBaseEntity::UpdateTransmitState (inliner), CC_Ent_Dump,
   CModelSoundsCache SaveManifest/CheckDiskInfo; UTIL_FindSendProp (1143 vs 1151, loop scheduling).
4. Then the earlier Handoff list in the lane report (CS:GO camera classes, size-only classes,
   gamemovement bodies).

## Notes for other lanes (put in the report)

- bms-headers-r2: take requests/server-r2-networkvar-flags.patch (networkvar.h flags base,
  NetworkVarType_ typedefs, two-argument changer NetworkStateChanged, FORCEINLINE CNetworkVarBase,
  CS:GO networkvar_vector.h, SENDINFO / SENDINFO_VECTORELEM (positive offset) /
  SENDINFO_STRUCTELEM(className, structVarName, varName) with flags). Without it
  SENDINFO_VECTORELEM's negative offsets are mangled by the masked SendProp::GetOffset.
- Crowbar declarations retail flags as XYZ (flag 3): bms_player.h m_angEyeAngles and
  m_recoilPunchAngles -> CNetworkQAngleXYZ, m_recoilPositionOffset -> CNetworkVectorXYZ;
  te_bullet.cpp CTEWeaponBullets angles -> CNetworkQAngleXYZ; BotAI.cpp can drop
  SENDINFO_VECTORELEM_NETVARFLAGS once the header patch lands. CBaseEntity's m_vecOrigin /
  m_angRotation / m_vecVelocity already give 5 / 3 / 3 to every derived table.
- cb-ai-r3: remove the local INodeListFilter / CNodeListFilterSimple from ai_basemarine.cpp after
  merging (now in ai_network.h).
