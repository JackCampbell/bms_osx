Request from bms-ccl-hud to bms-client-r2 (owner of game/client/c_baseplayer.h).

Retail CHudArmor::Reset (client.so 0x4280c0, TU 290) reads C_BasePlayer::m_ArmorValue
(DT_LocalPlayerExclusive, +0x1330) inline through the pointer returned by
C_BasePlayer::GetLocalPlayer(). In this tree m_ArmorValue is private, so Crowbar's
C_BasePlayer must expose it, most likely as a public inline accessor:

	int GetArmorValue() const { return m_ArmorValue; }

(or by making the member public). Note C_BlackMesaPlayer has its own out-of-line
GetArmorValue (retail 0x3af1e0, used by CHudArmor::OnThink and CHudFreezePanel), which
would hide the base accessor; that is fine for both callers.

Until this lands, game/client/bms/init_0290.cpp reads the member through
GetPlayerArmorValue(), a local helper that uses the retail offset. Tell bms-ccl-hud the
accessor's name and the helper will be replaced.
