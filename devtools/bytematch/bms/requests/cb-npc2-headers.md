# Requests from bms-cb-npc2 (Crowbar NPC files, second half)

The lane measures its files with these patches applied to copies of the tree files
(`devtools/bytematch/bms/cb-npc2/tu.sh`, see `cb-npc2/overlay/README.md`). Each one moves
framework inlines that the NPCs use; without them those functions can't match.

## bms-headers-r2

1. `cb-npc2-const-fl-block.patch` (`public/const.h`): Black Mesa uses the multiplayer
   `m_fFlags` block (with `FL_ANIMDUCKING`) even though `HL2_DLL` is defined. Retail:
   `FL_SWIM` is `0x1000` (`CNPC_Leech::Spawn`), `FL_BASEVELOCITY` is `0x1000000`
   (`CNPC_Leech::Touch`). The patch drops `HL2_DLL` from the singleplayer condition.
2. `cb-npc2-networkvar-array-set.patch` (`public/networkvar.h`): the `CNetworkArray` setter
   compares with `m_Value[i] != val` instead of `memcmp` (CS:GO), like
   `server-r2-networkvar-set.patch` does for `CNetworkVarBase::Set`.

## bms-server-r2

3. `cb-npc2-npcevent-event.patch` (`game/shared/npcevent.h`): CS:GO `animevent_t::Event()`;
   Crowbar code switches on `pEvent->Event()`, which reads the 16-bit event at offset 2 when
   `type & AE_TYPE_NEWEVENTSYSTEM` (retail `test byte ptr [ev+0x11], 4`), else the int at
   offset 0.
4. `cb-npc2-ai_basenpc-getorcreateactivityid.patch` (`game/server/ai_basenpc.h`): declares
   `static int CAI_BaseNPC::GetOrCreateActivityID( const char * )` (retail symbol
   `_ZN11CAI_BaseNPC21GetOrCreateActivityIDEPKc`, defined in `ai_activity.cpp`), used by Crowbar NPC schedule setup.

Landed and withdrawn: retail `ConVar` getters (bms-tier-r2), 108-byte `CTakeDamageInfo`
and the 27-entry Black Mesa `Class_T` (bms-server-r2), `MAX_EDICT_BITS` 12 (bms-headers).
