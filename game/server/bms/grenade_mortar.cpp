//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Mortar shells of env_mortar_launcher. Small and large do the same damage; only the particle differs.
//			The shell itself never warns NPCs, the launcher does that at the target.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basegrenade.h"
#include "soundenvelope.h"
#include "SpriteTrail.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern const char *g_pModelNameLaser;

// Shipped: 15 damage within 400 units (skill.cfg). A launcher can override both.
ConVar sk_grenade_mortar_dmg( "sk_grenade_mortar_dmg", "60", 0 );
ConVar sk_grenade_mortar_range( "sk_grenade_mortar_range", "60", 0 );
// No effect, and neither does shakeradius: shells explode on touch, which never shakes the screen
ConVar sk_grenade_mortar_shakeduration( "sk_grenade_mortar_shakeduration", "60", 0 );
ConVar sk_grenade_mortar_shakeradius( "sk_grenade_mortar_shakeradius", "60", 0 );
// No effect, like track_drag and max_speed: shells do not steer
ConVar sk_grenade_mortar_track_acceleration( "sk_grenade_mortar_track_acceleration", "400", FCVAR_NOTIFY );
ConVar sk_grenade_mortar_track_drag( "sk_grenade_mortar_track_drag", "0.8", FCVAR_NOTIFY );
ConVar sk_grenade_mortar_max_speed( "sk_grenade_mortar_max_speed", "2000", FCVAR_NOTIFY );
// The launcher also aims with this, so changing it keeps the shells on target
ConVar sk_grenade_mortar_gravity( "sk_grenade_mortar_gravity", "400", FCVAR_NOTIFY );

class CGrenade_BaseMortar : public CBlackMesaBaseContactGrenade
{
public:
	DECLARE_CLASS( CGrenade_BaseMortar, CBlackMesaBaseContactGrenade );
	DECLARE_DATADESC();

	CGrenade_BaseMortar()
	{
		m_pSoundTrail = NULL;
		m_pSpriteTrail = NULL;
	}
	~CGrenade_BaseMortar();

	virtual void	Precache( void );
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	DispatchExplodeDecal( trace_t *pTrace );
	virtual void	DispatchExplodeSound( void );
	virtual bool	ShouldMakeDangerSound( void ) const;
	virtual int		GetDangerSoundFlags( void ) const;

	virtual const char *SoundDetonateName( void ) const;
	virtual const char *SoundLaunchName( void ) const;
	virtual const char *SoundTrailName( void ) const;
	virtual const char *ParticleExplodeName( void ) const;
	virtual const char *ModelName( void ) const;
	virtual void	MortarTouch( CBaseEntity *pOther );

	void			InputOverrideDamage( inputdata_t &inputdata );
	void			InputOverrideDamageRadius( inputdata_t &inputdata );

protected:
	CSoundPatch		*m_pSoundTrail;
	CSpriteTrail	*m_pSpriteTrail;
};

class CGrenade_Mortar_Small : public CGrenade_BaseMortar
{
public:
	DECLARE_CLASS( CGrenade_Mortar_Small, CGrenade_BaseMortar );

	virtual const char *SoundDetonateName( void ) const;
	virtual const char *SoundLaunchName( void ) const;
	virtual const char *SoundTrailName( void ) const;
	virtual const char *ParticleExplodeName( void ) const;
};

class CGrenade_Mortar_Large : public CGrenade_BaseMortar
{
public:
	DECLARE_CLASS( CGrenade_Mortar_Large, CGrenade_BaseMortar );

	virtual const char *SoundDetonateName( void ) const;
	virtual const char *SoundLaunchName( void ) const;
	virtual const char *SoundTrailName( void ) const;
	virtual const char *ParticleExplodeName( void ) const;
};

