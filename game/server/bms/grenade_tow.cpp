//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: TOW missile of func_tow and func_tow_mp. Not guided: it flies straight to where it was aimed.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "particle_parse.h"
#include "ipredictionsystem.h"
#include "eventqueue.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Shipped (skill.cfg): starts at 1500 units/s, plus 300 per second, up to 3000. 150 damage within 375 units.
ConVar sk_detenator_tow_track_acceleration( "sk_detenator_tow_track_acceleration", "300", FCVAR_NOTIFY );
ConVar sk_detenator_tow_max_speed( "sk_detenator_tow_max_speed", "1500", FCVAR_NOTIFY );
// Only func_tow. func_tow_mp launches with sk_detenator_rpg_intial_speed (shipped: 192).
ConVar sk_detenator_tow_intial_speed( "sk_detenator_tow_intial_speed", "150", FCVAR_NOTIFY );
ConVar sk_detenator_tow_plr_dmg( "sk_detenator_tow_plr_dmg", "150", FCVAR_NOTIFY );
ConVar sk_detenator_tow_plr_dmg_radius( "sk_detenator_tow_plr_dmg_radius", "375", FCVAR_NOTIFY );
ConVar sk_detenator_tow_npc_dmg( "sk_detenator_tow_npc_dmg", "150", FCVAR_NOTIFY );
ConVar sk_detenator_tow_npc_dmg_radius( "sk_detenator_tow_npc_dmg_radius", "375", FCVAR_NOTIFY );

#define TOW_MODEL	"models/props_marines/tow_missile_projectile.mdl"

class CGrenade_Tow : public CBlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( CGrenade_Tow, CBlackMesaBaseProjectile );
	DECLARE_DATADESC();

	virtual void	Precache( void );
	virtual void	Think( void );
	virtual void	UpdateOnRemove( void );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );

	void			InputDeploy( inputdata_t &inputdata );
};

LINK_ENTITY_TO_CLASS( grenade_tow, CGrenade_Tow );

BEGIN_DATADESC( CGrenade_Tow )
	DEFINE_INPUTFUNC( FIELD_VOID, "Deploy", InputDeploy ),
END_DATADESC()

void CGrenade_Tow::SelectModel( void )
{
	SetModel( TOW_MODEL );
}

// Unfolds the fins. Init() sends this input itself, 0.05 s after launch.
void CGrenade_Tow::InputDeploy( inputdata_t &inputdata )
{
	ResetSequence( LookupSequence( "open" ) );
	SetNextThink( gpGlobals->curtime );
}

void CGrenade_Tow::Think( void )
{
	StudioFrameAdvance();

	BaseClass::Think();
}

void CGrenade_Tow::Precache( void )
{
	PrecacheScriptSound( "grenade_tow.TrailLoop" );
	PrecacheParticleSystem( "grenade_tow_trail" );
	PrecacheModel( TOW_MODEL );

	BaseClass::Precache();
}

void CGrenade_Tow::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	if ( pThrower && pThrower->IsPlayer() )
	{
		SetDamage( sk_detenator_tow_plr_dmg.GetFloat() );
		m_flDamageRadius = sk_detenator_tow_plr_dmg_radius.GetFloat();
	}
	else
	{
		SetDamage( sk_detenator_tow_npc_dmg.GetFloat() );
		m_flDamageRadius = sk_detenator_tow_npc_dmg_radius.GetFloat();
	}

	m_flTrackAcceleration = sk_detenator_tow_track_acceleration.GetFloat();
	m_flTrackMaxSpeed = sk_detenator_tow_max_speed.GetFloat();
	m_nDamageType = DMG_BLAST;

	EmitSound( "grenade_tow.TrailLoop" );

	SetThink( &CBlackMesaBaseDetonator::DetonateTrackThink );
	SetTouch( &CBlackMesaBaseDetonator::ExplodeTouch );

	CDisablePredictionFiltering disabler;
	DispatchParticleEffect( "grenade_tow_trail", PATTACH_ABSORIGIN_FOLLOW, this );
	g_EventQueue.AddEvent( this, "Deploy", 0.05f, this, this );
	UTIL_ScreenShake( GetAbsOrigin(), 45.0f, 60.0f, 0.75f, 128.0f, SHAKE_START );
}

void CGrenade_Tow::UpdateOnRemove( void )
{
	StopSound( "grenade_tow.TrailLoop" );

	BaseClass::UpdateOnRemove();
}
