//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Takes one weapon away from the !activator. The ammo stays.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CPointWeaponStrip : public CLogicalEntity
{
public:
	DECLARE_CLASS( CPointWeaponStrip, CLogicalEntity );
	DECLARE_DATADESC();

	void InputStripWeapon( inputdata_t &inputdata );

private:
	int m_iWeaponToStrip;
};

LINK_ENTITY_TO_CLASS( point_weaponstrip, CPointWeaponStrip );

BEGIN_DATADESC( CPointWeaponStrip )
	// A WEAPON_ number (bms_shareddefs.h): 0 357, 1 crossbow, 2 crowbar, 3 frag, 4 glock, 5 gluon, 6 hivehand,
	// 7 mp5, 8 rpg, 9 satchel, 10 shotgun, 11 snark, 12 tau, 13 tripmine.
	DEFINE_KEYFIELD( m_iWeaponToStrip, FIELD_INTEGER, "Weapon" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "StripWeapon", InputStripWeapon ),
END_DATADESC()

void CPointWeaponStrip::InputStripWeapon( inputdata_t &inputdata )
{
	if ( !inputdata.pActivator || !inputdata.pActivator->MyCombatCharacterPointer() )
		return;

	CBaseCombatCharacter *pCharacter = dynamic_cast< CBaseCombatCharacter * >( inputdata.pActivator );
	if ( !pCharacter )
		return;

	CBlackMesaBaseWeapon *pActiveWeapon = dynamic_cast< CBlackMesaBaseWeapon * >( pCharacter->GetActiveWeapon() );
	if ( pActiveWeapon && pActiveWeapon->GetWeaponID() == m_iWeaponToStrip )
	{
		pActiveWeapon->Holster();
		pCharacter->SetActiveWeapon( NULL );
	}

	for ( int i = 0; i < MAX_WEAPONS; i++ )
	{
		// Bug: only finds the first weapon the player owns in each selection slot. The glock and the 357 share one, so
		// with the glock picked up first the 357 is put away if in hand, but never removed.
		CBlackMesaBaseWeapon *pWeapon = dynamic_cast< CBlackMesaBaseWeapon * >( pCharacter->Weapon_GetSlot( i ) );
		if ( pWeapon && pWeapon->GetWeaponID() == m_iWeaponToStrip )
			UTIL_Remove( pWeapon );
	}
}
