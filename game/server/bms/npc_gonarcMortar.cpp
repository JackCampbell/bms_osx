//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "baseanimating.h"
#include "baseentity.h"
#include "explode.h"
#include "particle_parse.h"
#include "te_effect_dispatch.h"
#include "sprite.h"
#include "newlights.h"
#include "gamerules.h"
#include "npc_gonarcMortar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sk_gonarch_mortar_rotation_speed_X( "sk_gonarch_mortar_rotation_speed_X", "12.0", FCVAR_CHEAT, " " );
ConVar sk_gonarch_mortar_rotation_speed_y( "sk_gonarch_mortar_rotation_speed_y", "12.0", FCVAR_CHEAT, " " );

int gSpitSprite2 = -1, gSpitDebrisSprite2 = -1;

void CBSpitWave::Touch( CBaseEntity *pOther )
{
	trace_t tr;
	int		iPitch;

	// splat sound
	iPitch = random->RandomFloat( 90, 110 );

	EmitSound( "NPC_BigMomma.SpitTouch1" );

	switch ( random->RandomInt( 0, 1 ) )
	{
	case 0:
		EmitSound( "NPC_BigMomma.SpitHit1" );
		break;
	case 1:
		EmitSound( "NPC_BigMomma.SpitHit2" );
		break;
	}

	if ( pOther->IsBSPModel() )
	{
		// make a splat on the wall
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + GetAbsVelocity() * 10, MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
		UTIL_DecalTrace( &tr, "Splash" );
	}
	else
	{
		tr.endpos = GetAbsOrigin();

		Vector vVelocity = GetAbsVelocity();
		VectorNormalize( vVelocity );

		tr.plane.normal = -1 * vVelocity;
	}

	CBaseEntity *pOwner = GetOwnerEntity();

	RadiusDamage( CTakeDamageInfo( this, pOwner, m_flDamage, DMG_ACID ), GetAbsOrigin(), m_flRadius, CLASS_ALIEN_MONSTER, NULL );

	UTIL_Remove( pSprite );
	UTIL_Remove( this );
}

void CBSpitWave::Animate()
{
	SetNextThink( gpGlobals->curtime + 0.1 );

	Vector vVelocity = GetAbsVelocity();

	VectorNormalize( vVelocity );

	if ( gpGlobals->curtime > m_flDmgTime )
	{
		m_flDmgTime = gpGlobals->curtime + 0.2;
		MortarSpray( GetAbsOrigin() + Vector( 0, 0, 15 ), -vVelocity, gSpitSprite2, 3, 0 );
	}
	if ( m_iFrame++ )
	{
		if ( m_iFrame > m_maxFrame )
		{
			m_iFrame = 0;
		}
	}
}

void CBSpitWave::Spawn()
{
	SetMoveType( MOVETYPE_FLY );
	SetClassname( "bspitwave" );
	SetModel( "models/spitball_small.mdl" );
	SetCollisionGroup( COLLISION_GROUP_PROJECTILE );

	SetSolid( SOLID_BBOX );

	pSprite = CSprite::SpriteCreate( "sprites/mommaspit.vmt", GetAbsOrigin(), true );

	if ( pSprite )
	{
		pSprite->SetAttachment( this, 0 );
		pSprite->m_flSpriteFramerate = 5;

		pSprite->m_nRenderMode = kRenderTransAlpha;
		pSprite->SetBrightness( 255 );

		m_iFrame = 0;

		pSprite->SetScale( 2.5f );
	}

	UTIL_SetSize( this, Vector( 0, 0, 0 ), Vector( 0, 0, 0 ) );

	m_maxFrame = (float)modelinfo->GetModelFrameCount( GetModel() ) - 1;
	m_flDmgTime = gpGlobals->curtime + 0.4;
}

