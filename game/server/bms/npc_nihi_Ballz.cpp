//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Energy balls the Nihilanth and its vortex shield throw.
//
//=============================================================================//

#include "cbase.h"
#include "npc_nihi_Ballz.h"
#include "npc_nihilanth.h"
#include "newlights.h"
#include "beam_shared.h"
#include "particle_parse.h"
#include "particle_system.h"
#include "decals.h"
#include "hl2_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#line 59
LINK_ENTITY_TO_CLASS( nihiballz, CNihiBallz );
#line 20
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
	DEFINE_THINKFUNC( MyThinkSleep ),
	DEFINE_THINKFUNC( MyThink ),
END_DATADESC()

#line 60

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
		return;

	case 5:
		PrecacheParticleSystem( "nihilanth_ballzout" );
		PrecacheModel( "models/dev/nihilanth_mortar_yellow.mdl" );
		PrecacheParticleSystem( "grenade_ballz3" );
		SetModelName( MAKE_STRING( "models/dev/nihilanth_mortar_yellow.mdl" ) );
		return;

	case 10:
		PrecacheParticleSystem( "nihilanth_attack_shockwave_pre" );
		PrecacheModel( "models/props_xen/c4a4/nihilanth_shockwave_disc2.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_shockwave_disc2.mdl" ) );
		PrecacheScriptSound( "npc.nihilanth.shockwave_attack" );
		PrecacheScriptSound( "npc.nihilanth.shockwave_attack2" );
		PrecacheScriptSound( "npc.nihilanth.shockwave_start" );
		return;

	case 3:
		PrecacheModel( "models/dev/nihilanth_mortar_yellow.mdl" );
		PrecacheParticleSystem( "nihilanth_vortex_ballz_fire_grow" );
		PrecacheParticleSystem( "nihilanth_vortex_ballz_fire" );
		PrecacheModel( "models/dev/nihilanth_mortar_yellow.mdl" );
		SetModelName( MAKE_STRING( "models/dev/nihilanth_mortar_yellow.mdl" ) );
		return;

	case 4:
		PrecacheModel( "models/dev/nihilanth_mortar_yellow.mdl" );
		PrecacheParticleSystem( "nihilanth_vortex_ballz_shock_grow" );
		PrecacheParticleSystem( "nihilanth_vortex_ballz_shock" );
		PrecacheModel( "models/dev/nihilanth_mortar_blue.mdl" );
		SetModelName( MAKE_STRING( "models/dev/nihilanth_mortar_yellow.mdl" ) );
		return;

	case 1:
		PrecacheParticleSystem( "nihilanth_attack_bullethell_zap" );
		PrecacheModel( "models/props_xen/gonarch_bomb.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/gonarch_bomb.mdl" ) );
		break;

	case 2:
		PrecacheParticleSystem( "nihilanth_attack_bullethell_zap" );
		PrecacheModel( "models/props_xen/c4a4/nihilanth_shockwave_disc.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_shockwave_disc.mdl" ) );
		break;

	case 7:
		PrecacheModel( "models/props_xen/c4a4/nihilanth_portalquad_01.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_portalquad_01.mdl" ) );
		break;

	case 6:
		PrecacheModel( "models/props_xen/c4a4/nihilanth_portalquad_02.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_portalquad_02.mdl" ) );
		break;

	case 8:
		PrecacheParticleSystem( "nihilanth_beamswipe_end" );
		PrecacheModel( "models/props_xen/c4a4/nihilanth_cylinder_01.mdl" );
		PrecacheModel( "models/props_xen/c4a4/nihilanth_cylinder_03.mdl" );
		SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_cylinder_01.mdl" ) );
		PrecacheScriptSound( "npc.nihilanth.beam_attack_start" );
		PrecacheScriptSound( "npc.nihilanth.beam_attack_stop" );
		break;

	case 9:
		PrecacheModel( "models/props_xen/c4a4/nihilanth_shockwave_disc2.mdl" );
		PrecacheParticleSystem( "nihilanth_attack_shockwave_pre" );
		PrecacheScriptSound( "npc.nihilanth.shockwave_attack" );
		PrecacheScriptSound( "npc.nihilanth.shockwave_attack2" );
		PrecacheScriptSound( "npc.nihilanth.shockwave_start" );
		break;

	default:
		break;
	}

	BaseClass::Precache();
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

	switch ( myParams.ballType )
	{
	case 0:
		DispatchParticleEffect( "grenade_ballz3", PATTACH_ABSORIGIN_FOLLOW, this );
		EmitSound( "npc.nihilanth.fire_orb_attack_main" );
		break;

	case 1:
		{
			Vector vecOrigin;
			VectorCopy( GetAbsOrigin(), vecOrigin );
			DispatchParticleEffect( "nihilanth_attack_bullethell_zap", vecOrigin, vec3_angle, this );
		}
		break;

#ifdef _MSC_VER
	case 2:
	case 3:
	case 4:
		{
			int nUnused = 0;
			if ( myParams.ballType == 4 )
				nUnused = 4;
		}
		break;
#endif
	}
}

