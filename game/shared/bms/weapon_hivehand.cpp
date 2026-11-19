//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Hivehand
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"
#include "npcevent.h"
#include "ammodef.h"
#include "in_buttons.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_HiveHand C_Weapon_HiveHand
#endif

ConVar sk_weapon_hivehand_plr_regen_attack_delay( "sk_weapon_hivehand_plr_regen_attack_delay", "0.5", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_hivehand_plr_regen_tick( "sk_weapon_hivehand_plr_regen_tick", "0.2", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_hivehand_plr_secondary_radius( "sk_weapon_hivehand_plr_secondary_radius", "0.025", FCVAR_NOTIFY | FCVAR_REPLICATED );
ConVar sk_weapon_hivehand_plr_secondary_phase( "sk_weapon_hivehand_plr_secondary_phase", "8", FCVAR_NOTIFY | FCVAR_REPLICATED, "", true, 1.0f, false, 0.0f );

class CWeapon_HiveHand : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CWeapon_HiveHand, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_HiveHand()
	{
		m_flRegenAmmoTimer = 0;
		m_iPhase = 0;
	}

	virtual void	Precache( void )
	{
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_HORNET ) );
		PrecacheParticleSystem( "weapon_hgun_vent_fire" );
		BaseClass::Precache();
	}

	virtual int		GetWeaponID( void ) const;

	virtual float	GetWeaponFov( void ) const
	{
		if ( GetActivity() == ACT_VM_PICKUP )
			return 75.0f;

		return BaseClass::GetWeaponFov();
	}

	virtual bool	Deploy( void )
	{
		bool bRet = BaseClass::Deploy();
		if ( bRet )
		{
			WeaponSound( SPECIAL1 );
			SetThink( NULL );
		}

		return bRet;
	}

	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL )
	{
		bool bRet = BaseClass::Holster( pSwitchingTo );
		if ( bRet )
		{
			CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
			if ( pPlayer )
			{
				SetThink( &CWeapon_HiveHand::RegenAmmoThink );
				SetNextThink( m_flRegenAmmoTimer );

				StopSound( pPlayer->entindex(), "weapon_hivehand.Pickup" );
				StopSound( pPlayer->entindex(), "weapon_hivehand.BackgroundLoop" );
			}
		}

		return bRet;
	}

#ifndef CLIENT_DLL
	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
	{
		switch ( pEvent->Event() )
		{
		case EVENT_WEAPON_THROW:
			{
				CBaseEntity *pGrunt = gEntList.FindEntityByName( NULL, "GRD02_HiveHand" );
				if ( pGrunt && pGrunt->IsAlive() )
				{
					variant_t value;
					value.SetString( AllocPooledString( "hivegoatse:1" ) );
					pGrunt->AcceptInput( "AddContext", this, this, value, 0 );
					pGrunt->DispatchResponse( "TLK_IDLE" );
				}
			}
			break;

		default:
			BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
			break;
		}
	}
#endif

	void			RegenAmmo( void )
	{
		if ( m_iPrimaryAmmoType != -1 )
		{
			CBasePlayer *pPlayer = ToBasePlayer( GetOwnerEntity() );
			if ( pPlayer )
			{
				if ( GetAmmoDef()->MaxCarry( GetPrimaryAmmoType() ) > pPlayer->GetAmmoCount( GetPrimaryAmmoType() ) )
				{
					if ( m_flRegenAmmoTimer < gpGlobals->curtime )
					{
#ifndef CLIENT_DLL
						pPlayer->GiveAmmo( 1, GetPrimaryAmmoType(), true );
#endif
						m_flRegenAmmoTimer = gpGlobals->curtime + sk_weapon_hivehand_plr_regen_tick.GetFloat();
					}
				}
				else
				{
					SetThink( NULL );
				}
			}
		}
	}

	void			RegenAmmoThink( void )
	{
		RegenAmmo();
		SetNextThink( m_flRegenAmmoTimer );
	}

	void			HornetAttack( WeaponAttackMode_t mode )
	{
	}

	virtual void	ItemPostFrame( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		int nButtons = pPlayer->m_nButtons;
		if ( nButtons )
		{
			ResetFidgetTime();
		}

		if ( gpGlobals->curtime > m_flNextPrimaryAttack && pPlayer->GetAmmoCount( GetPrimaryAmmoType() ) > 0 )
		{
			if ( nButtons & IN_ATTACK )
			{
				HornetAttack( WEAPON_ATTACK_PRIMARY );
				return;
			}

			if ( nButtons & IN_ATTACK2 )
			{
				HornetAttack( WEAPON_ATTACK_SECONDARY );
				return;
			}
		}

		RegenAmmo();
		WeaponIdle();
	}

private:
	int				m_iPhase;
	float			m_flRegenAmmoTimer;
};

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_HiveHand, DT_Weapon_HiveHand )

acttable_t	CWeapon_HiveHand::m_acttable[] = 
{
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_HIVEHAND,              false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_HIVEHAND,               false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_HIVEHAND,       false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_HIVEHAND,       false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_HIVEHAND, false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_HIVEHAND,              false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_HIVEHAND,        false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_HIVEHAND,        false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_HIVEHAND,              false },
};

IMPLEMENT_ACTTABLE( CWeapon_HiveHand );

BEGIN_DATADESC( CWeapon_HiveHand )
#ifndef CLIENT_DLL
	DEFINE_THINKFUNC( RegenAmmoThink ),
#endif
	DEFINE_FIELD( m_iPhase, FIELD_INTEGER ),
	DEFINE_FIELD( m_flRegenAmmoTimer, FIELD_TIME ),
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_HiveHand, DT_Weapon_HiveHand )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( weapon_hivehand, CWeapon_HiveHand );

int CWeapon_HiveHand::GetWeaponID( void ) const
{
	return WEAPON_HIVEHAND;
}
