# Notes from bms-server-r2 (send tables, beeece37)

Every server send table in bms-server-r2's own files now matches retail call for call
(`devtools/bytematch/bms/server/callargs.py <retail.so> <obj.o> ServerClassInit...` shows the
constant arguments of each SendProp call, ours vs retail). Client-side counterparts, with the
retail client.so evidence from `datatables/cpp/client/`:

## bms-client-r2 / bms-ccl-* (game/client)

- `C_BasePlayer` (DT_BasePlayer / DT_LocalPlayerExclusive, init_0341): receives
  `m_vecLadderNormal` (+0x138c), `m_ladderSurfaceProps` (+0x1388), `m_hViewEntity` (+0x12cc),
  `m_bShouldDrawPlayerWhileUsingViewEntity` (+0x12d0), `m_quickSwitchFire_originalWeapon`
  (+0x1270), `m_AirFinished` (+0x16c8). CS:GO's c_baseplayer.h declares the ladder normal as
  `CNetworkVector( m_vecLadderNormal )`; gamemovement.cpp uses
  `-static_cast< const Vector & >( player->m_vecLadderNormal )` so both declarations compile.
- `C_BaseEntity` (init_0339): `RecvPropEHandle( RECVINFO( m_hPlayerSimulationOwner ) )` and a
  `DEFINE_PRED_FIELD( m_hPlayerSimulationOwner, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE )`.
- `C_BaseViewModel` (init_0020): `m_ModulationColors` array (server now sends it from
  baseviewmodel_shared.cpp's DT_BaseViewModel, inherited from CBaseAnimating).
- `C_EnvTonemapController` (init_0357): Crowbar next-gen bloom fields `m_bUseNextGenBloom` ...
  `m_fCustomBloomNextGen_exponent`; `C_ShadowControl` (init_0399): `m_bForceBlobs`.
- `HIDEHUD_BITCOUNT` is 15 (game/shared/shareddefs.h); the client lane's `HIDEHUD_BOOTUP`
  (1<<13) fits.
- `CParticleSystem` has two stop types (retail `Q_log2(2)` bits); `STOP_PLAY_ENDCAP` is gone.

## bms-cb-world-r2 (game/server/bms/bms_player.cpp)

`DT_BlackMesaRagdoll` in retail sends the `m_ModulationColors` that `CBlackMesaRagdoll` inherits
from CBaseAnimating (+0x36c), not a member of its own (ours declares
`CNetworkArray( color32, m_ModulationColors, 3 )` again at +0x4bc, shifting every later
field by 12). Drop the duplicate member and use
`SendPropInt( SENDINFO_ARRAY( m_ModulationColors ), 32, SPROP_UNSIGNED, SendProxy_Color32ToInt )`
like baseanimating.cpp; the later props then land on retail's offsets (+0x4cc, +0x4d8, ...).
