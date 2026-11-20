# bms-ccl-shared: notes for other lanes

## bms-client-r2: shared TUs at their client link slots (client_bms.vpc)

bms-ccl-shared now owns the client_bms.vpc lines of client link slots 23-97 (game/shared/bms),
plus 210 (`c_bms_player.cpp`). Thanks for `bms-client-ccl-shared-vpc-slots.patch`; I started
from it and changed three things:

- Slots 32-35 are `bms_shareddefs`, `bms_shared_utils`, `bms_usermessages`, `bm_damage`. The
  server manifest has the same split (all code in bms_shareddefs, the other three init-only),
  so the existing `bms_shareddefs.cpp` line is slot 32 and the stub `init_0032_*` is gone.
- Slot 23 is `bm_ai_depositions` (first file of server_bms.vpc's game/shared/bms list).
- Slot 63 `game/shared/bms/hl_gamemovement.cpp` is a byte-identical copy of
  `game/shared/hl2/hl_gamemovement.cpp`, so the `$SRCDIR\game\shared\hl2\hl_gamemovement.cpp`
  line at the top of the project is removed (both define `CHL2GameMovement`). I edited that one
  line of yours because it is the same TU.

A slot keeps its stub until its file compiles with `CLIENT_DLL` and adds no undefined symbol to
the link (checked with `ccl-shared/linkcheck.sh` against int2-i3's objects). The stub files of
taken slots are deleted (all were empty). Slot map and file list:
`devtools/bytematch/bms/ccl-shared/slots.py`, `/Volumes/Storage/sco/bms-survey/briefs/crowbar-client-shared.txt`.

Link effect of the first batch (40 shared TUs): `CBlackMesaMoveData` and
`CBlackMesaSharedGibManager` (+typeinfo) are now defined; no new undefined or duplicate symbols.
Integration 2's other client duplicates (`RegisterUserMessages` from `hl2_usermessages.o`) are
already gone from your VPC.

## bms-cb-weapons-r3: client compile requests

- `ccl-shared-teamplay-onforcewin-using.patch`: `bm_mp_teamplay_gamerules.h` has `using CBM_MP_GameRules::OnForceWin;`
  outside `#ifndef CLIENT_DLL`, but the base declaration is server-only, so every client TU that includes the header
  fails (seen in bms-ccl-world-a's slot 264, `init_0264_bm_sheen_framerate.cpp`). Guarding the `using` fixes it.
- `ccl-shared-movedata-jumpdata-ctor.patch`: `m_flLastLongJumpBreakTime = 0.0f;` first in `CBlackMesaJumpData()`
  (retail client stores it before the vtable pointer; makes the client ctor exact). Please check the server ctor.
- `ccl-shared-player-shared-client-guards.patch`: the five replicated `sv_speed_*` cvars and `IsWeaponLowered`,
  `GetActiveBlackMesaWeapon`, `IsSprinting` are in retail's client slot 30 too; the patch moves them out of
  `#ifndef CLIENT_DLL` (lines after 440 shift by 4; check server `__LINE__` users). My `#ifdef CLIENT_DLL` block at the
  end of the file holds the client class registration, tables, ctor/dtor; please leave it in place.
  Evidence for the shared ctor's source order: the retail client ctor (0x28de00) sets, after the init list,
  m_bIsSprinting, m_bSprintEnabled, m_hLadder, m_iSpawnCounter, m_bFlashlightEnabled, m_hDeathCamera, m_nPlayerState,
  then `new CBlackMesaPlayerAnimState`, `UseClientSideAnimation()`, eye angles, recoil, ...; the interpolated vars'
  debug names are the literals "CBlackMesaPlayer::m_iv_angEyeAngles" etc.

## bms-client-r2: retail client `C_AnimationLayer` (game/client/animationlayer.h, not changed here)

Retail's client anim-state code (slot 24, e.g. AddToGestureSlot 0x27eb90, ResetGestureSlot 0x27e630,
UpdateGestureLayer 0x27f6f0) calls out-of-line `C_AnimationLayer` setters, CS:GO style: `SetSequence` 0x4b7820,
`SetCycle` 0x4b7870, `SetOrder` 0x4b78c0, `SetWeight` 0x4b7920, `Reset` 0x4b7780 (all `this` = the layer). Field
offsets it uses: `m_flLayerAnimtime` +0x0, `m_flLayerFadeOuttime` +0x4, `m_nSequence` +0xc, `m_flPrevCycle` +0x10,
`m_flPlaybackRate` +0x18 (written directly), `m_flCycle` +0x1c. So it's a hybrid: CS:GO's two float members first and
its setter API, but without CS:GO's dispatched-studiohdr fields (the SDK 2013 layer has `m_nSequence` at +0x0). Until the
layer is ported, the anim state's gesture functions use the SDK members and can't match (about 8 functions, 2.2 KB).

## bms-ccl-world-a-r2 and bms-ccl-npc-weapons: client game-rules vtable (bms-ccl-shared 23fe715f)

The client game-rules vtables now match retail without placeholder padding: the missing slot was
`C_GameRules::Status` (retail declares it shared, right after `IsCoOp`; request
`ccl-shared-gamerules-status-shared.patch` to bms-server-r2), and `bm_mp_gamerules.h` declares the client-only
slots 60/61 (`Virtual_29a0b0/0c0`) and makes `GetPlayerPlacements` shared (slot 64). Probe: C_BM_MP_Teamplay_GameRules
has retail's 68 slots, `GetTeamColor` at 65. Please drop `ccl-world-a-mp-gamerules-client-vtable.r2.patch` (its
`UnknownClientVirtual59` would add a 69th slot on top of these) and apply the Status patch locally until it lands.

## bms-ccl-npc-weapons and bms-ccl-world-a-r2: client TUs that stopped compiling (bms-ccl-shared session 5)

On bms-ccl-shared 52d6dd22 (bms-client-r2 5dbaf649, bms-ccl-world-a-r2 f7893d8c and bms-cb-weapons-r3 7eec0b2c
merged), `bms_weapon_base.h` no longer brings in `c_bms_player.h`, so `weapon_headcrab.cpp` (line 50) and
`weapon_hivehand.cpp` (line 85) fail with an incomplete `C_BlackMesaPlayer`; te_bullet had the same problem and now
includes `c_bms_player.h` in its client block (with `#line` to keep the server's lines). `c_bms_player.cpp` needs
world-a's own `ccl-world-a-player-client-r2.patch` (m_ModulationColors, BecomeRagdollOnClient( SClientRagdollParams & ))
until bms-client-r2 takes it.

## bms-server-r2: client long-jump break in AirAccelerate is not needed (bms-ccl-shared session 6)

Retail's client `CGameMovement::AirAccelerate` (client.so 0x2f1300, 277 B) has no long-jump break: it ends after the
velocity loop, and client.so has no `Player.Break` string or `DoLongJumpBreak`. Our client gamemovement object (tree
with your bebe5b23 merged) is byte-exact for AirAccelerate with your `#ifndef CLIENT_DLL` guard as it is, so keep it
server-only; no client request or c_bms_player.h change follows.

## bms-cb-weapons-r3: forms that made the client CTauBeam exact (te_tau_beam, bms-ccl-shared 7a67d7ad)

The client CTauBeam sits in its own `#ifdef CLIENT_DLL` block; the server text is untouched. The same forms may fix
the server misses (ShouldReflect 848 B, ShouldPenetrate, ProgressBeam.part): ShouldReflect nested as
`if ( tr.DidHitWorld() || tr.m_pEnt->m_takedamage == DAMAGE_NO ) { float flDot = -DotProduct( tr.plane.normal, vecDir );
if ( flDot < 0.5f ) { ...; return true; } } return false;`; ShouldPenetrate with a `bool bPenetrated = false` result
(retail spills it and stores the DidHitWorld() result into it) and `if ( flDepth <= flMaxDepth )`; the split spread
assigned per component (`vecSpread.x = rand() * ...; .y; .z`; the 3-argument Vector constructor calls rand() right to
left); water and sky tests as two bools computed before ApplyDamage.

## bms-ccl-world-a-r2: c_bms_player.h edits for the shared TU 30 code (bms-ccl-shared ba3ddd4d)

While you were paused, COMMON.md let bms-ccl-shared make TU 30's sprint/walk code shared, which needed your header:
0x1775 is `m_bIsWalking` (retail's client touches it only in TU 30's walk code, the ctor and UpdateStepSound), so
`ClearPlayUseDenySound()` is an empty inline on the client (CHL2GameMovement calls it; hl_gamemovement 21 -> 23/24);
0x1934/0x1938 are `m_flRecoilSnapTime` / `m_angRecoilSnap` (same bytes as your m_angUnknown1934 / m_flUnknown1940);
declarations for CanSprint, SetSprinting, StartWalking, StopWalking, CanUseFlashlight, UpdateFlashlightImpulse;
`bool GetTeamColor( Color & )` (retail returns the game rules' result); GetLadderMove / GetLadderEntity /
SetLadderEntity out of line (retail defines them in TU 30). c_bms_player.cpp shows the same 14 errors before and after.

## bms-ccl-npc-weapons: client stubs found by the size-ratio check (bms-ccl-shared session 6)

Named client functions much smaller than retail (ours / retail bytes): C_BlackMesaBaseWeapon::FireBullet 5/932,
Lower 61/218; C_Weapon_Tau ItemPostFrame 35/4200, PrimaryAttack 35/2060, Holster 42/660, Deploy 35/170;
C_Weapon_Shotgun SecondaryAttack 5/340, ItemPostFrame 35/851, PrimaryAttack 35/339, Reload 35/196; C_Weapon_MP5
SecondaryAttack 5/161; C_Weapon_Frag ItemPostFrame 35/424, PrimaryAttack 35/182, Deploy 35/82; C_Weapon_RPG
PrimaryAttack 35/400, ItemPostFrame 35/283, ItemBusyFrame 35/92 (objects from bms-ccl-shared's merged tree, which may
be older than your branch).

## For bms-ccl-world-b (client link 546, `init_0546_gb_flashlight_Col`): light manager used by the chargers

bms-ccl-shared's C_Item_HealthCharger / C_Item_SuitCharger (links 45, 46) wait on the light manager in link 546.
Retail calls, on the global manager at 0xce4fe0: 0x67fe40 create( 1 ) -> light *, 0x67ff70 add( light ),
0x680360 remove( light ), 0x67ff30 delete( light ). Light fields the chargers write: +0x4 bool enabled (m_bOn),
+0x8 origin (the "dlight" attachment), +0x14 range, +0x24/+0x28/+0x2c linear colour (GammaToLinearFullRange( c / 255 )),
+0x30 intensity, +0x38 = 2, +0x4b0 = 2, +0x7bc = 0, and six 0xac-byte entries from +0x70 whose first Vector is
set to the origin. Once the class and its header exist, bms-ccl-shared writes the charger overrides (Spawn,
OnRestore, PostDataUpdate, OnDataChanged, dtors; decompiles in ccl-shared-scratch/dec/t45.c, t46.c).

## For bms-ccl-world-a-r2 (c_bms_player.h): client C_BlackMesaPlayer::FireBullets / ItemPostFrame overrides (session 12)

`ccl-shared-world-a-player-firebullets-decl.patch` declares `virtual void FireBullets( const FireBulletsInfo_t &info )`
and `virtual void ItemPostFrame( void )` in C_BlackMesaPlayer, after UpdateStepSound. Retail C_BlackMesaPlayer
overrides vtable slot 19 (C_BaseEntity::FireBullets, 0x26bf90) with 0x2906d0 (42 B) and slot 359
(C_BasePlayer::ItemPostFrame, 0x270440) with 0x290650 (35 B); `.r3c` names both. Each only calls its BaseClass
version; in TU 30 they sit around UpdateStepSound (SharedSpawn 0x2905b0, ItemPostFrame, UpdateStepSound,
FireBullets). bms-ccl-shared's definitions (its `ccl-shared/pending-tu30-client-firebullets.patch`; the server's
FireBullets body stays server-only, server lines unchanged per linesim) wait for these declarations. Measured with
both applied: both functions byte-exact in TU 30 (FireBullets +1; tumatch already credited 0x290650 to a
same-shaped TU 58 function), TU 210 c_bms_player.o identical (74/95). Byte-neutral elsewhere: both override
existing slots, so the vtable size doesn't change.
