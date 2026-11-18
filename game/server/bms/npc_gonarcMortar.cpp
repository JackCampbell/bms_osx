//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "baseanimating.h"
#include "baseentity.h"
#include "explode.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_gonarch_mortar_rotation_speed_X( "sk_gonarch_mortar_rotation_speed_X", "12.0", FCVAR_CHEAT, " " );
ConVar sk_gonarch_mortar_rotation_speed_y( "sk_gonarch_mortar_rotation_speed_y", "12.0", FCVAR_CHEAT, " " );

class CBMortar : public CBaseAnimating
{
public:
	DECLARE_CLASS( CBMortar, CBaseAnimating );
	DECLARE_DATADESC();

	CBMortar();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual int OnTakeDamage( CTakeDamageInfo const& a0 );
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void Touch( CBaseEntity* a0 );
	void Animate();
	void Explode_DelayedExplosion( bool bRemove );
	void Explode_ACID();
	void Explode_InstaDeath( CBaseEntity *pOther );

private:
	char	m_pad_lead[1192 - sizeof( CBaseAnimating )];
	float	m_flDmgTime;	// 0x4a8
	float	m_flMagnitude;	// 0x4ac
	float	m_flRadius;	// 0x4b0
	int		m_nType;	// 0x4b4
	float	m_flUnknown4b8;	// 0x4b8
	int		m_iUnknown4bc;	// 0x4bc
	float	m_flUnknown4c0;	// 0x4c0
	float	m_flUnknown4c4;	// 0x4c4
	bool	m_bTouched;	// 0x4c8
	bool	m_bExploded;	// 0x4c9
	int		m_iUnknown4cc;	// 0x4cc
	EHANDLE	m_hTrail;	// 0x4d0
	// sizeof 1236 (0x4d4)
};

class CBSpitWave : public CBaseAnimating
{
public:
	DECLARE_CLASS( CBSpitWave, CBaseAnimating );
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual void Touch( CBaseEntity* a0 );
	void Animate();

	static CBSpitWave *Shoot( CBaseEntity *pOwner, Vector vecStart, Vector vecVelocity, float flDamage, float flRadius );

private:
	char	m_pad_lead[1192 - sizeof( CBaseAnimating )];
	float	m_flDmgTime;	// 0x4a8
	float	m_flDamage;	// 0x4ac
	float	m_flRadius;	// 0x4b0
	int	m_maxFrame;	// 0x4b4
	int	m_iFrame;	// 0x4b8
	CBaseEntity *	pSprite;	// 0x4bc
	// sizeof 1216 (0x4c0)
};

class CGonMortarArea : public CBaseEntity
{
public:
	DECLARE_CLASS( CGonMortarArea, CBaseEntity );
	DECLARE_DATADESC();

	CGonMortarArea()
	{
		m_fSizeX = 0;
	}

	virtual void Spawn();

private:
	char	m_pad_lead[872 - sizeof( CBaseEntity )];
	float	m_fSizeX;	// 0x368
	// sizeof 876 (0x36c)
};

void MortarSpray( const Vector &position, const Vector &direction, int spriteModel, int count, float flUnused )
{
	CPVSFilter filter( position );
	te->SpriteSpray( filter, 0.0, &position, &direction, spriteModel, 200, 80, count );
}

Vector VecCheckSplatTossWave( CBaseEntity *pEnt, const Vector &vecSpot1, Vector vecSpot2, float maxHeight )
{
	Vector vecToss = vecSpot2 - vecSpot1;
	float flSpeed = vecToss.Length() * 0.5f;
	VectorNormalize( vecToss );
	return vecToss * flSpeed;
}

CBMortar::CBMortar()
{
	m_nType = 0;
	m_flUnknown4c0 = 0;
	m_flUnknown4c4 = 0;
	m_flUnknown4b8 = 0;
}

void CBMortar::Explode_DelayedExplosion( bool bRemove )
{
	CBaseEntity *pOwner = GetOwnerEntity();
	ExplosionCreate( GetAbsOrigin(), QAngle( 0, 0, 0 ), pOwner, (int)m_flMagnitude, (int)m_flRadius,
		SF_ENVEXPLOSION_NOFIREBALL | SF_ENVEXPLOSION_NOSMOKE | SF_ENVEXPLOSION_NODECAL | SF_ENVEXPLOSION_NOSPARKS |
		SF_ENVEXPLOSION_NOFIREBALLSMOKE | SF_ENVEXPLOSION_NOPARTICLES | SF_ENVEXPLOSION_NODLIGHTS,
		0.0f, pOwner, -1, NULL, CLASS_ALIEN_MONSTER );

	m_bExploded = true;
	UTIL_Remove( m_hTrail );

	if ( bRemove )
		UTIL_Remove( this );
}

void CBMortar::Explode_InstaDeath( CBaseEntity *pOther )
{
	CBaseEntity *pOwner = GetOwnerEntity();
	DispatchParticleEffect( "mortar_explosion_all_instant", GetAbsOrigin() + Vector( 0, 0, 1 ), QAngle( 0, 0, 0 ) );
	ExplosionCreate( GetAbsOrigin(), QAngle( 0, 0, 0 ), pOwner, (int)m_flMagnitude, (int)m_flRadius,
		SF_ENVEXPLOSION_NOFIREBALL | SF_ENVEXPLOSION_NOSMOKE | SF_ENVEXPLOSION_NODECAL | SF_ENVEXPLOSION_NOSPARKS |
		SF_ENVEXPLOSION_NOFIREBALLSMOKE | SF_ENVEXPLOSION_NOPARTICLES | SF_ENVEXPLOSION_NODLIGHTS,
		0.0f, pOwner, -1, NULL, CLASS_ALIEN_MONSTER );

	m_bExploded = true;
	UTIL_Remove( m_hTrail );
	UTIL_Remove( this );
}

