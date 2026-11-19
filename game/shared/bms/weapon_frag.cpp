//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Frag grenade
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_thrown.h"
#include "bms_shareddefs.h"
#include "npcevent.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#include "in_buttons.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_Frag C_Weapon_Frag
#endif

ConVar sk_detenator_frag_fuse_time( "sk_detenator_frag_fuse_time", "3", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_detenator_frag_throw_forward_speed_primary( "sk_detenator_frag_throw_forward_speed_primary", "750.0", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_detenator_frag_throw_up_speed_primary( "sk_detenator_frag_throw_up_speed_primary", "225.0", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_detenator_frag_throw_forward_speed_secondary( "sk_detenator_frag_throw_forward_speed_secondary", "500.0", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_detenator_frag_throw_up_speed_secondary( "sk_detenator_frag_throw_up_speed_secondary", "100.0", FCVAR_NOTIFY | FCVAR_REPLICATED );

class CWeapon_Frag : public CBlackMesaBaseWeaponThrown
{
public:
	DECLARE_CLASS( CWeapon_Frag, CBlackMesaBaseWeaponThrown );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_Frag()
	{
		m_bFiresUnderwater = true;
		m_bAltFiresUnderwater = true;
		m_flPrimeTime = FLT_MAX;
		m_bIsThrowing = false;
	}

#ifndef CLIENT_DLL
	virtual void	Precache( void )
	{
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_FRAG ) );
		BaseClass::Precache();
	}
#endif

	virtual int		GetWeaponID( void ) const;

	virtual void	OnSprintEntered( void )
	{
		if ( m_bIsThrowing )
			return;

		BaseClass::OnSprintEntered();
	}

	virtual void	OnSprintLeaved( void )
	{
		if ( m_bIsThrowing )
			return;

		BaseClass::OnSprintLeaved();
	}

	virtual bool	ShouldPlaySprintAnim( void ) const
	{
		return BaseClass::ShouldPlaySprintAnim();
	}

	virtual void	OnRestore( void )
	{
		BaseClass::OnRestore();

		if ( m_iState == WEAPON_IS_ACTIVE )
		{
			Deploy();
		}
	}

#ifdef CLIENT_DLL
	virtual bool	Deploy( void )
	{
		m_bIsThrowing = false;

		bool bRet = BaseClass::Deploy();
		if ( bRet )
		{
			m_flPrimeTime = FLT_MAX;
		}

		return bRet;
	}

	virtual void	PrimaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		m_bIsThrowing = true;
		SendWeaponAnim( ACT_VM_PULLBACK_HIGH );
		WeaponSound( SPECIAL1, 0.0f );
		SetNextPrimaryAttack( FLT_MAX, false );
		SetNextSecondaryAttack( FLT_MAX, false );
		SetWeaponIdleTime( FLT_MAX );
	}

	virtual void	SecondaryAttack( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
		m_bIsThrowing = true;
		SendWeaponAnim( ACT_VM_PULLBACK_LOW );
		WeaponSound( SPECIAL1, 0.0f );
		SetNextPrimaryAttack( FLT_MAX, false );
		SetNextSecondaryAttack( FLT_MAX, false );
		SetWeaponIdleTime( FLT_MAX );
	}

	virtual void	ItemPostFrame( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( pPlayer )
		{
			float flPrimeTime = m_flPrimeTime;
			float flCurTime = gpGlobals->curtime;
			if ( flPrimeTime <= flCurTime )
			{
				float flDelta = flCurTime - flPrimeTime;
				if ( GetFuseTime() <= flDelta || !( pPlayer->m_nButtons & ( IN_ATTACK | IN_ATTACK2 ) ) )
				{
					m_bIsThrowing = false;

					if ( GetActivity() == ACT_VM_PULLBACK_LOW )
					{
						SendWeaponAnim( ACT_VM_SECONDARYATTACK );
					}
					else
					{
						SendWeaponAnim( ACT_VM_THROW );
					}

					WeaponSound( SINGLE, 0.0f, true );
					m_flPrimeTime = FLT_MAX;
					SetNextReload( gpGlobals->curtime + SequenceDuration() );
				}
			}
		}

		BaseClass::ItemPostFrame();
	}

	virtual bool	OnFireEvent( C_BaseViewModel *pViewModel, const Vector &origin, const QAngle &angles, int event, const char *options )
	{
		if ( event == 35 )
		{
			CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
			if ( pPlayer )
			{
				pPlayer->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
			}
		}

		return BaseClass::OnFireEvent( pViewModel, origin, angles, event, options );
	}
#else
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL )
	{
		return BaseClass::Holster( pSwitchingTo );
	}

	virtual bool	Deploy( void )
	{
		return BaseClass::Deploy();
	}

	virtual void	PrimaryAttack( void )
	{
		BaseClass::PrimaryAttack();
	}

	virtual void	SecondaryAttack( void )
	{
		BaseClass::SecondaryAttack();
	}

	virtual void	ItemPostFrame( void )
	{
		BaseClass::ItemPostFrame();
	}

	virtual void	UpdateOnRemove( void )
	{
		BaseClass::UpdateOnRemove();
	}
#endif

#ifndef CLIENT_DLL
	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator );
#endif

	float			GetFuseTime( void ) const;

private:
#ifndef CLIENT_DLL
	float			m_flFuseTime;
#endif
	CNetworkVar( bool, m_bIsThrowing );
	CNetworkVar( float, m_flPrimeTime );
};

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
	SendPropFloat( SENDINFO( m_flPrimeTime ), 0, SPROP_NOSCALE ),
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
	BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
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
