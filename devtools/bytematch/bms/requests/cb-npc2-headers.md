# Requests from bms-cb-npc2 (Crowbar NPC files, second half)

The lane measures its files with the header changes below applied as overlays
(`devtools/bytematch/bms/cb-npc2/overlay/`, see its README for the exact text and evidence).
Each one moves framework inlines that every NPC uses; without them most NPC functions can't match.

## bms-headers

1. `public/const.h`: Black Mesa uses the multiplayer `m_fFlags` block (with `FL_ANIMDUCKING`) even
   though `HL2_DLL` is defined. Retail: `FL_SWIM` is `0x1000` (`CNPC_Leech::Spawn`),
   `FL_BASEVELOCITY` is `0x1000000` (`CNPC_Leech::Touch`). The condition at the top of the block
   (`!defined( HL2MP ) && ( ... defined( HL2_DLL ) ... )`) has to exclude Black Mesa.
2. `public/networkvar.h`: `CNetworkVarBase::Set` and the `CNetworkArray` setter compare with
   `m_Value != val` instead of `memcmp` (CS:GO). Seen in every inlined network-var store
   (`comiss`/`cmp` + `jne` instead of a `memcmp` call).

## bms-tier

3. `public/tier1/convar.h`: the `ConVar` rework from lane-tier.md. For game code the part that
   matters is the inline getter: `GetFloat`/`GetInt`/`GetVector` are virtual (slots 11 to 13) and
   the body inlined at every `sk_*.GetInt()` is
   `if ( m_pParent != this ) return m_pParent->GetInt(); return m_Value.m_nValue ^ (int)this;`.

## bms-server

4. `game/shared/npcevent.h`: CS:GO `animevent_t::Event()`; Crowbar code switches on
   `pEvent->Event()`, which reads the 16-bit event at offset 2 when `type & AE_TYPE_NEWEVENTSYSTEM`
   (retail `test byte ptr [ev+0x11], 4`), else the int at offset 0.
5. `game/shared/takedamageinfo.h`: `CTakeDamageInfo` is `0x6c` bytes; `Init` zeroes ints at `0x60`,
   `0x64` and `0x68` (the SDK's last member, `m_flDamageForForce`, is at `0x60`). Names unknown.
6. `game/server/baseentity.h`: Black Mesa's `Class_T` has 27 entries (`NUM_AI_CLASSES`, from
   `CBaseCombatCharacter::AllocateDefaultRelationships`: `new [0x6c/4]`). Values seen in
   `Classify()`: 1 barnacle/beneathticle, 2 bullseye, 3 player, 5 G-Man, 6 machines (apache,
   osprey, land vehicles, gun target), 8 human military (marines, assassin), 9 alien military
   (agrunts, vortigaunts, gargantua, xen grunt, xorts), 10 alien monsters (tentacle, xen tree,
   gonarch, nihilanth and its parts), 11 houndeye, 13 bullsquid, 14 leech, 17 snark, 19 zombie,
   21 crow, 24 alien controller / xontroller, 25 ichthyosaur, 26 nihilanth pylon and portals.
   No names survive in the binaries. Until the enum lands, `game/server/bms/npc_classify_bms.h`
   provides the values this lane needs as `Class_T` constants (skipped once `BMS_CLASS_T` is defined).