void CBMortar::Spawn()
{
	SetClassname( "bmortar" );
	m_iHealth = 5;

	m_hLight = (CNewLightPoint *)CreateEntityByName( "newlight_point" );
	m_hLight->SetParent( this );
	m_hLight->SetLocalOrigin( vec3_origin );
	m_hLight->m_iStyle = 6;
	m_hLight->m_tLightType = 2;
	m_hLight->m_tColor.SetR( 80 );
	m_hLight->m_tColor.SetG( 255 );
	m_hLight->m_tColor.SetB( 16 );
	m_hLight->m_tColor.SetA( 255 );
	m_hLight->m_fRange = 10.0f;
	m_hLight->m_fIntensity = 4000.0f;

	switch ( m_nType )
	{
	case MORTAR_TYPE_ACID:
		SetCollisionGroup( COLLISION_GROUP_DEBRIS );
		SetSolid( SOLID_BBOX );
		SetMoveType( MOVETYPE_FLYGRAVITY );
		SetModel( "models/props_xen/gonarch_spit_acid.mdl" );
		m_takedamage = DAMAGE_NO;
		m_hLight->m_fRange = m_flBaseRadius + 250.0f;
		break;

	default:
		SetCollisionGroup( COLLISION_GROUP_DEBRIS );
		SetSolid( SOLID_BBOX );
		SetMoveType( MOVETYPE_FLYGRAVITY );
		SetModel( "models/props_xen/gonarch_bomb.mdl" );
		DispatchParticleEffect( "mortar_trail", PATTACH_ABSORIGIN_FOLLOW, this );
		m_takedamage = DAMAGE_YES;
		m_hLight->m_fRange = m_flBaseRadius + 250.0f;
		break;
	}

	m_bTouched = false;
	m_bExploded = false;
	m_nMortarID = -1;
}

Vector VecCheckSplatToss( CBaseEntity *pEnt, const Vector &vecSpot1, Vector vecSpot2, float maxHeight )
{
	static ConVarRef sv_gravity( "sv_gravity" );

	trace_t			tr;
	Vector			vecMidPoint;// halfway point between Spot1 and Spot2
	Vector			vecApex;// highest point 
	Vector			vecScale;
	Vector			vecGrenadeVel;
	Vector			vecTemp;
	float			flGravity = sv_gravity.GetFloat();

	// calculate the midpoint and apex of the 'triangle'
	vecMidPoint = vecSpot1 + (vecSpot2 - vecSpot1) * 0.5;
	UTIL_TraceLine(vecMidPoint, vecMidPoint + Vector(0,0,maxHeight), MASK_SOLID_BRUSHONLY, pEnt, COLLISION_GROUP_NONE, &tr );
	vecApex = tr.endpos;

	UTIL_TraceLine(vecSpot1, vecApex, MASK_SOLID, pEnt, COLLISION_GROUP_NONE, &tr );
	if (tr.fraction != 1.0)
	{
		// fail!
		return vec3_origin;
	}

	// Don't worry about actually hitting the target, this won't hurt us!

	// How high should the grenade travel (subtract 15 so the grenade doesn't hit the ceiling)?
	float height = (vecApex.z - vecSpot1.z) - 15;

	//HACK HACK
	if ( height < 0 )
		 height *= -1;

	// How fast does the grenade need to travel to reach that height given gravity?
	float speed = sqrt( 2 * flGravity * height );

	// How much time does it take to get there?
	float time = speed / flGravity;
	vecGrenadeVel = (vecSpot2 - vecSpot1);
	vecGrenadeVel.z = 0;

	// Travel half the distance to the target in that time (apex is at the midpoint)
	vecGrenadeVel = vecGrenadeVel * ( 0.5 / time );
	// Speed to offset gravity at the desired height
	vecGrenadeVel.z = speed;

	return vecGrenadeVel;
}

