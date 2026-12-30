//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Frag grenade: settings and the animation events that throw it. The attack logic is in weapon_frag.h,
//			the thrown grenade in game/server/bms/grenade_frag.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_thrown.h"
#include "bms_shareddefs.h"
#include "npcevent.h"
#include "weapon_frag.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Fuse in seconds, counted from the end of the pin animation, not from the throw. Speeds are units per second.
// The thrower's own velocity is added on top. The throw speeds are not in skill.cfg, so these defaults are used.
ConVar sk_detenator_frag_fuse_time( "sk_detenator_frag_fuse_time", "3", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_detenator_frag_throw_forward_speed_primary( "sk_detenator_frag_throw_forward_speed_primary", "750.0", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_detenator_frag_throw_up_speed_primary( "sk_detenator_frag_throw_up_speed_primary", "225.0", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_detenator_frag_throw_forward_speed_secondary( "sk_detenator_frag_throw_forward_speed_secondary", "500.0", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_detenator_frag_throw_up_speed_secondary( "sk_detenator_frag_throw_up_speed_secondary", "100.0", FCVAR_NOTIFY | FCVAR_REPLICATED );

acttable_t	CWeapon_Frag::m_acttable[] = 
{
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_GRENADE,               false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_GRENADE,                false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_GRENADE,        false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_GRENADE,        false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_GRENADE, false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_GRENADE,               false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_GRENADE,         false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_GRENADE,         false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_GRENADE,               false },
};

IMPLEMENT_ACTTABLE( CWeapon_Frag );

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Frag, DT_Weapon_Frag )

BEGIN_DATADESC( CWeapon_Frag )
#ifndef CLIENT_DLL
	DEFINE_FIELD( m_flFuseTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flPrimeTime, FIELD_FLOAT ),
#endif
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_Frag, DT_Weapon_Frag )
#ifdef CLIENT_DLL
	RecvPropFloat( RECVINFO( m_flPrimeTime ) ),
	RecvPropBool( RECVINFO( m_bIsThrowing ) ),
#else
	SendPropFloat( SENDINFO( m_flPrimeTime ) ),
	SendPropBool( SENDINFO( m_bIsThrowing ) ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CWeapon_Frag )
	DEFINE_PRED_FIELD_TOL( m_flPrimeTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE, 0.001f ),
END_PREDICTION_DATA()
#endif

LINK_ENTITY_TO_CLASS( weapon_frag, CWeapon_Frag );

#ifndef CLIENT_DLL
void CC_Player_FragSwap( void )
{
	CBasePlayer *pPlayer = ToBasePlayer( UTIL_GetCommandClient() );
	if ( pPlayer )
	{
		CBaseCombatWeapon *pWeapon = pPlayer->GetActiveWeapon();
		if ( pWeapon )
		{
			// Tell the client to stop selecting weapons
			engine->ClientCommand( UTIL_GetCommandClient()->edict(), "cancelselect" );

			const char *strWeaponName = pWeapon->GetName();
			if ( !Q_stricmp( strWeaponName, "weapon_frag" ) )
			{
				pPlayer->SelectLastItem();
			}
			else
			{
				pPlayer->SelectItem( "weapon_frag" );
			}
		}
	}
}

static ConCommand physswap( "swap_frag", CC_Player_FragSwap, "Automatically swaps the current weapon for the frag grenade and back again." );
#endif

#ifndef CLIENT_DLL
void CWeapon_Frag::Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
{
	switch ( pEvent->Event() )
	{
	case EVENT_WEAPON_THROW:							// 3005, overhand throw (attack 1)
		ThrowGrenade( pOperator, sk_detenator_frag_throw_forward_speed_primary.GetFloat(), sk_detenator_frag_throw_up_speed_primary.GetFloat() );
		break;

	case EVENT_WEAPON_THROW2:							// 3013, underhand lob (attack 2)
		ThrowGrenade( pOperator, sk_detenator_frag_throw_forward_speed_secondary.GetFloat(), sk_detenator_frag_throw_up_speed_secondary.GetFloat() );
		break;

	case EVENT_WEAPON_SEQUENCE_FINISHED:				// 3900, pin is out: the fuse starts now
		m_flPrimeTime = gpGlobals->curtime;
		break;

	default:
		BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
		break;
	}
}
#endif

float CWeapon_Frag::GetFuseTime( void ) const
{
	return sk_detenator_frag_fuse_time.GetFloat();
}

int CWeapon_Frag::GetWeaponID( void ) const
{
	return WEAPON_FRAG;
}