void CBMortar::Explode_ACID()
{
	m_bExploded = true;
	UTIL_Remove( m_hTrail );
	UTIL_Remove( this );
}

void CBMortar::Spawn()
{
	BaseClass::Spawn();
}

void CBMortar::Precache()
{
	BaseClass::Precache();

	switch ( m_nType )
	{
	case 1:
		PrecacheParticleSystem( "mortar_explosion_all" );
		// fall through
	default:
		PrecacheParticleSystem( "mortar_explosion_all_instant" );
		PrecacheParticleSystem( "mortar_trail" );
		PrecacheModel( "models/props_xen/gonarch_bomb.mdl" );
		break;

	case 2:
		PrecacheParticleSystem( "mortar_acid_all" );
		PrecacheModel( "models/props_xen/gonarch_spit_acid.mdl" );
		break;
	}

	PrecacheScriptSound( "NPC_BigMomma.SpitTouch1" );
	PrecacheScriptSound( "NPC_BigMomma.SpitHit1" );
	PrecacheScriptSound( "NPC_BigMomma.SpitHit2" );
}

Class_T CBMortar::Classify()
{
	return CLASS_ALIEN_MONSTER;
}

int CBMortar::OnTakeDamage( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage( a0 );
}

void CBMortar::Event_Killed( const CTakeDamageInfo &info )
{
	SetThink( NULL );
	SetNextThink( TICK_NEVER_THINK );

	BaseClass::Event_Killed( info );

	switch ( m_nType )
	{
	case 1:
		DispatchParticleEffect( "mortar_explosion_all_instant", GetAbsOrigin() + Vector( 0, 0, 1 ), QAngle( 0, 0, 0 ) );
		Explode_DelayedExplosion( true );
		break;

	case 2:
		break;

	default:
		Explode_InstaDeath( UTIL_GetLocalPlayer() );
		break;
	}
}

void CBMortar::Touch( CBaseEntity* a0 )
{
	BaseClass::Touch( a0 );
}

void CBMortar::Animate()
{
}

void CBSpitWave::Spawn()
{
	BaseClass::Spawn();
}

void CBSpitWave::Precache()
{
	BaseClass::Precache();

	PrecacheModel( "sprites/mommaspit.vmt" );
	PrecacheModel( "models/spitball_small.mdl" );

	PrecacheScriptSound( "NPC_BigMomma.SpitTouch1" );
	PrecacheScriptSound( "NPC_BigMomma.SpitHit1" );
	PrecacheScriptSound( "NPC_BigMomma.SpitHit2" );
}

CBSpitWave *CBSpitWave::Shoot( CBaseEntity *pOwner, Vector vecStart, Vector vecVelocity, float flDamage, float flRadius )
{
	CBSpitWave *pSpit = CREATE_ENTITY( CBSpitWave, "bspitwave" );
	pSpit->Precache();
	DispatchSpawn( pSpit );
	pSpit->Activate();
	UTIL_SetOrigin( pSpit, vecStart );
	pSpit->SetAbsVelocity( vecVelocity );
	pSpit->SetOwnerEntity( pOwner );
	pSpit->SetThink( &CBSpitWave::Animate );
	pSpit->SetNextThink( gpGlobals->curtime + 0.1 );
	pSpit->m_flDamage = flDamage;
	pSpit->m_flRadius = flRadius;
	return pSpit;
}

void CBSpitWave::Touch( CBaseEntity* a0 )
{
	BaseClass::Touch( a0 );
}

void CBSpitWave::Animate()
{
}

void CGonMortarArea::Spawn()
{
	BaseClass::Spawn();
}

// Generated by devtools/bytematch/bms/datatables/cppgen.py from server_srv.so.
// Items are in retail construction order.

BEGIN_DATADESC( CBMortar )	// base CBaseAnimating
	DEFINE_FIELD( m_flDmgTime, FIELD_FLOAT ),	// +0x4a8
	DEFINE_FIELD( m_bTouched, FIELD_BOOLEAN ),	// +0x4c8
	DEFINE_FUNCTION( Animate ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( bmortar, CBMortar );	// sizeof 1236

BEGIN_DATADESC( CBSpitWave )	// base CBaseAnimating
	DEFINE_FIELD( m_maxFrame, FIELD_INTEGER ),	// +0x4b4
	DEFINE_FIELD( m_flDmgTime, FIELD_FLOAT ),	// +0x4a8
	DEFINE_FUNCTION( Animate ),
	DEFINE_FIELD( m_iFrame, FIELD_INTEGER ),	// +0x4b8
	DEFINE_FIELD( pSprite, FIELD_CLASSPTR ),	// +0x4bc
END_DATADESC()

LINK_ENTITY_TO_CLASS( bspitwave, CBSpitWave );	// sizeof 1216

BEGIN_DATADESC( CGonMortarArea )	// base CBaseEntity
	DEFINE_KEYFIELD( m_fSizeX, FIELD_FLOAT, "Radius" ),	// +0x368
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_gon_mortar_area, CGonMortarArea );	// sizeof 876