Vector VecCheckSplatToss2( CBaseEntity *pEnt, const Vector &vecSpot1, Vector vecSpot2, float flHeight, float flTime )
{
	static ConVarRef sv_gravity( "sv_gravity" );

	Vector vecToss = vecSpot2 - vecSpot1;
	float flGravity = sv_gravity.GetFloat();

	vecToss.z = 0;
	float flSpeed = vecToss.Length() / flTime;

	Vector vecVelocity;
	float flApex = vecSpot1.z + flHeight;
	float flFall = flApex - vecSpot2.z;
	if ( flFall > 0 && vecSpot2.z < vecSpot1.z )
	{
		float flRise = flApex - vecSpot1.z;
		float flFallTime = sqrt( flFall / flGravity );
		float flVelZ;
		if ( flTime > flFallTime )
		{
			float flRiseTime = flTime - flFallTime;
			flVelZ = flRise / flRiseTime + flGravity * 0.5f * flRiseTime;
		}
		else
		{
			flVelZ = flRise / flTime - flTime * 0.5f * flGravity;
		}

		VectorNormalize( vecToss );
		vecVelocity.x = vecToss.x * flSpeed;
		vecVelocity.y = vecToss.y * flSpeed;
		vecVelocity.z = flVelZ;
		return vecVelocity;
	}

	VectorNormalize( vecToss );
	vecVelocity.x = vecToss.x * flSpeed;
	vecVelocity.y = vecToss.y * flSpeed;
	vecVelocity.z = flTime * 0.5f * flGravity + ( vecSpot2.z - vecSpot1.z ) / flTime;
	return vecVelocity;
}

void MortarSpray( const Vector &position, const Vector &direction, int spriteModel, int count, float flUnused )
{
	CPVSFilter filter( position );
	te->SpriteSpray( filter, 0.0, &position, &direction, spriteModel, 200, 80, count );
}

bool CalculateRandomPointsInSphereFractal9( float flRadius1, float flRandom1, float flRadius2, float flRandom2, CUtlVector<Vector> &points )
{
	float flMin1 = 1.0f - flRandom1;
	flRadius1 = ( RandomFloat( 0, 1 ) * flRandom1 + flMin1 ) * flRadius1;
	float flMin2 = 1.0f - flRandom2;
	flRadius2 = ( RandomFloat( 0, 1 ) * flRandom2 + flMin2 ) * flRadius2;

	Vector vecCenter = vec3_origin;
	int nStart1 = RandomInt( 0, 360 );
	for ( int i = 0; i < 360; i += 120 )
	{
		float flAngle1 = DEG2RAD( i + nStart1 );
		Vector vecRing1;
		vecRing1.x = cosf( flAngle1 ) * flRadius1;
		vecRing1.y = sinf( flAngle1 ) * flRadius1;
		vecRing1.z = 0;

		int nStart2 = RandomInt( 0, 360 );
		for ( int j = 0; j < 360; j += 120 )
		{
			float flAngle2 = DEG2RAD( j + nStart2 );
			Vector vecRing2( cosf( flAngle2 ) * flRadius2, sinf( flAngle2 ) * flRadius2, 0 );
			points.AddToTail( vecCenter + vecRing1 + vecRing2 );
		}
	}

	return true;
}

bool CalculateRandomPointsInSphereFractal12( float flRadius1, float flRandom1, float flRadius2, float flRandom2, CUtlVector<Vector> &points )
{
	float flMin1 = 1.0f - flRandom1;
	flRadius1 = ( RandomFloat( 0, 1 ) * flRandom1 + flMin1 ) * flRadius1;
	float flMin2 = 1.0f - flRandom2;
	flRadius2 = ( RandomFloat( 0, 1 ) * flRandom2 + flMin2 ) * flRadius2;

	Vector vecCenter = vec3_origin;
	int nStart1 = RandomInt( 0, 360 );
	for ( int i = 0; i < 360; i += 90 )
	{
		float flAngle1 = DEG2RAD( i + nStart1 );
		Vector vecRing1;
		vecRing1.x = cosf( flAngle1 ) * flRadius1;
		vecRing1.y = sinf( flAngle1 ) * flRadius1;
		vecRing1.z = 0;

		int nStart2 = RandomInt( 0, 360 );
		for ( int j = 0; j < 360; j += 120 )
		{
			float flAngle2 = DEG2RAD( j + nStart2 );
			Vector vecRing2( cosf( flAngle2 ) * flRadius2, sinf( flAngle2 ) * flRadius2, 0 );
			points.AddToTail( vecCenter + vecRing1 + vecRing2 );
		}
	}

	return true;
}