//-----------------------------------------------------------------------------
Vector TeleProp_ProjectileSpeed( CBaseEntity *pEntity, const Vector &vecSrc, Vector vecTarget, float flUnused )
{
	static ConVarRef sv_gravity( "sv_gravity" );

	Vector vecDelta = vecTarget - vecSrc;
	float flHeight = vecDelta.z;
	vecDelta.z = 0.0f;
	float flGravity = sv_gravity.GetFloat();
	float flDist = vecDelta.Length();
	VectorNormalize( vecDelta );
	float flTime = sqrtf( fabs( 2.0f * flHeight ) / flGravity );
	float flSpeed = ( flDist - flTime * flTime * 0.5f * flGravity ) / flTime;
	float flMass = pEntity->VPhysicsGetObject()->GetMass();

	static ConVar nihi_tp_magicmultiplier( "nihi_tp_magicmultiplier", "0.0035", 0 );
	float flMultiplier = nihi_tp_magicmultiplier.GetFloat();
	flSpeed = fabs( flSpeed * flMass * flMultiplier );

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
	m_pBeam1 = NULL;
	m_pBeam2 = NULL;
	m_pParticleSystem = NULL;
}

//-----------------------------------------------------------------------------
CNihiBallz::~CNihiBallz()
{
	if ( m_pBeam1 )
	{
		UTIL_Remove( m_pBeam1 );
	}

	if ( m_pBeam2 )
	{
		UTIL_Remove( m_pBeam2 );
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
	if ( pBall )
	{
		pBall->myParams = params;
		pBall->Precache();
		pBall->SetAbsOrigin( vecOrigin );
		DispatchSpawn( pBall );
		pBall->Activate();
		UTIL_SetOrigin( pBall, vecOrigin );
		pBall->SetModelScale( params.m_fScale );
		pBall->SetOwnerEntity( pOwner );
		pBall->m_nBallID = tempNihiBallzID;
		tempNihiBallzID++;

		if ( params.ballType == 3 || params.ballType == 4 )
		{
			pBall->m_vecMyLocalPos = vecOrigin;
			pBall->m_vecMyLocalPosDirection = -vecOrigin.Normalized();
			pBall->m_fMYLocalPosDist = vecOrigin.Length();
			pBall->m_fSinThetaFreq = RandomFloat( 2.0f, 6.0f );
			pBall->m_fCosThetaFreq = RandomFloat( 2.0f, 6.0f );
			pBall->m_fSinThetaScale = RandomFloat( 10.0f, 20.0f );
			pBall->m_fCosThetaScale = RandomFloat( 10.0f, 20.0f );
		}

#ifdef _MSC_VER
		return pBall;
	}

	return NULL;
#else
	}

	return pBall;
#endif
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
	case 1:
		{
			static ConVarRef sk_nihi_mortar_dmg_radius_dmg_mult( "sk_nihi_mortar_dmg_radius_dmg_mult" );
			static ConVarRef sk_nihi_mortar_dmg_z_offset( "sk_nihi_mortar_dmg_z_offset" );

			RadiusDamage( CTakeDamageInfo( GetOwnerEntity(), GetOwnerEntity(), myParams.m_fExplosionDmg, DMG_SHOCK ),
				GetAbsOrigin() + Vector( 0, 0, sk_nihi_mortar_dmg_z_offset.GetFloat() ),
				myParams.m_fExplosionRadius * sk_nihi_mortar_dmg_radius_dmg_mult.GetFloat(), CLASS_ALIEN_MONSTER, GetOwnerEntity() );
		}
		break;

	case 0:
		{
			CBaseEntity *pOwner = GetOwnerEntity();
			CTakeDamageInfo info( pOwner, pOwner, myParams.m_fExplosionDmg, DMG_BURN );
			pOther->TakeDamage( info );
			if ( pTrace->fraction != 1.0f )
			{
				SetAbsOrigin( pTrace->endpos + pTrace->plane.normal * 0.6f );
			}
			DispatchParticleEffect( "grenade_ballz_explosion", GetAbsOrigin(), vec3_angle );
			UTIL_DecalTrace( pTrace, "RedGlowFade" );
		}
		break;

	case 3:
		{
			CBaseEntity *pOwner = GetOwnerEntity();
			CTakeDamageInfo info( pOwner, pOwner, myParams.m_fExplosionDmg, DMG_BURN );
			pOther->TakeDamage( info );
		}
		break;

	case 4:
		{
			CBaseEntity *pOwner = GetOwnerEntity();
			CTakeDamageInfo info( pOwner, pOwner, myParams.m_fExplosionDmg, DMG_SHOCK );
			pOther->TakeDamage( info );
		}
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
	memcpy( &tr, &trTouch, sizeof( trace_t ) );
	if ( !m_bTouched )
	{
		switch ( myParams.ballType )
		{
		case 3:
			Explode( pOther, &tr );
			break;

		case 4:
			Explode( pOther, &tr );
			break;

		case 10:
			if ( pOther->IsPlayer() )
			{
				if ( GetOwnerEntity()->IsAlive() )
				{
					pOther->TakeDamage( CTakeDamageInfo( GetOwnerEntity(), GetOwnerEntity(), myParams.m_fExplosionDmg, DMG_BURN ) );
				}
			}
			CBaseEntity::Touch( pOther );
			// fall through
		case 2:
			m_bTouched = true;
			break;

		case 0:
			EmitSound( "npc.nihilanth.fire_orb_impact" );
			Explode( pOther, &tr );
			break;
		}
	}
}

