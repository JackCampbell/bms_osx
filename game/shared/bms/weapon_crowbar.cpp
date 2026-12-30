//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar. The swing itself is in bms_weapon_base_melee.cpp.
//			shipped: 10 damage, 56 units reach, next swing 0.25 s after a hit or 0.5 s after a miss (weapon_crowbar.dmx)
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_melee.h"
#include "bms_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_Crowbar C_Weapon_Crowbar
#endif

class CWeapon_Crowbar : public CBlackMesaBaseWeaponMelee
{
public:
	DECLARE_CLASS( CWeapon_Crowbar, CBlackMesaBaseWeaponMelee );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_ACTTABLE();

	virtual int		GetWeaponID( void ) const { return WEAPON_CROWBAR; }
};

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Crowbar, DT_Weapon_Crowbar )

BEGIN_NETWORK_TABLE( CWeapon_Crowbar, DT_Weapon_Crowbar )
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_Crowbar )
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_crowbar, CWeapon_Crowbar );

acttable_t	CWeapon_Crowbar::m_acttable[] = 
{
	{ ACT_MP_STAND_IDLE,				ACT_BMMP_IDLE_CROWBAR,					false },
	{ ACT_MP_RUN,						ACT_BMMP_RUN_CROWBAR,					false },
	{ ACT_MP_CROUCH_IDLE,				ACT_BMMP_IDLE_CROUCH_CROWBAR,			false },
	{ ACT_MP_CROUCHWALK,				ACT_BMMP_WALK_CROUCH_CROWBAR,			false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,		ACT_BMMP_GESTURE_RANGE_ATTACK_CROWBAR,	false },
	{ ACT_MP_JUMP,						ACT_BMMP_JUMP_CROWBAR,					false },
	{ ACT_MP_JUMP_START,				ACT_BMMP_JUMP_START_CROWBAR,			false },
	{ ACT_MP_JUMP_FLOAT,				ACT_BMMP_JUMP_FLOAT_CROWBAR,			false },
	{ ACT_MP_JUMP_LAND,					ACT_BMMP_JUMP_LAND,						false },
	{ ACT_MP_SWIM,						ACT_BMMP_SWIM_CROWBAR,					false },
};

IMPLEMENT_ACTTABLE( CWeapon_Crowbar );