bool CalculateRandomPointsInSphereFractal16( float flRadius1, float flRandom1, float flRadius2, float flRandom2, CUtlVector<Vector> &points )
{
	float flMin1 = 1.0f - flRandom1;
	flRadius1 = ( RandomFloat( 0, 1 ) * flRandom1 + flMin1 ) * flRadius1;
	float flMin2 = 1.0f - flRandom2;
	flRadius2 = ( RandomFloat( 0, 1 ) * flRandom2 + flMin2 ) * flRadius2;

	Vector vecCenter = vec3_origin;
	int nStart1 = RandomInt( 0, 360 );
	for ( int i = 0; i < 360; i += 90 )
	{
		float flAngle1 = DEG2RAD( i + nStart1 );
		Vector vecRing1;
		vecRing1.x = cosf( flAngle1 ) * flRadius1;
		vecRing1.y = sinf( flAngle1 ) * flRadius1;
		vecRing1.z = 0;

		int nStart2 = RandomInt( 0, 360 );
		for ( int j = 0; j < 360; j += 90 )
		{
			float flAngle2 = DEG2RAD( j + nStart2 );
			Vector vecRing2( cosf( flAngle2 ) * flRadius2, sinf( flAngle2 ) * flRadius2, 0 );
			points.AddToTail( vecCenter + vecRing1 + vecRing2 );
		}
	}

	return true;
}

bool CalculateRandomPointsInSphereFractal3( float flRadius, float flRandom, CUtlVector<Vector> &points )
{
	float flMin = 1.0f - flRandom;
	flRadius = ( RandomFloat( 0, 1 ) * flRandom + flMin ) * flRadius;

	Vector vecCenter = vec3_origin;
	int nStart = RandomInt( 0, 360 );
	for ( int i = 0; i < 360; i += 120 )
	{
		float flAngle = DEG2RAD( i + nStart );
		points.AddToTail( vecCenter + Vector( cosf( flAngle ) * flRadius, sinf( flAngle ) * flRadius, 0 ) );
	}

	return true;
}

bool CalculateRandomPointsInSphereFractal4( float flRadius, float flRandom, CUtlVector<Vector> &points )
{
	float flMin = 1.0f - flRandom;
	flRadius = ( RandomFloat( 0, 1 ) * flRandom + flMin ) * flRadius;

	Vector vecCenter = vec3_origin;
	int nStart = RandomInt( 0, 360 );
	for ( int i = 0; i < 360; i += 90 )
	{
		float flAngle = DEG2RAD( i + nStart );
		points.AddToTail( vecCenter + Vector( cosf( flAngle ) * flRadius, sinf( flAngle ) * flRadius, 0 ) );
	}

	return true;
}

CBMortar::CBMortar()
{
	m_nType = 0;
	m_flDamage = 0;
	m_flBaseRadius = 0;
	m_flExplodeDelay = 0;
}

CBMortar *CBMortar::Shoot( CBaseEntity *pOwner, Vector vecStart, Vector vecVelocity, MortarParams_t params )
{
	static int tempMortarIDS = 0;

	CBMortar *pMortar = CREATE_ENTITY( CBMortar, "bmortar" );
	pMortar->m_nType = params.m_nType;
	pMortar->m_flMagnitude = params.m_flDamage;
	pMortar->m_flDamage = params.m_flDamage;
	pMortar->m_flRadius = params.m_flRadius;
	pMortar->m_flBaseRadius = params.m_flRadius;
	pMortar->m_flExplodeDelay = params.m_flExplodeDelay;
	pMortar->m_flDmgTime = params.m_flDmgTime;
	pMortar->Precache();
	DispatchSpawn( pMortar );
	pMortar->Activate();
	pMortar->SetModelScale( params.m_flScale );

	UTIL_SetOrigin( pMortar, vecStart );
	pMortar->SetAbsVelocity( vecVelocity );
	pMortar->SetOwnerEntity( pOwner );
	pMortar->SetThink( &CBMortar::Animate );
	pMortar->SetNextThink( gpGlobals->curtime + 0.1 );
	pMortar->m_bExploded = false;
	pMortar->m_nMortarID = tempMortarIDS;
	tempMortarIDS++;

	return pMortar;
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
	UTIL_Remove( m_hLight );
	UTIL_Remove( this );
}

