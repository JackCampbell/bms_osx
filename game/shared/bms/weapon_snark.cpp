//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Snark. Throws a live npc_snark; its bite and lifetime are in game/server/bms/npc_snark.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_thrown.h"
#include "npcevent.h"
#include "bms_shareddefs.h"

#ifndef CLIENT_DLL
#include "ai_basenpc.h"
#include "bms_player.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_Snark C_Weapon_Snark
#endif

#ifndef CLIENT_DLL
// Units per second forward and up, for attack 1 (throw) and attack 2 (lob). Not in skill.cfg, so these are used.
static ConVar sk_weapon_snark_throw_fspeed( "sk_weapon_snark_throw_fspeed", "750", 0 );
static ConVar sk_weapon_snark_throw_uspeed( "sk_weapon_snark_throw_uspeed", "225", 0 );
static ConVar sk_weapon_snark_lob_fspeed( "sk_weapon_snark_lob_fspeed", "500", 0 );
static ConVar sk_weapon_snark_lob_uspeed( "sk_weapon_snark_lob_uspeed", "100", 0 );
#endif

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
#ifndef CLIENT_DLL
		pPlayer->m_PainSoundTimer.Invalidate();
#endif

		SendWeaponAnim( ACT_VM_THROW );
		SetNextPrimaryAttack( gpGlobals->curtime + 0.25f, false );	// seconds, fixed; no .dmx value changes it
		SetNextReload( gpGlobals->curtime + SequenceDuration() );
		WeaponSound( SINGLE );

#ifndef CLIENT_DLL
		pPlayer->OnMyWeaponFired( this );
#endif
	}

	virtual void	SecondaryAttack( void )
	{
		if ( !HasAnyAmmo() )
			return;

		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
#ifndef CLIENT_DLL
		pPlayer->m_PainSoundTimer.Invalidate();
#endif

		SendWeaponAnim( ACT_VM_SECONDARYATTACK );
		WeaponSound( SINGLE );
		SetNextSecondaryAttack( gpGlobals->curtime + 0.25f, false );
		SetNextReload( gpGlobals->curtime + SequenceDuration() );

#ifndef CLIENT_DLL
		pPlayer->OnMyWeaponFired( this );
#endif
	}

#ifndef CLIENT_DLL
	void			ThrowSnark( CBaseCombatCharacter *pOperator, float flForwardSpeed, float flUpSpeed )
	{
		Vector vecVelocity( 0, 0, 0 );
		AngularImpulse angImpulse( 0, 0, 0 );

		if ( pOperator )
		{
			QAngle angAim;
			pOperator->GetAimAngles( angAim );

			Vector vecForward, vecUp;
			AngleVectors( angAim, &vecForward, NULL, &vecUp );

			vecVelocity = vecForward * flForwardSpeed + vecUp * flUpSpeed;
			// Running adds slightly more than the thrower's real speed
			vecVelocity += pOperator->GetAbsVelocity() * 1.2f;
			angImpulse = AngularImpulse( 750, RandomFloat( -750, 750 ), 0 );

			pOperator->RemoveAmmo( 1, GetPrimaryAmmoType() );

			CBaseAnimating *pSnark = CreateWeaponTracedBoneMergeEntity( "npc_snark", GetOwner() );
			if ( pSnark )
			{
				pSnark->ApplyLocalVelocityImpulse( vecVelocity );
				pSnark->ApplyLocalAngularVelocityImpulse( angImpulse );

				if ( g_pGameRules && g_pGameRules->IsMultiplayer() && g_pGameRules->IsTeamplay() )
				{
					CAI_BaseNPC *pNPC = dynamic_cast< CAI_BaseNPC * >( pSnark );
					if ( pNPC && g_pGameRules->IsTeamplay() )
					{
						pNPC->ChangeTeam( pOperator->GetTeamNumber() );
						// Team games: the snark joins the thrower's team but still hates the thrower
						pNPC->AddEntityRelationship( pOperator, D_HT, 99 );
					}
				}
			}
		}
	}

	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
	{
		switch ( pEvent->Event() )
		{
		case EVENT_WEAPON_THROW:
			{
				float flForwardSpeed = sk_weapon_snark_throw_fspeed.GetFloat();
				float flUpSpeed = sk_weapon_snark_throw_uspeed.GetFloat();
				ThrowSnark( pOperator, flForwardSpeed, flUpSpeed );
				break;
			}

		case EVENT_WEAPON_THROW2:
			{
				float flForwardSpeed = sk_weapon_snark_lob_fspeed.GetFloat();
				float flUpSpeed = sk_weapon_snark_lob_uspeed.GetFloat();
				ThrowSnark( pOperator, flForwardSpeed, flUpSpeed );
				break;
			}

		default:
			BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
			break;
		}
	}
#endif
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

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_Snark )
END_PREDICTION_DATA()
#endif

BEGIN_DATADESC( CWeapon_Snark )
END_DATADESC()

LINK_ENTITY_TO_CLASS( weapon_snark, CWeapon_Snark );

int CWeapon_Snark::GetWeaponID( void ) const
{
	return WEAPON_SNARK;
}
