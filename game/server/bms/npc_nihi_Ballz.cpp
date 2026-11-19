//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Energy balls the Nihilanth and its vortex shield throw.
//
//=============================================================================//

#include "cbase.h"
#include "npc_nihi_Ballz.h"
#include "npc_nihilanth.h"
#include "particle_parse.h"
#include "particle_system.h"
#include "decals.h"
#include "hl2_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_DATADESC( CNihiBallz )
	DEFINE_FIELD( myParams.m_fActivationDelay, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.ballType, FIELD_INTEGER ),
	DEFINE_FIELD( m_nBallTypeNum, FIELD_INTEGER ),
	DEFINE_FIELD( myParams.m_nActualExplosionType, FIELD_INTEGER ),
	DEFINE_FIELD( myParams.m_fExplosionDmg, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.m_fExplosionDelay, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.m_fExplosionRadius, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.m_bDamageOverTime, FIELD_BOOLEAN ),
	DEFINE_FIELD( myParams.m_fDOTDamage, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.m_fDOTDamageRadius, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.m_pTarget, FIELD_CLASSPTR ),
	DEFINE_FIELD( myParams.m_fPredictionTime, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.m_fVelocityTime, FIELD_FLOAT ),
	DEFINE_FIELD( myParams.m_vecVelocity, FIELD_VECTOR ),
	DEFINE_FIELD( myParams.numShockwaves, FIELD_INTEGER ),
	DEFINE_FIELD( m_nBallID, FIELD_INTEGER ),
	DEFINE_FIELD( m_fTimeToActivate, FIELD_FLOAT ),
	DEFINE_FIELD( m_fTimeToExplode, FIELD_FLOAT ),
	DEFINE_FIELD( m_nBallzOutState, FIELD_INTEGER ),
	DEFINE_FIELD( m_bBallActive, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bTouched, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bSupposeToBeDEAD, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_nNumShockwaves, FIELD_INTEGER ),
	DEFINE_FIELD( m_iShockwavesIndex, FIELD_INTEGER ),
	DEFINE_FIELD( m_Light, FIELD_EHANDLE ),
	DEFINE_FIELD( m_fMyRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecMyLocalPos, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecMyLocalPosDirection, FIELD_VECTOR ),
	DEFINE_FIELD( m_fMYLocalPosDist, FIELD_FLOAT ),
	DEFINE_FIELD( m_fSuckSpeed, FIELD_FLOAT ),
	DEFINE_FIELD( m_fSinThetaFreq, FIELD_FLOAT ),
	DEFINE_FIELD( m_fCosThetaFreq, FIELD_FLOAT ),
	DEFINE_FIELD( m_fSinThetaScale, FIELD_FLOAT ),
	DEFINE_FIELD( m_fCosThetaScale, FIELD_FLOAT ),
	DEFINE_FUNCTION( MyThinkSleep ),
	DEFINE_FUNCTION( MyThink ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( nihiballz, CNihiBallz );

IMPLEMENT_SERVERCLASS_ST( CNihiBallz, DT_NihiBallz )
	SendPropFloat( SENDINFO( m_fMyRadius ) ),
	SendPropInt( SENDINFO( m_iShockwavesIndex ) ),
	SendPropInt( SENDINFO( m_nNumShockwaves ) ),
	SendPropInt( SENDINFO( m_nBallTypeNum ) ),
END_SEND_TABLE()

//-----------------------------------------------------------------------------
void CNihiBallz::Precache( void )
{
	switch ( myParams.ballType )
	{
	case 0:
		PrecacheParticleSystem( "nihilanth_attack_bullethell_zap" );
		PrecacheParticleSystem( "grenade_ballz3" );
		PrecacheParticleSystem( "grenade_ballz_explosion" );
		PrecacheModel( "models/effects/combineball.mdl" );
		PrecacheScriptSound( "npc.nihilanth.fire_orb_attack_main_slow" );
		PrecacheScriptSound( "npc.nihilanth.fire_orb_attack_main" );
		PrecacheScriptSound( "npc.nihilanth.fire_orb_impact" );
		SetModelName( MAKE_STRING( "models/effects/combineball.mdl" ) );
		break;

	case 1:
		PrecacheParticleSystem( "nihilanth_attack_bullethell_zap" );
		PrecacheModel( "models/props_xen/gonarch_bomb.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/gonarch_bomb.mdl" ) );
		BaseClass::Precache();
		break;

	case 2:
		PrecacheParticleSystem( "nihilanth_attack_bullethell_zap" );
		PrecacheModel( "models/props_xen/c4a4/nihilanth_shockwave_disc.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_shockwave_disc.mdl" ) );
		BaseClass::Precache();
		break;

	case 3:
		PrecacheModel( "models/dev/nihilanth_mortar_yellow.mdl" );
		PrecacheParticleSystem( "nihilanth_vortex_ballz_fire_grow" );
		PrecacheParticleSystem( "nihilanth_vortex_ballz_fire" );
		PrecacheModel( "models/dev/nihilanth_mortar_yellow.mdl" );
		SetModelName( MAKE_STRING( "models/dev/nihilanth_mortar_yellow.mdl" ) );
		break;

	case 4:
		PrecacheModel( "models/dev/nihilanth_mortar_yellow.mdl" );
		PrecacheParticleSystem( "nihilanth_vortex_ballz_shock_grow" );
		PrecacheParticleSystem( "nihilanth_vortex_ballz_shock" );
		PrecacheModel( "models/dev/nihilanth_mortar_blue.mdl" );
		SetModelName( MAKE_STRING( "models/dev/nihilanth_mortar_yellow.mdl" ) );
		break;

	case 5:
		PrecacheParticleSystem( "nihilanth_ballzout" );
		PrecacheModel( "models/dev/nihilanth_mortar_yellow.mdl" );
		PrecacheParticleSystem( "grenade_ballz3" );
		SetModelName( MAKE_STRING( "models/dev/nihilanth_mortar_yellow.mdl" ) );
		break;

	case 6:
		PrecacheModel( "models/props_xen/c4a4/nihilanth_portalquad_02.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_portalquad_02.mdl" ) );
		BaseClass::Precache();
		break;

	case 7:
		PrecacheModel( "models/props_xen/c4a4/nihilanth_portalquad_01.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_portalquad_01.mdl" ) );
		BaseClass::Precache();
		break;

	case 8:
		PrecacheParticleSystem( "nihilanth_beamswipe_end" );
		PrecacheModel( "models/props_xen/c4a4/nihilanth_cylinder_01.mdl" );
		PrecacheModel( "models/props_xen/c4a4/nihilanth_cylinder_03.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_cylinder_01.mdl" ) );
		PrecacheScriptSound( "npc.nihilanth.beam_attack_start" );
		PrecacheScriptSound( "npc.nihilanth.beam_attack_stop" );
		BaseClass::Precache();
		break;

	case 9:
		PrecacheModel( "models/props_xen/c4a4/nihilanth_shockwave_disc2.mdl" );
		PrecacheParticleSystem( "nihilanth_attack_shockwave_pre" );
		PrecacheScriptSound( "npc.nihilanth.shockwave_attack" );
		PrecacheScriptSound( "npc.nihilanth.shockwave_attack2" );
		PrecacheScriptSound( "npc.nihilanth.shockwave_start" );
		BaseClass::Precache();
		break;

	case 10:
		PrecacheParticleSystem( "nihilanth_attack_shockwave_pre" );
		PrecacheModel( "models/props_xen/c4a4/nihilanth_shockwave_disc2.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_shockwave_disc2.mdl" ) );
		PrecacheScriptSound( "npc.nihilanth.shockwave_attack" );
		PrecacheScriptSound( "npc.nihilanth.shockwave_attack2" );
		PrecacheScriptSound( "npc.nihilanth.shockwave_start" );
		break;

	default:
		BaseClass::Precache();
		break;
	}
}