void CBMortar::Touch( CBaseEntity *pOther )
{
	if ( m_bTouched )
	{
		SetAbsVelocity( vec3_origin );
		SetGravity( 0 );
		return;
	}

	trace_t tr;
	int		iPitch;

	if ( pOther->IsBSPModel() )
	{
		// make a splat on the wall
		UTIL_TraceLine( GetAbsOrigin(), GetAbsOrigin() + GetAbsVelocity() * 10, MASK_SOLID, this, COLLISION_GROUP_NONE, &tr );
		UTIL_DecalTrace( &tr, "Splash" );
	}
	else
	{
		tr.endpos = GetAbsOrigin();

		Vector vVelocity = GetAbsVelocity();
		VectorNormalize( vVelocity );

		tr.plane.normal = -1 * vVelocity;
	}

	// splat sound
	iPitch = random->RandomFloat( 90, 110 );

	switch ( m_nType )
	{
	case MORTAR_TYPE_INSTANT:
		EmitSound( "NPC_BigMomma.SpitTouch1" );
		if ( RandomInt( 0, 100 ) >= 50 )
			EmitSound( "NPC_BigMomma.SpitHit1" );
		else
			EmitSound( "NPC_BigMomma.SpitHit2" );

		Explode_InstaDeath( pOther );
		return;

	case MORTAR_TYPE_DELAYED:
		EmitSound( "NPC_BigMomma.SpitTouch1" );
		if ( RandomInt( 0, 100 ) >= 50 )
			EmitSound( "NPC_BigMomma.SpitHit1" );
		else
			EmitSound( "NPC_BigMomma.SpitHit2" );

		SetAbsOrigin( GetAbsOrigin() + GetAbsVelocity() * gpGlobals->frametime );
		m_flExplodeTime = gpGlobals->curtime + m_flExplodeDelay;
		VPhysicsDestroyObject();
		SetMoveType( MOVETYPE_NONE );
		SetSolid( SOLID_NONE );
		DispatchParticleEffect( "mortar_explosion_all", GetAbsOrigin() + Vector( 0, 0, 1 ), QAngle( 0, 0, 0 ), this );
		break;

	case MORTAR_TYPE_ACID:
		EmitSound( "NPC_BigMomma.SpitTouch1" );
		if ( RandomInt( 0, 100 ) >= 50 )
			EmitSound( "NPC_BigMomma.SpitHit1" );
		else
			EmitSound( "NPC_BigMomma.SpitHit2" );

		SetRenderMode( kRenderNone );
		m_flExplodeTime = gpGlobals->curtime + m_flExplodeDelay;
		VPhysicsDestroyObject();
		SetMoveType( MOVETYPE_NONE );
		SetSolid( SOLID_NONE );
		SetSolidFlags( FSOLID_NOT_SOLID );
		DispatchParticleEffect( "mortar_acid_all", GetAbsOrigin(), QAngle( 0, 0, 0 ), this );
		break;
	}

	m_bTouched = true;
}

