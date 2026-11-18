//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Snark
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_thrown.h"
#include "bms_shareddefs.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_Snark C_Weapon_Snark
#endif

static ConVar sk_weapon_snark_throw_fspeed( "sk_weapon_snark_throw_fspeed", "750", 0 );
static ConVar sk_weapon_snark_throw_uspeed( "sk_weapon_snark_throw_uspeed", "225", 0 );
static ConVar sk_weapon_snark_lob_fspeed( "sk_weapon_snark_lob_fspeed", "500", 0 );
static ConVar sk_weapon_snark_lob_uspeed( "sk_weapon_snark_lob_uspeed", "100", 0 );

class CWeapon_Snark : public CBlackMesaBaseWeaponThrown
{
public:
	DECLARE_CLASS( CWeapon_Snark, CBlackMesaBaseWeaponThrown );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	virtual int		GetWeaponID( void ) const;

	virtual void	OnRestore( void )
	{
		BaseClass::OnRestore();

		if ( m_iState == WEAPON_IS_ACTIVE )
		{
			Deploy();
		}
	}

	virtual void	PrimaryAttack( void )
	{
		if ( !HasAnyAmmo() )
			return;

		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
		pPlayer->m_PainSoundTimer.Invalidate();

		SendWeaponAnim( ACT_VM_THROW );
		SetNextPrimaryAttack( gpGlobals->curtime + 0.25f, false );
		SetNextReload( gpGlobals->curtime + SequenceDuration() );
		WeaponSound( SINGLE );

		pPlayer->OnMyWeaponFired( this );
	}

	virtual void	SecondaryAttack( void )
	{
		if ( !HasAnyAmmo() )
			return;

		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
		pPlayer->m_PainSoundTimer.Invalidate();

		SendWeaponAnim( ACT_VM_SECONDARYATTACK );
		WeaponSound( SINGLE );
		SetNextSecondaryAttack( gpGlobals->curtime + 0.25f, false );
		SetNextReload( gpGlobals->curtime + SequenceDuration() );

		pPlayer->OnMyWeaponFired( this );
	}

	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
	{
		BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
	}
};

acttable_t	CWeapon_Snark::m_acttable[] = 
{
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_SNARK,                 false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_SNARK,                  false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_SNARK,          false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_SNARK,          false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_SNARK, false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_SNARK,                 false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_SNARK,           false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_SNARK,           false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_SNARK,                 false },
};

IMPLEMENT_ACTTABLE( CWeapon_Snark );

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Snark, DT_Weapon_Snark )

BEGIN_NETWORK_TABLE( CWeapon_Snark, DT_Weapon_Snark )
END_NETWORK_TABLE()

BEGIN_DATADESC( CWeapon_Snark )
END_DATADESC()

LINK_ENTITY_TO_CLASS( weapon_snark, CWeapon_Snark );

int CWeapon_Snark::GetWeaponID( void ) const
{
	return WEAPON_SNARK;
}
