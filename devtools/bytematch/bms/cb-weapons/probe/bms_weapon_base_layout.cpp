// Layout and vtable probe for CBlackMesaBaseWeapon (retail offsets from the datadesc, send
// tables and constructor; CWeapon_Crowbar/Glock/MP5 are 1460 bytes and add no members).
// Needs the cb-weapons-basecombatweapon request applied. Compile with PROBE_OBJ=1 and run
// vtcheck.py on the object.
#include "cbase.h"
#include "bms_weapon_base.h"

#define CHECK( m, off ) static_assert( offsetof( Probe, m ) == off, #m )
static_assert( sizeof( CBaseCombatWeapon ) == 1440, "CBaseCombatWeapon" );
static_assert( sizeof( CBlackMesaBaseWeapon ) == 1460, "CBlackMesaBaseWeapon" );

struct Probe : public CBlackMesaBaseWeapon
{
	static void Check()
	{
		CHECK( m_bReleasedAttack1Button, 0x5a0 ); CHECK( m_bReleasedAttack2Button, 0x5a1 );
		CHECK( m_bHoldingAttack1Button, 0x5a2 ); CHECK( m_bHoldingAttack2Button, 0x5a3 );
		CHECK( m_flNextFidget, 0x5a4 ); CHECK( m_bIsLowered, 0x5a8 );
		CHECK( m_iMuzzleAttachment, 0x5ac ); CHECK( m_bFirstDeploy, 0x5b0 );
	}
};

ServerClass *CBlackMesaBaseWeapon::GetServerClass() { return NULL; }