//-----------------------------------------------------------------------------
int CNihiBallz::OnTakeDamage( const CTakeDamageInfo &info )
{
	return BaseClass::OnTakeDamage( info );
}

//-----------------------------------------------------------------------------
void CNihiBallz::Event_Killed( const CTakeDamageInfo &info )
{
	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
void CNihiBallz::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( myParams.ballType == 0 )
	{
		DispatchParticleEffect( "grenade_ballz3", PATTACH_ABSORIGIN_FOLLOW, this );
		EmitSound( "npc.nihilanth.fire_orb_attack_main" );
	}
	else if ( myParams.ballType == 1 )
	{
		DispatchParticleEffect( "nihilanth_attack_bullethell_zap", GetAbsOrigin(), vec3_angle, this );
	}
}

//-----------------------------------------------------------------------------
Vector TeleProp_ProjectileSpeed( CBaseEntity *pEntity, const Vector &vecSrc, Vector vecTarget, float flUnused )
{
	static ConVarRef sv_gravity( "sv_gravity" );

	Vector vecDelta = vecTarget - vecSrc;
	vecDelta.z = 0.0f;
	float flGravity = sv_gravity.GetFloat();
	float flDist = vecDelta.Length();
	VectorNormalize( vecDelta );
	float flTime = sqrt( fabs( 2.0f * ( vecTarget.z - vecSrc.z ) ) / flGravity );
	float flMass = pEntity->VPhysicsGetObject()->GetMass();

	static ConVar nihi_tp_magicmultiplier( "nihi_tp_magicmultiplier", "0.0035", 0 );
	float flSpeed = fabs( ( flDist - flTime * flTime * 0.5f * flGravity ) / flTime * flMass * nihi_tp_magicmultiplier.GetFloat() );

	Vector vecVelocity = vecDelta * flSpeed;
	DevMsg( "TeleProp_ProjectileSpeed Speed - %f Velocity - %f %f %f \n", flSpeed, vecVelocity.x, vecVelocity.y, vecVelocity.z );
	return vecVelocity;
}

