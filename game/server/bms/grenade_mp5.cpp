//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: MP5 grenade, explodes on touch. Soldiers launch the same one with the same damage.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basegrenade.h"
#include "te.h"
#include "ipredictionsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Shipped: gravity 400 units/s2, launch speed 1000, 115 damage within 250 units (skill.cfg)
ConVar sk_detenator_mp5_gravity( "sk_detenator_mp5_gravity", "400", FCVAR_NOTIFY );
ConVar sk_detenator_mp5_airspeed( "sk_detenator_mp5_airspeed", "1000", FCVAR_NOTIFY );
ConVar sk_detenator_mp5_plr_dmg( "sk_detenator_mp5_plr_dmg", "100", FCVAR_NOTIFY );
ConVar sk_detenator_mp5_plr_dmg_radius( "sk_detenator_mp5_plr_dmg_radius", "250", FCVAR_NOTIFY );

#define MP5_GRENADE_MODEL	"models/weapons/w_mp5grenade.mdl"
#define MP5_GRENADE_TRAIL	"sprites/mp5trail.vmt"

class CGrenade_MP5 : public CBlackMesaBaseContactGrenade
{
public:
	DECLARE_CLASS( CGrenade_MP5, CBlackMesaBaseContactGrenade );

	virtual void	Precache( void );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
};

LINK_ENTITY_TO_CLASS( grenade_mp5_contact, CGrenade_MP5 );

void CGrenade_MP5::SelectModel( void )
{
	SetModel( MP5_GRENADE_MODEL );
}

void CGrenade_MP5::Precache( void )
{
	PrecacheModel( MP5_GRENADE_TRAIL );
	PrecacheModel( MP5_GRENADE_MODEL );

	BaseClass::Precache();
}

void CGrenade_MP5::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	SetGravity( UTIL_ScaleForGravity( sk_detenator_mp5_gravity.GetFloat() ) );
	SetDamage( sk_detenator_mp5_plr_dmg.GetFloat() );
	m_flDamageRadius = sk_detenator_mp5_plr_dmg_radius.GetFloat();
	m_nDamageType = DMG_BLAST;

	CDisablePredictionFiltering disabler;
	CBroadcastRecipientFilter filter;
	te->BeamFollow( filter, 0.0f, entindex(), modelinfo->GetModelIndex( MP5_GRENADE_TRAIL ), 0, 1.0f, 1.0f, 0.2f, 0.1f, 155, 155, 155, 20 );
}
