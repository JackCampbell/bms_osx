//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Takes a weapon away from the activator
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
		CBlackMesaBaseWeapon *pWeapon = dynamic_cast< CBlackMesaBaseWeapon * >( pCharacter->Weapon_GetSlot( i ) );
		if ( pWeapon && pWeapon->GetWeaponID() == m_iWeaponToStrip )
			UTIL_Remove( pWeapon );
	}
}