//-----------------------------------------------------------------------------
CNihiBallz::CNihiBallz()
{
	m_nBallID = -1;
	memset( &myParams, 0, sizeof( myParams ) );
	myParams.m_pTarget = NULL;
	m_fTimeToActivate = 0.0f;
	m_fTimeToExplode = 0.0f;
	m_bBallActive = false;
	m_bTouched = false;
	m_bSupposeToBeDEAD = false;
	m_nBallzOutState = 0;
	m_fMyRadius = 1.0f;
	m_nNumShockwaves = 0;
	m_iShockwavesIndex = 0;
	m_pUnknown738 = NULL;
	m_pUnknown73C = NULL;
	m_pParticleSystem = NULL;
}

//-----------------------------------------------------------------------------
CNihiBallz::~CNihiBallz()
{
	if ( m_pUnknown738 )
	{
		UTIL_Remove( m_pUnknown738 );
	}

	if ( m_pUnknown73C )
	{
		UTIL_Remove( m_pUnknown73C );
	}

	if ( m_pParticleSystem && !m_pParticleSystem->IsMarkedForDeletion() )
	{
		m_pParticleSystem->StopParticleSystem();
		m_pParticleSystem = NULL;
	}
}

//-----------------------------------------------------------------------------
CNihiBallz *CNihiBallz::Shoot( CBaseEntity *pOwner, Vector vecOrigin, NihiBallzParams_t params )
{
	static int tempNihiBallzID = 0;

	CNihiBallz *pBall = CREATE_ENTITY( CNihiBallz, "nihiballz" );
	if ( !pBall )
		return NULL;

	pBall->myParams = params;
	pBall->Precache();
	pBall->SetAbsOrigin( vecOrigin );
	DispatchSpawn( pBall );
	pBall->Activate();
	UTIL_SetOrigin( pBall, vecOrigin );
	pBall->SetModelScale( params.m_fScale );
	pBall->SetOwnerEntity( pOwner );
	pBall->m_nBallID = tempNihiBallzID++;

	if ( params.ballType == 3 || params.ballType == 4 )
	{
		pBall->m_vecMyLocalPos = vecOrigin;
		pBall->m_fMYLocalPosDist = vecOrigin.Length();
		Vector vecDir = vecOrigin;
		VectorNormalize( vecDir );
		pBall->m_vecMyLocalPosDirection = -vecDir;
		pBall->m_fSinThetaFreq = RandomFloat( 2.0f, 6.0f );
		pBall->m_fCosThetaFreq = RandomFloat( 2.0f, 6.0f );
		pBall->m_fSinThetaScale = RandomFloat( 10.0f, 20.0f );
		pBall->m_fCosThetaScale = RandomFloat( 10.0f, 20.0f );
	}

	return pBall;
}

//-----------------------------------------------------------------------------
void CNihiBallz::ManualAwake( float flDelay )
{
	m_fTimeToActivate = flDelay + gpGlobals->curtime;
	SetThink( &CNihiBallz::MyThink );
	SetNextThink( gpGlobals->curtime + 0.1f );
}