void CBMortar::Explode_DelayedExplosion( bool bRemove )
{
	CBaseEntity *pOwner = GetOwnerEntity();
	ExplosionCreate( GetAbsOrigin(), QAngle( 0, 0, 0 ), pOwner, (int)m_flMagnitude, (int)m_flRadius,
		SF_ENVEXPLOSION_NOFIREBALL | SF_ENVEXPLOSION_NOSMOKE | SF_ENVEXPLOSION_NODECAL | SF_ENVEXPLOSION_NOSPARKS |
		SF_ENVEXPLOSION_NOFIREBALLSMOKE | SF_ENVEXPLOSION_NOPARTICLES | SF_ENVEXPLOSION_NODLIGHTS,
		0.0f, pOwner, -1, NULL, CLASS_ALIEN_MONSTER );

	m_bExploded = true;
	UTIL_Remove( m_hLight );

	if ( bRemove )
		UTIL_Remove( this );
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

void CBMortar::Animate()
{
	if ( m_bExploded )
		return;

	SetNextThink( gpGlobals->curtime + 0.1 );

	switch ( m_nType )
	{
	case MORTAR_TYPE_INSTANT:
		break;

	case MORTAR_TYPE_DELAYED:
		if ( !m_bTouched )
		{
			QAngle angles = GetAbsAngles();
			angles.x += sk_gonarch_mortar_rotation_speed_X.GetFloat();
			angles.y += sk_gonarch_mortar_rotation_speed_y.GetFloat();

			if ( angles.x > 360 )
				angles.x -= floor( angles.x / 360.0f ) * 360.0f;

			if ( angles.y > 360 )
				angles.y -= floor( angles.y / 360.0f ) * 360.0f;

			SetAbsAngles( angles );
		}
		else if ( gpGlobals->curtime > m_flExplodeTime )
		{
			Explode_DelayedExplosion( true );
			return;
		}
		break;

	case MORTAR_TYPE_ACID:
		if ( !m_bTouched )
		{
			Vector vecDir = GetAbsVelocity().Normalized();

			QAngle angles;
			VectorAngles( vecDir, angles );
			SetAbsAngles( angles );
		}
		else
		{
			if ( gpGlobals->curtime > m_flExplodeTime )
			{
				Explode_ACID();
				return;
			}

			SetNextThink( gpGlobals->curtime + 0.5 );
			RadiusDamage( CTakeDamageInfo( this, this, m_flDamage * gpGlobals->frametime, DMG_ACID ), GetAbsOrigin(), m_flBaseRadius, CLASS_ALIEN_MONSTER, NULL );
		}
		break;

	default:
		return;
	}

	SetPlaybackRate( 1.0f );

	if ( !g_pGameRules->IsMultiplayer() )
	{
		StudioFrameAdvance();
		DispatchAnimEvents( this );
	}

	if ( IsSequenceFinished() )
	{
		int nSequence = SelectWeightedSequence( ACT_IDLE );
		SetSequence( nSequence );
		SetCycle( 0 );
		ResetSequenceInfo();
	}
}

void CBMortar::Explode_ACID()
{
	m_bExploded = true;
	UTIL_Remove( m_hLight );
	UTIL_Remove( this );
}

Vector VecCheckSplatTossWave( CBaseEntity *pEnt, const Vector &vecSpot1, Vector vecSpot2, float maxHeight )
{
	Vector vecToss = vecSpot2 - vecSpot1;
	float flSpeed = vecToss.Length() * 0.5f;
	VectorNormalize( vecToss );
	return vecToss * flSpeed;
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

void CBMortar::Precache()
{
	BaseClass::Precache();

	switch ( m_nType )
	{
	case MORTAR_TYPE_DELAYED:
		PrecacheParticleSystem( "mortar_explosion_all" );
		PrecacheParticleSystem( "mortar_explosion_all_instant" );
		PrecacheParticleSystem( "mortar_trail" );
		PrecacheModel( "models/props_xen/gonarch_bomb.mdl" );
		PrecacheScriptSound( "NPC_BigMomma.SpitTouch1" );
		PrecacheScriptSound( "NPC_BigMomma.SpitHit1" );
		PrecacheScriptSound( "NPC_BigMomma.SpitHit2" );
		break;

	case MORTAR_TYPE_ACID:
		PrecacheParticleSystem( "mortar_acid_all" );
		PrecacheModel( "models/props_xen/gonarch_spit_acid.mdl" );
		PrecacheScriptSound( "NPC_BigMomma.SpitTouch1" );
		PrecacheScriptSound( "NPC_BigMomma.SpitHit1" );
		PrecacheScriptSound( "NPC_BigMomma.SpitHit2" );
		break;

	default:
		PrecacheParticleSystem( "mortar_explosion_all_instant" );
		PrecacheParticleSystem( "mortar_trail" );
		PrecacheModel( "models/props_xen/gonarch_bomb.mdl" );
		PrecacheScriptSound( "NPC_BigMomma.SpitTouch1" );
		PrecacheScriptSound( "NPC_BigMomma.SpitHit1" );
		PrecacheScriptSound( "NPC_BigMomma.SpitHit2" );
		break;
	}
}

Class_T CBMortar::Classify()
{
	return CLASS_ALIEN_MONSTER;
}

int CBMortar::OnTakeDamage( CTakeDamageInfo const& a0 )
{
	return BaseClass::OnTakeDamage( a0 );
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

CGonMortarArea::CGonMortarArea()
{
	m_fSizeX = 0;
}

LINK_ENTITY_TO_CLASS( env_gon_mortar_area, CGonMortarArea );	// sizeof 876

