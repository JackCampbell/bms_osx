//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: RPG with laser guidance
//
//=============================================================================//

#include "cbase.h"
#include "bms_weapon_base_thrown.h"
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
#define CWeapon_RPG C_Weapon_RPG
#endif

class CWeapon_RPG : public CBlackMesaBaseWeaponThrown
{
public:
	DECLARE_CLASS( CWeapon_RPG, CBlackMesaBaseWeaponThrown );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_RPG()
	{
		m_bLaserOn = false;
		m_hLaserDot = NULL;
	}

	virtual void	Precache( void )
	{
		PrecacheMaterial( "sprites/redglow1.vmt" );
		UTIL_PrecacheOther( "env_laser_dot" );
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_RPG ) );
		UTIL_PrecacheOther( DetenatorIDToClassname( DETENATOR_NUKE ) );
		BaseClass::Precache();
	}

	virtual int		GetWeaponID( void ) const;
#ifndef CLIENT_DLL
	virtual int		CapabilitiesGet( void );
#endif

	virtual bool	HasAnyAmmo( void )
	{
		if ( m_hHomingGrenade.Get() )
			return true;

		return BaseClass::HasAnyAmmo();
	}

	virtual void	OnRestore( void )
	{
		BaseClass::OnRestore();
	}

	virtual void	UpdateOnRemove( void )
	{
		BaseClass::UpdateOnRemove();
	}

	virtual bool	Deploy( void )
	{
		return BaseClass::Deploy();
	}

	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL )
	{
		return BaseClass::Holster( pSwitchingTo );
	}

#ifndef CLIENT_DLL
	virtual void	PrimaryAttackNPC( void )
	{
		BaseClass::PrimaryAttackNPC();
	}
#endif

	virtual void	PrimaryAttack( void )
	{
		BaseClass::PrimaryAttack();
	}

	virtual void	ItemPostFrame( void )
	{
		BaseClass::ItemPostFrame();
	}

	virtual void	ItemBusyFrame( void )
	{
		BaseClass::ItemBusyFrame();
	}

private:
	CNetworkHandle( CBaseEntity, m_hHomingGrenade );
	CNetworkVar( bool, m_bNeedReload );
	CNetworkVar( bool, m_bLaserOn );
	EHANDLE			m_hLaserDot;
};

IMPLEMENT_NETWORKCLASS_ALIASED( Weapon_RPG, DT_Weapon_RPG )

acttable_t	CWeapon_RPG::m_acttable[] = 
{
	{ ACT_RANGE_ATTACK1,               ACT_RANGE_ATTACK_SMG1,               true },
	{ ACT_IDLE,                        ACT_IDLE_SMG1,                       true },
	{ ACT_IDLE_ANGRY,                  ACT_IDLE_ANGRY_SMG1,                 true },
	{ ACT_IDLE_RELAXED,                ACT_IDLE_SMG1_RELAXED,               false },
	{ ACT_IDLE_AGITATED,               ACT_IDLE_ANGRY_SMG1,                 false },
	{ ACT_RUN_RELAXED,                 ACT_RUN_RIFLE_RELAXED,               false },
	{ ACT_IDLE_AIM_RELAXED,            ACT_IDLE_SMG1_RELAXED,               false },
	{ ACT_IDLE_AIM_AGITATED,           ACT_IDLE_ANGRY_SMG1,                 false },
	{ ACT_WALK_AIM_RELAXED,            ACT_WALK_RIFLE_RELAXED,              false },
	{ ACT_RUN_AIM_RELAXED,             ACT_RUN_RIFLE_RELAXED,               false },
	{ ACT_WALK_CROUCH,                 ACT_WALK_CROUCH_RIFLE,               true },
	{ ACT_RUN,                         ACT_RUN_RIFLE,                       true },
	{ ACT_RUN_CROUCH,                  ACT_RUN_CROUCH_RIFLE,                true },
	{ ACT_MP_STAND_IDLE,               ACT_BMMP_IDLE_RPG,                   false },
	{ ACT_MP_RUN,                      ACT_BMMP_RUN_RPG,                    false },
	{ ACT_MP_CROUCH_IDLE,              ACT_BMMP_IDLE_CROUCH_RPG,            false },
	{ ACT_MP_CROUCHWALK,               ACT_BMMP_WALK_CROUCH_RPG,            false },
	{ ACT_MP_GESTURE_RANGE_ATTACK,     ACT_BMMP_GESTURE_RANGE_ATTACK_RPG,   false },
	{ ACT_MP_GESTURE_RELOAD,           ACT_BMMP_GESTURE_RELOAD_RPG,         false },
	{ ACT_MP_JUMP,                     ACT_BMMP_JUMP_RPG,                   false },
	{ ACT_MP_JUMP_START,               ACT_BMMP_JUMP_START_RPG,             false },
	{ ACT_MP_JUMP_FLOAT,               ACT_BMMP_JUMP_FLOAT_RPG,             false },
	{ ACT_MP_JUMP_LAND,                ACT_BMMP_JUMP_LAND,                  false },
	{ ACT_MP_SWIM,                     ACT_BMMP_SWIM_RPG,                   false },
};

IMPLEMENT_ACTTABLE( CWeapon_RPG );

BEGIN_DATADESC( CWeapon_RPG )
	DEFINE_FIELD( m_hHomingGrenade, FIELD_EHANDLE ),
	DEFINE_FIELD( m_bLaserOn, FIELD_BOOLEAN ),
END_DATADESC()

BEGIN_NETWORK_TABLE( CWeapon_RPG, DT_Weapon_RPG )
#ifdef CLIENT_DLL
	RecvPropEHandle( RECVINFO( m_hHomingGrenade ) ),
	RecvPropBool( RECVINFO( m_bNeedReload ) ),
	RecvPropBool( RECVINFO( m_bLaserOn ) ),
#else
	SendPropEHandle( SENDINFO( m_hHomingGrenade ) ),
	SendPropBool( SENDINFO( m_bNeedReload ) ),
	SendPropBool( SENDINFO( m_bLaserOn ) ),
#endif
END_NETWORK_TABLE()

LINK_ENTITY_TO_CLASS( weapon_rpg, CWeapon_RPG );

int CWeapon_RPG::GetWeaponID( void ) const
{
	return WEAPON_RPG;
}

#ifndef CLIENT_DLL
int CWeapon_RPG::CapabilitiesGet( void )
{
	return bits_CAP_WEAPON_RANGE_ATTACK1;
}
#endif