//-----------------------------------------------------------------------------
void CNihiBallz::Explode( CBaseEntity *pOther, trace_t *pTrace )
{
	SetThink( NULL );
	SetNextThink( TICK_NEVER_THINK );

	switch ( myParams.ballType )
	{
	case 0:
		pOther->TakeDamage( CTakeDamageInfo( GetOwnerEntity(), GetOwnerEntity(), myParams.m_fExplosionDmg, DMG_BURN ) );
		if ( pTrace->fraction != 1.0f )
		{
			SetAbsOrigin( pTrace->endpos + pTrace->plane.normal * 0.6f );
		}
		DispatchParticleEffect( "grenade_ballz_explosion", GetAbsOrigin(), vec3_angle );
		UTIL_DecalTrace( pTrace, "RedGlowFade" );
		break;

	case 1:
		{
			static ConVarRef sk_nihi_mortar_dmg_radius_dmg_mult( "sk_nihi_mortar_dmg_radius_dmg_mult" );
			static ConVarRef sk_nihi_mortar_dmg_z_offset( "sk_nihi_mortar_dmg_z_offset" );

			RadiusDamage( CTakeDamageInfo( GetOwnerEntity(), GetOwnerEntity(), myParams.m_fExplosionDmg, DMG_SHOCK ),
				GetAbsOrigin() + Vector( 0, 0, sk_nihi_mortar_dmg_z_offset.GetFloat() ),
				myParams.m_fExplosionRadius * sk_nihi_mortar_dmg_radius_dmg_mult.GetFloat(), CLASS_ALIEN_MONSTER, GetOwnerEntity() );
		}
		break;

	case 3:
		pOther->TakeDamage( CTakeDamageInfo( GetOwnerEntity(), GetOwnerEntity(), myParams.m_fExplosionDmg, DMG_BURN ) );
		break;

	case 4:
		pOther->TakeDamage( CTakeDamageInfo( GetOwnerEntity(), GetOwnerEntity(), myParams.m_fExplosionDmg, DMG_SHOCK ) );
		break;
	}

	m_bSupposeToBeDEAD = true;
	NotifyNihiAboutMyDeath();
	UTIL_Remove( m_Light );
	UTIL_Remove( this );
}

//-----------------------------------------------------------------------------
void CNihiBallz::Touch( CBaseEntity *pOther )
{
	if ( pOther == GetOwnerEntity() )
		return;

	if ( !pOther->IsSolid() && myParams.ballType != 0 )
		return;

	if ( pOther->IsSolidFlagSet( FSOLID_TRIGGER | FSOLID_VOLUME_CONTENTS ) )
		return;

	if ( pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_GRENADE || pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_PROJECTILE ||
		pOther->GetCollisionGroup() == BMSCOLLISION_GROUP_NIHILANTH )
		return;

	const trace_t &trTouch = GetTouchTrace();
	if ( trTouch.surface.flags & SURF_SKY )
	{
		NotifyNihiAboutMyDeath();
		UTIL_Remove( this );
		return;
	}

	trace_t tr;
	tr = trTouch;
	if ( m_bTouched )
		return;

	switch ( myParams.ballType )
	{
	case 0:
		EmitSound( "npc.nihilanth.fire_orb_impact" );
		Explode( pOther, &tr );
		break;

	case 3:
	case 4:
		Explode( pOther, &tr );
		break;

	case 10:
		if ( pOther->IsPlayer() && GetOwnerEntity()->IsAlive() )
		{
			pOther->TakeDamage( CTakeDamageInfo( GetOwnerEntity(), GetOwnerEntity(), myParams.m_fExplosionDmg, DMG_BURN ) );
		}
		CBaseEntity::Touch( pOther );
		// fall through
	case 2:
		m_bTouched = true;
		break;
	}
}

//-----------------------------------------------------------------------------
void CNihiBallz::MyThink( void )
{
}

//-----------------------------------------------------------------------------
void CNihiBallz::MyThinkSleep( void )
{
}

//-----------------------------------------------------------------------------
void CNihiBallz::Spawn( void )
{
	BaseClass::Spawn();
}

//-----------------------------------------------------------------------------
bool CNihiBallz::SetModelScaleBasedonRadInUnits( float flRadius, float flModelRadius )
{
	m_fMyRadius = flRadius / flModelRadius;
	return true;
}

//-----------------------------------------------------------------------------
void CNihiBallz::NotifyNihiAboutMyDeath( void )
{
	if ( myParams.m_bNotifyNihi )
	{
		CNPC_Nihilanth *pNihi = (CNPC_Nihilanth *)GetOwnerEntity();
		pNihi->myParams.NotifyAttackInternal( (NIHI_WT_TYPES_T)myParams.m_nAttackType, false );
	}
}

//-----------------------------------------------------------------------------
Class_T CNihiBallz::Classify( void )
{
	return CLASS_ALIEN_MONSTER;
}
