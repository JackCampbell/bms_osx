//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Headcrab latched onto the player's head
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base.h"
#include "bms_shareddefs.h"
#include "npcevent.h"

#ifndef CLIENT_DLL
#include "bms_player.h"
#include "gib.h"
#endif
#ifdef CLIENT_DLL
#include "c_bms_player.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef CLIENT_DLL
#define CWeapon_Headcrab C_Weapon_Headcrab
#endif

class CWeapon_Headcrab : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CWeapon_Headcrab, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	virtual int		GetWeaponID( void ) const;
	virtual bool	VisibleInWeaponSelection( void );
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL );
	virtual bool	IsMeleeWeapon( void ) const;

	virtual void	PrimaryAttack( void )
	{
		WeaponSound( SPECIAL2 );
		SendWeaponAnim( RandomInt( 0, (int)( 6.0f - clamp( gpGlobals->curtime - m_flPickupTime, 0.0f, 6.0f ) ) ) == 0 ? ACT_VM_HOLSTER : ACT_VM_PRIMARYATTACK );
		SetNextPrimaryAttack( gpGlobals->curtime + 0.15f + SequenceDuration(), false );
	}

	void			HeadcrabThink( void )
	{
		CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
		if ( !pPlayer )
			return;

		if ( pPlayer->GetWaterLevel() >= WL_Eyes && GetActivity() != ACT_VM_HOLSTER )
		{
			SendWeaponAnim( ACT_VM_HOLSTER );
			SetNextPrimaryAttack( FLT_MAX, false );
			return;
		}

		if ( gpGlobals->curtime > m_flNextDamage )
		{
			WeaponSound( SPECIAL1 );

#ifndef CLIENT_DLL
			if ( pPlayer->OnTakeDamage( CTakeDamageInfo( this, this, 2.0f, DMG_SLASH ) ) > 0 )
			{
				m_flNextDamage = gpGlobals->curtime + RandomFloat( 0.5f, 1.25f );
			}
#endif
		}

		pPlayer->ViewPunch( QAngle( RandomFloat( -3.0f, 3.0f ), RandomFloat( -7.5f, 7.5f ), 0 ) );
	}

	virtual void	ItemPostFrame( void )
	{
		HeadcrabThink();
		BaseClass::ItemPostFrame();
	}

	virtual void	ItemBusyFrame( void )
	{
		HeadcrabThink();
		BaseClass::ItemBusyFrame();
	}

	virtual void	OnPickedUp( CBaseCombatCharacter *pNewOwner )
	{
		BaseClass::OnPickedUp( pNewOwner );

		m_flNextDamage = gpGlobals->curtime;
		m_flNextPrimaryAttack = gpGlobals->curtime;
		m_flPickupTime = gpGlobals->curtime;
		m_hLastWeapon = pNewOwner->GetActiveWeapon();

		pNewOwner->Weapon_Switch( this );
	}

#ifndef CLIENT_DLL
	virtual void	Operator_HandleAnimEvent( animevent_t *pEvent, CBaseCombatCharacter *pOperator )
	{
		if ( pEvent->Event() == EVENT_WEAPON_THROW )
		{
			UTIL_Remove( this );

			CBlackMesaPlayer *pPlayer = GetBlackMesaPlayer();
			if ( pPlayer )
			{
				if ( m_hLastWeapon.Get() )
				{
					pPlayer->Weapon_Switch( m_hLastWeapon.Get() );
				}
				else
				{
					pPlayer->SwitchToNextBestWeapon( NULL );
				}
			}

			pPlayer = GetBlackMesaPlayer();
			if ( pPlayer )
			{
				Vector vecForward, vecRight, vecUp;
				pPlayer->GetVectors( &vecForward, &vecRight, &vecUp );

				CreateRagGib( GetWorldModel(), pPlayer->EyePosition() + ( vecRight * 10.0f + vecUp * -10.0f ), EyeAngles(), vecForward * 4500.0f + vecUp * 1125.0f, 15.0f, false );
			}
		}

		BaseClass::Operator_HandleAnimEvent( pEvent, pOperator );
	}
#endif

private:
	float			m_flNextDamage;
	float			m_flPickupTime;
	CHandle< CBaseCombatWeapon > m_hLastWeapon;
};

BEGIN_DATADESC( CWeapon_Headcrab )
	DEFINE_FIELD( m_flNextDamage, FIELD_FLOAT ),
	DEFINE_FIELD( m_flPickupTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_hLastWeapon, FIELD_EHANDLE ),
END_DATADESC()

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_Headcrab, DT_Weapon_Headcrab )

BEGIN_NETWORK_TABLE( CWeapon_Headcrab, DT_Weapon_Headcrab )
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( weapon_headcrab, CWeapon_Headcrab );

bool CWeapon_Headcrab::VisibleInWeaponSelection( void )
{
	return false;
}

bool CWeapon_Headcrab::Holster( CBaseCombatWeapon *pSwitchingTo )
{
	return IsMarkedForDeletion();
}

bool CWeapon_Headcrab::IsMeleeWeapon( void ) const
{
	return true;
}

int CWeapon_Headcrab::GetWeaponID( void ) const
{
	return WEAPON_HEADCRAB;
}
