//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Satchel charge once thrown. weapon_satchel.cpp sets it off and picks it up again.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basegrenade.h"
#include "player_pickup.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_detenator_satchel_airspeed( "sk_detenator_satchel_airspeed", "420", FCVAR_NOTIFY );
// No effect, like friction: the satchel is a physics object and those only apply to other movement
ConVar sk_detenator_satchel_gravity( "sk_detenator_satchel_gravity", "400", FCVAR_NOTIFY );
ConVar sk_detenator_satchel_friction( "sk_detenator_satchel_friction", "0.2", FCVAR_NOTIFY );
ConVar sk_detenator_satchel_elasticity( "sk_detenator_satchel_elasticity", "0.45", FCVAR_NOTIFY );
// Shipped: 150 damage within 300 units (skill.cfg)
ConVar sk_detenator_satchel_plr_dmg( "sk_detenator_satchel_plr_dmg", "100", FCVAR_NOTIFY );
ConVar sk_detenator_satchel_plr_dmg_radius( "sk_detenator_satchel_plr_dmg_radius", "250", FCVAR_NOTIFY );

#define SATCHEL_MODEL	"models/weapons/w_satchel.mdl"

class CGrenade_Satchel : public CBlackMesaBaseGrenade, public CDefaultPlayerPickupVPhysics
{
public:
	DECLARE_CLASS( CGrenade_Satchel, CBlackMesaBaseGrenade );

	virtual void	Precache( void );
	virtual bool	CanBePickedUp( void ) const;
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );

	virtual bool	HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer );
	virtual float	GetCarryDistanceOffset( void );
	virtual QAngle	PreferredCarryAngles( void );
};

LINK_ENTITY_TO_CLASS( grenade_satchel, CGrenade_Satchel );

bool CGrenade_Satchel::HasPreferredCarryAnglesForPlayer( CBasePlayer *pPlayer )
{
	return true;
}

float CGrenade_Satchel::GetCarryDistanceOffset( void )
{
	return -30.0f;
}

bool CGrenade_Satchel::CanBePickedUp( void ) const
{
	return true;
}

QAngle CGrenade_Satchel::PreferredCarryAngles( void )
{
	return QAngle( 90, 180, 0 );
}

void CGrenade_Satchel::SelectModel( void )
{
	SetModel( SATCHEL_MODEL );
}

void CGrenade_Satchel::Precache( void )
{
	PrecacheModel( SATCHEL_MODEL );

	BaseClass::Precache();
}

void CGrenade_Satchel::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	SetDamage( sk_detenator_satchel_plr_dmg.GetFloat() );
	m_flDamageRadius = sk_detenator_satchel_plr_dmg_radius.GetFloat();
	SetGravity( UTIL_ScaleForGravity( sk_detenator_satchel_gravity.GetFloat() ) );
	SetFriction( sk_detenator_satchel_friction.GetFloat() );
	SetElasticity( sk_detenator_satchel_elasticity.GetFloat() );
	m_nDamageType = DMG_BLAST;
}