BEGIN_DATADESC( CGrenade_BaseMortar )
	DEFINE_FUNCTION( MortarTouch ),
	DEFINE_FIELD( m_pSpriteTrail, FIELD_CLASSPTR ),
	DEFINE_SOUNDPATCH( m_pSoundTrail ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "overridedamage", InputOverrideDamage ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "overridedamageradius", InputOverrideDamageRadius ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( grenade_mortar, CGrenade_Mortar_Small );
LINK_ENTITY_TO_CLASS( grenade_mortar_small, CGrenade_Mortar_Small );
LINK_ENTITY_TO_CLASS( grenade_mortar_large, CGrenade_Mortar_Large );

const char *CGrenade_BaseMortar::SoundDetonateName( void ) const
{
	return "grenade_mortar.Detonate";
}

const char *CGrenade_BaseMortar::SoundLaunchName( void ) const
{
	return "grenade_mortar.Launch";
}

const char *CGrenade_BaseMortar::SoundTrailName( void ) const
{
	return "grenade_mortar.Trail";
}

const char *CGrenade_BaseMortar::ParticleExplodeName( void ) const
{
	return "grenade_mortar_explode";
}

const char *CGrenade_BaseMortar::ModelName( void ) const
{
	return "models/weapons/w_mp5grenade.mdl";
}

bool CGrenade_BaseMortar::ShouldMakeDangerSound( void ) const
{
	return false;
}

int CGrenade_BaseMortar::GetDangerSoundFlags( void ) const
{
	return 0;
}

void CGrenade_BaseMortar::SelectModel( void )
{
	SetModel( ModelName() );
}

void CGrenade_BaseMortar::InputOverrideDamage( inputdata_t &inputdata )
{
	SetDamage( inputdata.value.Float() );
}

void CGrenade_BaseMortar::InputOverrideDamageRadius( inputdata_t &inputdata )
{
	m_flDamageRadius = inputdata.value.Float();
}

const char *CGrenade_Mortar_Small::SoundDetonateName( void ) const
{
	return "grenade_mortar.Detonate";
}

const char *CGrenade_Mortar_Small::SoundLaunchName( void ) const
{
	return "grenade_mortar.Launch";
}

const char *CGrenade_Mortar_Small::SoundTrailName( void ) const
{
	return "grenade_mortar.Trail";
}

const char *CGrenade_Mortar_Small::ParticleExplodeName( void ) const
{
	return "grenade_mortar_explode_small";
}

const char *CGrenade_Mortar_Large::SoundDetonateName( void ) const
{
	return "grenade_mortar.Detonate";
}

const char *CGrenade_Mortar_Large::SoundLaunchName( void ) const
{
	return "grenade_mortar.Launch";
}

const char *CGrenade_Mortar_Large::SoundTrailName( void ) const
{
	return "grenade_mortar.Trail";
}

const char *CGrenade_Mortar_Large::ParticleExplodeName( void ) const
{
	return "grenade_mortar_explode_large";
}

void CGrenade_BaseMortar::Precache( void )
{
	PrecacheScriptSound( SoundDetonateName() );
	PrecacheScriptSound( SoundLaunchName() );
	PrecacheScriptSound( SoundTrailName() );
	PrecacheParticleSystem( ParticleExplodeName() );
	PrecacheParticleSystem( "grenade_mortar_explode" );
	PrecacheModel( ModelName() );

	BaseClass::Precache();
}

void CGrenade_BaseMortar::DispatchExplodeSound( void )
{
	EmitSound( SoundDetonateName() );
}

void CGrenade_BaseMortar::DispatchExplodeDecal( trace_t *pTrace )
{
	QAngle vecAngles;
	VectorAngles( pTrace->plane.normal, vecAngles );
	DispatchParticleEffect( ParticleExplodeName(), WorldSpaceCenter(), vecAngles );

	if ( pTrace->DidHitWorld() )
	{
		UTIL_DecalTrace( pTrace, "Scorch" );
	}

	if ( pTrace->DidHitNonWorldEntity() )
	{
		UTIL_DecalTrace( pTrace, "SmallScorch" );
	}
}

void CGrenade_BaseMortar::MortarTouch( CBaseEntity *pOther )
{
	// Other projectiles vanish when they touch the sky. A mortar shell keeps going and comes down again.
	if ( GetTouchTrace().surface.flags & SURF_SKY )
		return;

	BaseClass::ExplodeTouch( pOther );
}

CGrenade_BaseMortar::~CGrenade_BaseMortar()
{
	if ( m_pSoundTrail )
	{
		CSoundEnvelopeController::GetController().Shutdown( m_pSoundTrail );
		m_pSoundTrail = NULL;
	}
}

void CGrenade_BaseMortar::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	m_bShouldAttempNearMiss = true;

	SetDamage( sk_grenade_mortar_dmg.GetFloat() );
	m_flDamageRadius = sk_grenade_mortar_range.GetFloat();
	m_flShakeRadius = sk_grenade_mortar_shakeradius.GetFloat();
	SetGravity( UTIL_ScaleForGravity( sk_grenade_mortar_gravity.GetFloat() ) );
	m_nDamageType = DMG_BLAST;

	EmitSound( SoundLaunchName() );

	SetTouch( &CGrenade_BaseMortar::MortarTouch );

	CSoundParameters params;
	if ( GetParametersForSound( SoundTrailName(), params, NULL ) )
	{
		EmitSound_t ep;
		ep.m_nChannel = params.channel;
		ep.m_pSoundName = params.soundname;
		ep.m_flVolume = params.volume;
		ep.m_SoundLevel = params.soundlevel;
		ep.m_nFlags = 0;
		ep.m_nPitch = params.pitch;
		ep.m_pOrigin = &GetAbsOrigin();

		CPASAttenuationFilter filter( this, 0.8f );
		m_pSoundTrail = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), ep );
		if ( m_pSoundTrail )
		{
			CSoundEnvelopeController::GetController().Play( m_pSoundTrail, ep.m_flVolume, ep.m_nPitch, 1.0f );
		}
	}

	m_pSpriteTrail = CSpriteTrail::SpriteTrailCreate( g_pModelNameLaser, GetLocalOrigin(), false );
	if ( m_pSpriteTrail )
	{
		m_pSpriteTrail->SetAttachment( this, 0 );
		m_pSpriteTrail->SetTransparency( kRenderTransAdd, 255, 221, 127, 200, kRenderFxNone );
		m_pSpriteTrail->SetStartWidth( 1.75f );
		m_pSpriteTrail->SetLifeTime( 1.5f );
	}
}
