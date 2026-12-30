//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Mine that explodes when touched, shot or told to. func_minefield spawns these,
//			but one can also be placed on its own.
//
//=============================================================================//

#include "cbase.h"
#include "baseanimating.h"
#include "eventqueue.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static ConVar sk_mine_damage( "sk_mine_damage", "0", 0 );	// shipped: 50 (skill.cfg); also the strength of the screen shake
ConVar sk_mine_bounds_xy( "sk_mine_bounds_xy", "1", 0 );	// full width of the touch box; shipped: 24 units
static ConVar sk_mine_bounds_z( "sk_mine_bounds_z", "1", 0 );	// full height of the touch box; shipped: 64 units
static ConVar sk_mine_damage_radius( "sk_mine_damage_radius", "0", 0 );	// shipped: 128 units

#define MINE_MODEL			"models/props_st/st_boundingmine.mdl"
#define MINE_CENTER_HEIGHT	30.0f						// units above the origin where the blast starts

class CEnv_Mine : public CBaseAnimating
{
public:
	DECLARE_CLASS( CEnv_Mine, CBaseAnimating );
	DECLARE_DATADESC();

	virtual Vector BodyTarget( const Vector &posSrc, bool bNoisy = true )
	{
		return GetAbsOrigin() + Vector( 0, 0, MINE_CENTER_HEIGHT );
	}

	virtual void TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
	{
		TakeDamage( info );
	}

	void InputDetonate( inputdata_t &inputdata );
	virtual int OnTakeDamage( const CTakeDamageInfo &info );
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void Spawn();
	void ExplodeTouch( CBaseEntity *pOther );
	virtual void Precache();

private:
	void Detonate()
	{
		if ( m_takedamage == DAMAGE_NO )
			return;

		m_iHealth = 0;
		m_takedamage = DAMAGE_NO;
		SetTouch( NULL );

		Vector vecOrigin = GetAbsOrigin() + Vector( 0, 0, MINE_CENTER_HEIGHT );
		float flRadius = sk_mine_damage_radius.GetFloat();
		RadiusDamage( CTakeDamageInfo( this, GetOwnerEntity(), sk_mine_damage.GetFloat(), DMG_BLAST ), vecOrigin, flRadius, CLASS_NONE, NULL );
		UTIL_ScreenShake( vecOrigin, sk_mine_damage.GetFloat(), 150.0f, 1.0f, sk_mine_damage_radius.GetFloat(), SHAKE_START );

		if ( GetOwnerEntity() )
		{
			variant_t value;
			value.SetEntity( this );
			GetOwnerEntity()->AcceptInput( "MineDetonated", this, this, value, 0 );
		}

		EmitSound( "MineExplode.Sound" );
		DispatchParticleEffect( "env_mine_explode", vecOrigin, GetAbsAngles() );
		UTIL_Remove( this );
	}
};

LINK_ENTITY_TO_CLASS( env_mine, CEnv_Mine );

BEGIN_DATADESC( CEnv_Mine )
	DEFINE_FUNCTION( ExplodeTouch ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Detonate", InputDetonate ),
END_DATADESC()

inline void CEnv_Mine::InputDetonate( inputdata_t &inputdata )
{
	Detonate();
}

inline int CEnv_Mine::OnTakeDamage( const CTakeDamageInfo &info )
{
	// Another mine's blast does not set this one off.
	if ( info.GetInflictor() && info.GetInflictor()->GetCollisionGroup() == COLLISION_GROUP_PROJECTILE && info.GetInflictor()->ClassMatches( GetClassname() ) )
		return 0;

	if ( m_iHealth > 0 )
	{
		Event_Killed( info );
	}

	return 1;
}

inline void CEnv_Mine::Event_Killed( const CTakeDamageInfo &info )
{
	m_iHealth = 0;
	SetTouch( NULL );

	// Any damage at all sets it off, after up to a quarter of a second.
	float flDelay = RandomFloat( 0.0f, 0.25f );
	g_EventQueue.CancelEventOn( this, "Detonate" );

	g_EventQueue.AddEvent( this, "Detonate", variant_t(), flDelay, this, this );
}

inline void CEnv_Mine::Spawn()
{
	Precache();
	SetModel( MINE_MODEL );

	AddFlag( FL_GRENADE | FL_OBJECT );
	AddEffects( EF_NOSHADOW );
	SetSolid( SOLID_BBOX );
	AddSolidFlags( FSOLID_NOT_SOLID | FSOLID_TRIGGER | FSOLID_NOT_STANDABLE );
	SetMoveType( MOVETYPE_NONE );

	m_takedamage = DAMAGE_YES;
	m_iHealth = 1;

	float flBoundsXY = sk_mine_bounds_xy.GetFloat() * 0.5f;
	float flBoundsZ = sk_mine_bounds_z.GetFloat() * 0.5f;
	Vector vecBounds( flBoundsXY, flBoundsXY, flBoundsZ );
	SetSize( -vecBounds, vecBounds );

	SetCollisionGroup( COLLISION_GROUP_PROJECTILE );
	SetTouch( &CEnv_Mine::ExplodeTouch );
}

inline void CEnv_Mine::ExplodeTouch( CBaseEntity *pOther )
{
	if ( !pOther->IsSolid() )
		return;

	if ( pOther->IsWorld() )
		return;

	if ( pOther->ClassMatches( GetClassname() ) )
		return;

	if ( !pOther->IsPlayer() && !pOther->IsNPC() && !pOther->VPhysicsGetObject() )
		return;

	if ( pOther->m_takedamage == DAMAGE_NO )
		return;

	Detonate();
}

inline void CEnv_Mine::Precache()
{
	PrecacheParticleSystem( "env_mine_explode" );
	PrecacheModel( MINE_MODEL );
	PrecacheScriptSound( "MineExplode.Sound" );

	BaseClass::Precache();
}