//-----------------------------------------------------------------------------
void CNihiBallz::MyThink( void )
{
	if ( m_bSupposeToBeDEAD )
		return;

	SetNextThink( gpGlobals->curtime + 0.1 );

	switch ( myParams.ballType )
	{
	case 1:
		if ( gpGlobals->curtime > m_fTimeToExplode )
		{
			Explode( NULL, NULL );
			return;
		}
		RadiusDamage( CTakeDamageInfo( GetOwnerEntity(), GetOwnerEntity(), myParams.m_fDOTDamage * 0.1f, DMG_SHOCK ),
			GetAbsOrigin(), myParams.m_fDOTDamageRadius, CLASS_ALIEN_MONSTER, GetOwnerEntity() );
		break;

	case 2:
		if ( gpGlobals->curtime > m_fTimeToExplode )
		{
			Explode( NULL, NULL );
			return;
		}
		{
			myParams.m_fExplosionRadius += myParams.m_vecVelocity.x * 0.1f;
			SetModelScaleBasedonRadInUnits( myParams.m_fExplosionRadius, 8.0f );

			static ConVarRef sk_nihi_shockwave_dmg_rad_height( "sk_nihi_shockwave_dmg_rad_height" );
			static ConVarRef sk_nihi_shockwave_wave_force( "sk_nihi_shockwave_wave_force" );

			float flRadius = myParams.m_fExplosionRadius;
			float flInnerRadius;
			if ( flRadius < myParams.m_fDOTDamageRadius )
			{
				flInnerRadius = flRadius;
			}
			else
			{
				flInnerRadius = flRadius - myParams.m_fDOTDamageRadius;
			}
			float flInnerRadiusSqr = flInnerRadius * flInnerRadius;
			float flHeight = sk_nihi_shockwave_dmg_rad_height.GetFloat();

			Vector vecOrigin = GetAbsOrigin();
			Vector vecExtents( flRadius, flRadius, flHeight );
			CBaseEntity *pList[256];
			int count = UTIL_EntitiesInBox( pList, 256, vecOrigin - vecExtents, vecOrigin + vecExtents, FL_CLIENT );
			for ( int i = 0; i < count; i++ )
			{
				if ( !pList[i] )
					continue;

				Vector vecDelta = pList[i]->GetAbsOrigin() - GetAbsOrigin();
				if ( vecDelta.Length2DSqr() < flInnerRadiusSqr )
					continue;

				if ( pList[i] == UTIL_GetLocalPlayer() )
				{
					DevMsg( "ShockWAVE Damaged Player \n" );
				}
				CBaseEntity *pInflictor = GetOwnerEntity();
				CTakeDamageInfo info( pInflictor, GetOwnerEntity(), myParams.m_fExplosionDmg, DMG_BURN );
				pList[i]->TakeDamage( info );
				VectorNormalize( vecDelta );
#ifdef BMS_WIN32_SERVER
				// Keep the second normalization from the impulse expression.
				VectorNormalize( vecDelta );
				pList[i]->ApplyAbsVelocityImpulse( sk_nihi_shockwave_wave_force.GetFloat() * vecDelta );
#else
				pList[i]->ApplyAbsVelocityImpulse( sk_nihi_shockwave_wave_force.GetFloat() * vecDelta.Normalized() );
#endif
			}
		}
		break;

	case 3:
	case 4:
		if ( myParams.m_pTarget )
		{
			Vector vecTarget = myParams.m_pTarget->GetAbsOrigin() + myParams.m_pTarget->GetViewOffset();
			if ( myParams.m_fPredictionTime > 0.0001f )
			{
				UTIL_PredictedPosition( myParams.m_pTarget, myParams.m_fPredictionTime, &vecTarget );
			}

			Vector vecDelta = vecTarget - GetAbsOrigin();
			float flSpeed = vecDelta.Length() / myParams.m_fVelocityTime;
			if ( flSpeed >= 3200.0f )
			{
				flSpeed = 3200.0f;
			}
			VectorNormalize( vecDelta );
			SetAbsVelocity( vecDelta * flSpeed );
		}
		else
		{
			SetAbsVelocity( myParams.m_vecVelocity );
		}
		m_bBallActive = true;
		SetThink( NULL );
		SetNextThink( TICK_NEVER_THINK );
		return;

	case 5:
		{
			ConVarRef sk_nihi_ballzout_drop_delay( "sk_nihi_ballzout_drop_delay" );

			switch ( m_nBallzOutState )
			{
			case 1:
				if ( gpGlobals->curtime > m_fTimeToExplode )
				{
					m_nBallzOutState = 2;
					SetAbsVelocity( vec3_origin );
					m_fTimeToExplode = gpGlobals->curtime + sk_nihi_ballzout_drop_delay.GetFloat();
				}
				break;

			case 2:
				if ( gpGlobals->curtime > m_fTimeToExplode )
				{
					float flSpeed;
					Vector vecVelocity;
					if ( myParams.m_pTarget )
					{
						Vector vecTarget = myParams.m_pTarget->GetAbsOrigin();
						vecVelocity = vecTarget - GetAbsOrigin();
						float flDist = fabs( vecVelocity.z );
						flSpeed = flDist / myParams.m_fVelocityTime;
						if ( flSpeed > 3200.0f )
						{
							m_fTimeToExplode = flDist / 3200.0f;
						}
						vecVelocity.x = 0.0f;
						vecVelocity.y = 0.0f;
					}
					else
					{
						vecVelocity = Vector( 0, 0, -1 );
						flSpeed = 1000.0f / myParams.m_fVelocityTime;
						if ( flSpeed >= 3200.0f )
						{
							flSpeed = 3200.0f;
						}
						if ( flSpeed > 3200.0f )
						{
							m_fTimeToExplode = 1000.0f / 3200.0f;
						}
					}
					vecVelocity.z = -flSpeed;
					SetAbsVelocity( vecVelocity );
					m_nBallzOutState = 3;
					m_fTimeToExplode = gpGlobals->curtime + myParams.m_fVelocityTime;
				}
				break;

			case 3:
				if ( gpGlobals->curtime > m_fTimeToExplode )
				{
					m_nBallzOutState = 4;
					SetAbsVelocity( vec3_origin );
					m_fTimeToExplode = gpGlobals->curtime + myParams.m_fExplosionDelay;
					if ( m_Light )
					{
						m_Light->SetLightColor( 255, 80, 16, 255 );
					}

					const char *pszEffect = "nihilanth_ballzout";
					DispatchParticleEffect( pszEffect, GetAbsOrigin(), vec3_angle );
					CParticleSystem *pParticle = dynamic_cast<CParticleSystem *>( CreateEntityByName( "info_particle_system" ) );
					if ( pParticle )
					{
						pParticle->KeyValue( "start_active", "1" );
						pParticle->KeyValue( "flag_as_weather", "0" );
						pParticle->KeyValue( "effect_name", pszEffect );
						pParticle->SetAbsOrigin( GetAbsOrigin() );
						pParticle->Precache();
						DispatchSpawn( pParticle );
						pParticle->Activate();
						m_hBallzOutParticle = pParticle;
					}
				}
				break;

			case 4:
				if ( gpGlobals->curtime > m_fTimeToExplode )
				{
					inputdata_t inputdata;
					inputdata.pActivator = NULL;
					inputdata.pCaller = NULL;
					inputdata.nOutputID = 0;
					m_hBallzOutParticle->InputDestroy( inputdata );
					Explode( NULL, NULL );
					return;
				}
				else
				{
					if ( myParams.m_pTarget && GetOwnerEntity()->IsAlive() )
					{
						Vector vecTarget = myParams.m_pTarget->GetAbsOrigin();
						Vector vecDelta = GetAbsOrigin() - vecTarget;
						if ( sqrtf( DotProduct( vecDelta, vecDelta ) ) < myParams.m_fDOTDamageRadius )
						{
							myParams.m_pTarget->TakeDamage( CTakeDamageInfo( this, this, myParams.m_fDOTDamage, DMG_BURN ) );
						}
					}
				}
				return;
			}
		}
		break;

	case 8:
		{
			if ( gpGlobals->curtime > m_fTimeToExplode )
			{
				if ( myParams.m_bBeamSounds )
				{
					StopSound( "npc.nihilanth.beam_attack_start" );
					EmitSound( "npc.nihilanth.beam_attack_stop" );
				}
				UTIL_Remove( m_pBeam1 );
				UTIL_Remove( m_pBeam2 );
				Explode( NULL, NULL );
				return;
			}

			float flInterval = 0.01f;
			QAngle angles = GetAbsAngles();
			angles.x += myParams.m_vecVelocity.x * flInterval;
			angles.y += myParams.m_vecVelocity.y * flInterval;
			angles.x = AngleNormalizePositive( angles.x );
			angles.y = AngleNormalizePositive( angles.y );
			SetAbsAngles( angles );

			Vector vecForward, vecUp, vecRight;
			AngleVectors( angles, &vecForward, &vecRight, &vecUp );

			trace_t tr;
			UTIL_TraceLine( GetAbsOrigin() + vecForward * 50.0f, GetAbsOrigin() + vecForward * 5000.0f, MASK_SOLID, GetOwnerEntity(), BMSCOLLISION_GROUP_NIHILANTH, &tr );
			tr.DidHitWorld();
			VectorAngles( vecForward, angles );
			if ( tr.DidHitWorld() || tr.m_pEnt != UTIL_GetLocalPlayer() )
			{
				DispatchParticleEffect( "nihilanth_beamswipe_end", tr.endpos, angles );
			}

			Vector vecAttach = GetAbsOrigin();
			QAngle angAttach;
			if ( myParams.m_bRightHand )
			{
				CBaseAnimating *pOwner = (CBaseAnimating *)GetOwnerEntity();
				if ( pOwner )
				{
					pOwner->GetAttachment( "hand_r", vecAttach, angAttach );
				}
			}
			else
			{
				CBaseAnimating *pOwner = (CBaseAnimating *)GetOwnerEntity();
				if ( pOwner )
				{
					pOwner->GetAttachment( "hand_l", vecAttach, angAttach );
				}
			}

			if ( m_pBeam1 )
			{
				m_pBeam1->SetLocalOrigin( vecAttach );
				m_pBeam1->SetEndPos( tr.endpos );
				m_pBeam1->RelinkBeam();
				m_pBeam1->SetDamage( myParams.m_fDOTDamage );
				m_pBeam1->BeamDamage( &tr, DMG_BURN );
			}

			if ( m_pBeam2 )
			{
				m_pBeam2->SetLocalOrigin( vecAttach );
				m_pBeam2->SetEndPos( tr.endpos );
				m_pBeam2->RelinkBeam();
				m_pBeam2->SetDamage( myParams.m_fDOTDamage );
				m_pBeam2->BeamDamage( &tr, DMG_BURN );
			}

			SetNextThink( gpGlobals->curtime + flInterval );
		}
		return;

	case 9:
		{
			static ConVarRef sk_nihi_shockwave_dmg( "sk_nihi_shockwave_dmg" );
			static ConVarRef sk_nihi_shockwave_die_delay( "sk_nihi_shockwave_die_delay" );
			static ConVarRef sk_nihi_shockwave_speed( "sk_nihi_shockwave_speed" );

			if ( m_iShockwavesIndex < m_nNumShockwaves )
			{
				if ( gpGlobals->curtime > m_fTimeToExplode )
				{
					static NihiBallzParams_t tempParams;

#ifdef BMS_WIN32_SERVER
					Vector vecDir = myParams.m_pTarget->GetAbsOrigin() - GetAbsOrigin();
					VectorNormalize( vecDir );
#else
					Vector vecDir = ( myParams.m_pTarget->GetAbsOrigin() - GetAbsOrigin() ).Normalized();
#endif
					float flYawOffset = 8.0f;
					if ( m_iShockwavesIndex % 2 == 1 )
						flYawOffset = 0.0f;
					QAngle angles;
					VectorAngles( vecDir, angles );
					float flStartYaw = flYawOffset + angles.y - 90.0f;

					for ( int i = 0; i < 11; i++ )
					{
						float flYaw = (int)( i * 16.0f + flStartYaw );
						float flCos = cosf( DEG2RAD( flYaw ) );
						float flSin = sinf( DEG2RAD( flYaw ) );

						Vector vecPos = GetAbsOrigin() + Vector( flCos, flSin, 0.0f ) * 600.0f;
						Vector vecVelocity = vecPos - GetAbsOrigin();
						vecVelocity.z = 0;
						vecVelocity.NormalizeInPlace();

						tempParams.m_pTarget = GetEnemy();
						tempParams.m_fPredictionTime = 0.0f;
						tempParams.m_fVelocityTime = sk_nihi_shockwave_speed.GetFloat();
						tempParams.m_vecVelocity = vecVelocity;
						tempParams.ballType = 10;
						tempParams.m_fScale = 1.0f;
						tempParams.m_fActivationDelay = 0.0f;
						tempParams.m_bDamageOverTime = false;
						tempParams.m_fDOTDamage = 0.0f;
						tempParams.m_fDOTDamageRadius = myParams.m_fDOTDamageRadius;
						tempParams.m_nActualExplosionType = 0;
						tempParams.m_fExplosionDmg = myParams.m_fExplosionDmg;
						tempParams.m_fExplosionDelay = sk_nihi_shockwave_die_delay.GetFloat();
						tempParams.m_fExplosionRadius = myParams.m_fExplosionRadius;

						Shoot( GetOwnerEntity(), vecPos, tempParams );
					}

					EmitSound( "npc.nihilanth.shockwave_attack" );
					EmitSound( "npc.nihilanth.shockwave_attack2" );
					m_iShockwavesIndex = m_iShockwavesIndex + 1;
					if ( m_iShockwavesIndex < m_nNumShockwaves )
					{
						m_fTimeToExplode = gpGlobals->curtime + myParams.m_fVelocityTime;
					}
					DispatchParticleEffect( "nihilanth_attack_shockwave_pre", GetAbsOrigin(), vec3_angle );
					EmitSound( "npc.nihilanth.shockwave_start" );
				}
			}
			if ( m_iShockwavesIndex >= m_nNumShockwaves )
			{
				Explode( NULL, NULL );
			}
		}
		break;

	case 10:
		if ( gpGlobals->curtime > m_fTimeToExplode )
		{
			Explode( NULL, NULL );
			return;
		}
		{
			float flInterval = 0.01f;
			SetNextThink( gpGlobals->curtime + flInterval );
			Vector vecOrigin = GetAbsOrigin();
			vecOrigin += myParams.m_vecVelocity * myParams.m_fVelocityTime * flInterval;
			SetAbsOrigin( vecOrigin );
			m_fMyRadius += 0.0028f;
		}
		return;
	default:
		SetThink( NULL );
		SetNextThink( TICK_NEVER_THINK );
		return;

	}

	if ( GetModel() )
	{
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
}

//-----------------------------------------------------------------------------
void CNihiBallz::MyThinkSleep( void )
{
	if ( gpGlobals->curtime > m_fTimeToActivate )
	{
		switch ( myParams.ballType )
		{
		case 0:
			if ( myParams.m_pTarget )
			{
				Vector vecTarget = myParams.m_pTarget->GetAbsOrigin();
				if ( myParams.m_fPredictionTime > 0.0f )
				{
					UTIL_PredictedPosition( myParams.m_pTarget, myParams.m_fPredictionTime, &vecTarget );
				}
				vecTarget += myParams.m_pTarget->GetViewOffset() * 0.5f;
				vecTarget += myParams.m_vecVelocity;

				Vector vecDelta = vecTarget - GetAbsOrigin();
				float flSpeed = vecDelta.Length() / myParams.m_fVelocityTime;
				if ( flSpeed >= 3200.0f )
				{
					flSpeed = 3200.0f;
				}
				VectorNormalize( vecDelta );
				SetAbsVelocity( vecDelta * flSpeed );
			}
			else
			{
				SetAbsVelocity( myParams.m_vecVelocity );
			}
			m_bBallActive = true;
			SetThink( NULL );
			SetNextThink( TICK_NEVER_THINK );
			break;

		case 8:
			{
				if ( m_Light )
				{
					m_Light->SetLightColor( 255, 80, 16, 255 );
				}
				m_bBallActive = true;
				m_fTimeToExplode = gpGlobals->curtime + myParams.m_fExplosionDelay;
				SetThink( &CNihiBallz::MyThink );
				SetNextThink( gpGlobals->curtime );

				static ConVarRef sk_nihi_bs_beam_width( "sk_nihi_bs_beam_width" );
				static ConVarRef sk_nihi_bs_beam_noise_amplitude_1( "sk_nihi_bs_beam_noise_amplitude_1" );
				static ConVarRef sk_nihi_bs_beam_noise_amplitude_2( "sk_nihi_bs_beam_noise_amplitude_2" );
				static ConVarRef sk_nihi_bs_beam_scrollrate( "sk_nihi_bs_beam_scrollrate" );

				QAngle angles = GetAbsAngles();
				Vector vecForward, vecUp, vecRight;
				AngleVectors( angles, &vecForward, &vecRight, &vecUp );

				trace_t tr;
				UTIL_TraceLine( GetAbsOrigin() + vecForward * 50.0f, GetAbsOrigin() + vecForward * 5000.0f, MASK_SOLID, GetOwnerEntity(), BMSCOLLISION_GROUP_NIHILANTH, &tr );
				tr.DidHitWorld();

				m_pBeam1 = CBeam::BeamCreate( "sprites/lgtning.spr", sk_nihi_bs_beam_width.GetFloat() );
				if ( m_pBeam1 )
				{
					m_pBeam1->PointsInit( GetAbsOrigin(), tr.endpos );
					m_pBeam1->SetColor( 244, 233, 11 );
					m_pBeam1->SetBrightness( 150 );
					m_pBeam1->SetScrollRate( sk_nihi_bs_beam_scrollrate.GetFloat() );
					m_pBeam1->SetNoise( 2.0f );
					m_pBeam1->RelinkBeam();
					m_pBeam1->SetDamage( myParams.m_fDOTDamage );
				}

				m_pBeam2 = CBeam::BeamCreate( "sprites/lgtning.spr", sk_nihi_bs_beam_width.GetFloat() );
				if ( m_pBeam2 )
				{
					m_pBeam2->PointsInit( GetAbsOrigin(), tr.endpos );
					m_pBeam2->SetColor( 255, 153, 51 );
					m_pBeam2->SetBrightness( 150 );
					m_pBeam1->SetScrollRate( sk_nihi_bs_beam_scrollrate.GetFloat() );
					m_pBeam2->SetNoise( 2.0f );
					m_pBeam2->RelinkBeam();
					m_pBeam2->SetDamage( myParams.m_fDOTDamage );
				}

				if ( myParams.m_bBeamSounds )
				{
					EmitSound( "npc.nihilanth.beam_attack_start" );
				}
			}
			break;

		case 5:
			if ( myParams.m_pTarget )
			{
				Vector vecTarget = myParams.m_pTarget->GetAbsOrigin();
				Vector vecVelocity = vecTarget - GetAbsOrigin();
				vecVelocity.z = 0.0f;
				float flDist = vecVelocity.Length() + 100.0f;
				float flSpeed = flDist / myParams.m_fPredictionTime;
				if ( flSpeed > 3200.0f )
				{
					myParams.m_fPredictionTime = flDist / 3200.0f;
				}

				vecVelocity = myParams.m_vecVelocity;
				VectorNormalize( vecVelocity );
				vecVelocity *= flSpeed;
				SetAbsVelocity( vecVelocity );
			}
			else
			{
				SetAbsVelocity( myParams.m_vecVelocity );
			}
			m_bBallActive = true;
			m_nBallzOutState = 1;
			m_fTimeToExplode = gpGlobals->curtime + myParams.m_fPredictionTime;
			SetThink( &CNihiBallz::MyThink );
			SetNextThink( gpGlobals->curtime );
			break;

		case 3:
		case 4:
			{
				m_vecMyLocalPos += m_vecMyLocalPosDirection * m_fSuckSpeed * 0.1f;
				Vector vecPos = m_vecMyLocalPos;
				float flTime = gpGlobals->curtime;
				vecPos.y = cosf( flTime * m_fCosThetaFreq ) * m_fCosThetaScale + m_vecMyLocalPos.y;
				vecPos.z = sinf( flTime * m_fSinThetaFreq ) * m_fSinThetaScale + m_vecMyLocalPos.z;
				SetLocalOrigin( vecPos );
				SetNextThink( gpGlobals->curtime + 0.1f );

				if ( m_fTimeToExplode < gpGlobals->curtime && m_fTimeToExplode > 0.0f )
				{
					m_fTimeToExplode = -1.0f;
					if ( m_pParticleSystem && !m_pParticleSystem->IsMarkedForDeletion() )
					{
						m_pParticleSystem->StopParticleSystem();
						m_pParticleSystem = NULL;
					}

					if ( myParams.ballType == 3 )
					{
						DispatchParticleEffect( "nihilanth_vortex_ballz_fire", PATTACH_ABSORIGIN_FOLLOW, this );
					}
					else
					{
						DispatchParticleEffect( "nihilanth_vortex_ballz_shock", PATTACH_ABSORIGIN_FOLLOW, this );
					}
				}
			}
			break;

		case 1:
			if ( m_Light )
			{
				m_Light->SetLightColor( 255, 80, 16, 255 );
			}
			m_bBallActive = true;
			m_fTimeToExplode = gpGlobals->curtime + myParams.m_fExplosionDelay;
			SetThink( &CNihiBallz::MyThink );
			SetNextThink( gpGlobals->curtime );
			break;

		case 2:
			if ( m_Light )
			{
				m_Light->SetLightColor( 255, 255, 255, 255 );
			}
			m_bBallActive = true;
			m_fTimeToExplode = gpGlobals->curtime + myParams.m_fExplosionDelay;
			SetThink( &CNihiBallz::MyThink );
			SetNextThink( gpGlobals->curtime );
			break;

		case 6:
		case 7:
			Explode( NULL, NULL );
			break;

		case 9:
			DispatchParticleEffect( "nihilanth_attack_shockwave_pre", GetAbsOrigin(), vec3_angle );
			m_fTimeToExplode = gpGlobals->curtime + myParams.m_fVelocityTime;
			m_bBallActive = true;
			SetThink( &CNihiBallz::MyThink );
			SetNextThink( gpGlobals->curtime );
			EmitSound( "npc.nihilanth.shockwave_start" );
			break;

		case 10:
			m_bBallActive = true;
			m_fTimeToExplode = gpGlobals->curtime + myParams.m_fExplosionDelay;
			SetAbsVelocity( myParams.m_vecVelocity * myParams.m_fVelocityTime );
			SetThink( &CNihiBallz::MyThink );
			SetNextThink( gpGlobals->curtime );
			break;
		}
	}
	else
	{
		switch ( myParams.ballType )
		{
		case 6:
		case 7:
			if ( myParams.m_pTarget )
			{
				Vector vecDir = myParams.m_pTarget->GetAbsOrigin() - GetAbsOrigin();
				vecDir = vecDir.Normalized();
				QAngle angles;
				VectorAngles( vecDir, Vector( 0, 0, 1 ), angles );
				SetAbsAngles( angles );
			}
			break;
		}
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}

//-----------------------------------------------------------------------------
void CNihiBallz::Spawn( void )
{
	SetClassname( "nihiballz" );
	SetHealth( 1 );
	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );
	SetBlocksLOS( false );

	switch ( myParams.ballType )
	{
	case 1:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_NONE );
		SetMoveType( MOVETYPE_NONE );
		m_takedamage = DAMAGE_NO;
		m_nRenderMode = kRenderEnvironmental;
		m_fTimeToActivate = 0.0f;
		m_fTimeToExplode = gpGlobals->curtime + myParams.m_fExplosionDelay;
		{
			Vector vecOrigin;
			VectorCopy( GetAbsOrigin(), vecOrigin );
			DispatchParticleEffect( "nihilanth_attack_bullethell_zap", vecOrigin, vec3_angle, this );
		}
		m_fTimeToActivate += gpGlobals->curtime;
		break;

	case 10:
		{
			SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
			SetSolid( SOLID_VPHYSICS );
			SetMoveType( MOVETYPE_FLY );
			SetModelName( MAKE_STRING( "models/props_xen/c4a4/nihilanth_shockwave_disc2.mdl" ) );
			SetModel( "models/props_xen/c4a4/nihilanth_shockwave_disc2.mdl" );
			AddSolidFlags( FSOLID_NOT_SOLID | FSOLID_TRIGGER );
			SetCollisionBoundsFromModel();
			m_takedamage = DAMAGE_NO;

			Vector vecDir = myParams.m_vecVelocity;
			VectorNormalize( vecDir );
			QAngle angles;
			VectorAngles( vecDir, angles );
			SetAbsAngles( angles );

			m_Light = (CNewLightPoint *)CreateEntityByName( "newlight_point" );
			if ( m_Light )
			{
				static ConVarRef sk_nihi_shockwave_light_R( "sk_nihi_shockwave_light_R" );
				static ConVarRef sk_nihi_shockwave_light_G( "sk_nihi_shockwave_light_G" );
				static ConVarRef sk_nihi_shockwave_light_B( "sk_nihi_shockwave_light_B" );
				static ConVarRef sk_nihi_shockwave_light_A( "sk_nihi_shockwave_light_A" );
				static ConVarRef sk_nihi_shockwave_light_intensity( "sk_nihi_shockwave_light_intensity" );
				static ConVarRef sk_nihi_shockwave_light_rad( "sk_nihi_shockwave_light_rad" );
				static ConVarRef sk_nihi_shockwave_light_offset( "sk_nihi_shockwave_light_offset" );

				m_Light->SetParent( this );
				m_Light->SetAbsOrigin( GetAbsOrigin() + Vector( 0, 0, sk_nihi_shockwave_light_offset.GetFloat() ) );
				m_Light->m_tLightType = 2;
				m_Light->m_tColor.SetR( sk_nihi_shockwave_light_R.GetInt() );
				m_Light->m_tColor.SetG( sk_nihi_shockwave_light_G.GetInt() );
				m_Light->m_tColor.SetB( sk_nihi_shockwave_light_B.GetInt() );
				m_Light->m_tColor.SetA( sk_nihi_shockwave_light_A.GetInt() );
				m_Light->m_fIntensity = sk_nihi_shockwave_light_intensity.GetFloat();
				m_Light->m_fRange = sk_nihi_shockwave_light_rad.GetFloat() + 10.0f;
				m_Light->Precache();
				DispatchSpawn( m_Light );
				m_Light->Activate();
			}
		}
		break;
	case 2:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_VPHYSICS );
		SetMoveType( MOVETYPE_FLY );
		SetModel( "models/props_xen/c4a4/nihilanth_shockwave_disc.mdl" );
		m_takedamage = DAMAGE_NO;
		myParams.m_fExplosionRadius = 8.0f;
		m_fMyRadius = 1.0f;
		break;

	case 0:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_BBOX );
		SetMoveType( MOVETYPE_FLY );
		SetModel( "models/effects/combineball.mdl" );
		DispatchParticleEffect( "grenade_ballz3", PATTACH_ABSORIGIN_FOLLOW, this );
		EmitSound( "npc.nihilanth.fire_orb_attack_main" );
		m_takedamage = DAMAGE_NO;
		m_nRenderMode = kRenderEnvironmental;
		break;

	case 5:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_BBOX );
		SetMoveType( MOVETYPE_FLY );
		SetModel( "models/dev/nihilanth_mortar_yellow.mdl" );
		DispatchParticleEffect( "grenade_ballz3", PATTACH_ABSORIGIN_FOLLOW, this );
		m_takedamage = DAMAGE_NO;
		m_nRenderMode = kRenderEnvironmental;
		break;

	case 3:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_BBOX );
		SetMoveType( MOVETYPE_NONE );
		SetModel( "models/effects/combineball.mdl" );
		m_pParticleSystem = dynamic_cast<CParticleSystem *>( CreateEntityByName( "info_particle_system" ) );
		if ( m_pParticleSystem )
		{
			m_pParticleSystem->KeyValue( "start_active", "1" );
			m_pParticleSystem->KeyValue( "flag_as_weather", "0" );
			m_pParticleSystem->KeyValue( "effect_name", "nihilanth_vortex_ballz_fire_grow" );
			m_pParticleSystem->SetParent( this );
			m_pParticleSystem->SetLocalOrigin( vec3_origin );
			m_pParticleSystem->Precache();
			DispatchSpawn( m_pParticleSystem );
			m_pParticleSystem->Activate();
		}
		m_nRenderMode = kRenderEnvironmental;
		m_takedamage = DAMAGE_NO;
		m_fTimeToExplode = gpGlobals->curtime + myParams.m_fExplosionDelay;
		break;

	case 4:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_BBOX );
		SetMoveType( MOVETYPE_NONE );
		SetModel( "models/effects/combineball.mdl" );
		m_pParticleSystem = dynamic_cast<CParticleSystem *>( CreateEntityByName( "info_particle_system" ) );
		if ( m_pParticleSystem )
		{
			m_pParticleSystem->KeyValue( "start_active", "1" );
			m_pParticleSystem->KeyValue( "flag_as_weather", "0" );
			m_pParticleSystem->KeyValue( "effect_name", "nihilanth_vortex_ballz_shock_grow" );
			m_pParticleSystem->SetParent( this );
			m_pParticleSystem->SetLocalOrigin( vec3_origin );
			m_pParticleSystem->Precache();
			DispatchSpawn( m_pParticleSystem );
			m_pParticleSystem->Activate();
		}
		m_nRenderMode = kRenderEnvironmental;
		m_takedamage = DAMAGE_NO;
		m_fTimeToExplode = gpGlobals->curtime + myParams.m_fExplosionDelay;
		break;

	case 6:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_NONE );
		SetMoveType( MOVETYPE_NONE );
		SetModel( "models/props_xen/c4a4/nihilanth_portalquad_02.mdl" );
		m_takedamage = DAMAGE_NO;
		m_fTimeToActivate = gpGlobals->curtime + myParams.m_fActivationDelay;
		EmitSound( "npc.nihilanth.pportal_spawn" );
		EmitSound( "npc.nihilanth.pportal_hangloop" );
		break;

	case 7:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_NONE );
		SetMoveType( MOVETYPE_NONE );
		SetModel( "models/props_xen/c4a4/nihilanth_portalquad_01.mdl" );
		m_takedamage = DAMAGE_NO;
		m_fTimeToActivate = gpGlobals->curtime + myParams.m_fActivationDelay;
		EmitSound( "npc.nihilanth.pportal_spawn" );
		EmitSound( "npc.nihilanth.pportal_hangloop" );
		break;

	case 8:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_NONE );
		SetMoveType( MOVETYPE_NONE );
		SetModel( "models/props_xen/c4a4/nihilanth_cylinder_03.mdl" );
		m_takedamage = DAMAGE_NO;
		m_fTimeToActivate = gpGlobals->curtime + myParams.m_fActivationDelay;
		break;

	case 9:
		SetCollisionGroup( COLLISION_GROUP_NONE );
		SetSolid( SOLID_NONE );
		SetMoveType( MOVETYPE_NOCLIP );
		m_takedamage = DAMAGE_NO;
		m_nRenderMode = kRenderEnvironmental;
		m_fTimeToActivate = -1.0f;
		m_nNumShockwaves.Set( myParams.numShockwaves );
		m_iShockwavesIndex = 0;
		break;

	}

	BaseClass::Spawn();

	switch ( myParams.ballType )
	{
	case 0:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_BBOX );
		SetMoveType( MOVETYPE_FLY );
		m_nRenderMode = kRenderEnvironmental;
		break;

	case 5:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_BBOX );
		SetMoveType( MOVETYPE_FLY );
		SetModel( "models/dev/nihilanth_mortar_yellow.mdl" );
		m_takedamage = DAMAGE_NO;
		break;

	case 8:
		SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
		SetSolid( SOLID_NONE );
		SetMoveType( MOVETYPE_NONE );
		break;
	}

	m_bTouched = false;
	m_bSupposeToBeDEAD = false;

	if ( myParams.m_fActivationDelay > 0.0f )
	{
		if ( myParams.ballType == 3 || myParams.ballType == 4 )
		{
			SetThink( &CNihiBallz::MyThinkSleep );
			SetNextThink( gpGlobals->curtime + 0.1 );
		}
		else
		{
			m_fTimeToActivate = myParams.m_fActivationDelay + gpGlobals->curtime;
			SetThink( &CNihiBallz::MyThinkSleep );
			SetNextThink( gpGlobals->curtime + 0.1 );
		}
	}
	else
	{
		MyThinkSleep();
	}

	m_nBallTypeNum = myParams.ballType;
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
