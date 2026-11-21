//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The Nihilanth's final flash beam.
//
//=============================================================================//

#include "cbase.h"
#include "npc_nihi_animbeam.h"
#include "npc_nihilanth.h"
#include "beam_shared.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define ANIMBEAM_MODEL	"models/props_xen/c4a4/nihilanth_ff_damage_Beam.mdl"

LINK_ENTITY_TO_CLASS( nihianimbeam, CNihiAnimeBeam );

BEGIN_DATADESC( CNihiAnimeBeam )
	DEFINE_FIELD( m_pTarget, FIELD_CLASSPTR ),
	DEFINE_FIELD( m_pBeamTracker, FIELD_CLASSPTR ),
	DEFINE_FIELD( m_fTimeToSpawnBall, FIELD_FLOAT ),
	DEFINE_FIELD( m_fTimeToSpawnDmgBeam, FIELD_FLOAT ),
	DEFINE_FIELD( m_fTTLTracking, FIELD_FLOAT ),
	DEFINE_FIELD( m_fTTLChargeUp, FIELD_FLOAT ),
	DEFINE_FIELD( m_fTTLDamage, FIELD_FLOAT ),
	DEFINE_FIELD( m_nState, FIELD_INTEGER ),
	DEFINE_FIELD( m_fChargeUpFactor, FIELD_FLOAT ),
	DEFINE_FIELD( m_fDamageLength, FIELD_FLOAT ),
	DEFINE_FIELD( m_fRadiusMdlX, FIELD_FLOAT ),
	DEFINE_FIELD( m_fRadiusMdlY, FIELD_FLOAT ),
	DEFINE_FIELD( m_fRadiusMdlZ, FIELD_FLOAT ),
	DEFINE_FUNCTION( MyThink ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CNihiAnimeBeam, DT_NihiAnimeBeam )
	SendPropInt( SENDINFO( m_nState ) ),
	SendPropFloat( SENDINFO( m_fChargeUpFactor ) ),
	SendPropFloat( SENDINFO( m_fDamageLength ) ),
	SendPropFloat( SENDINFO( m_fRadiusMdlX ) ),
	SendPropFloat( SENDINFO( m_fRadiusMdlY ) ),
	SendPropFloat( SENDINFO( m_fRadiusMdlZ ) ),
END_SEND_TABLE()

//-----------------------------------------------------------------------------
CNihiAnimeBeam::CNihiAnimeBeam()
{
	m_pTarget = NULL;
	m_pBeamTracker = NULL;
	m_nState = 0;
	m_fTimeToSpawnBall = 0;
	m_fTimeToSpawnDmgBeam = 0;
	m_fTTLTracking = 0;
	m_fTTLChargeUp = 0;
	m_fTTLDamage = 0;
	m_fDamageLength = 0;
	m_fChargeUpFactor = 0;
	m_fRadiusMdlX = 1.0f;
	m_fRadiusMdlY = 1.0f;
	m_fRadiusMdlZ = 1.0f;
	m_pLight = NULL;
	V_memset( &m_GodRaysStart, 0, sizeof( m_GodRaysStart ) );
	V_memset( &m_GodRaysCharge, 0, sizeof( m_GodRaysCharge ) );
	V_memset( &m_GodRaysDamage, 0, sizeof( m_GodRaysDamage ) );
	m_pDamageBeam = NULL;
	m_pParticle = NULL;
}

//-----------------------------------------------------------------------------
CNihiAnimeBeam::~CNihiAnimeBeam()
{
	if ( m_pBeamTracker )
		UTIL_Remove( m_pBeamTracker );

	if ( m_pDamageBeam )
		UTIL_Remove( m_pDamageBeam );

	if ( m_pParticle )
		UTIL_Remove( m_pParticle );
}

//-----------------------------------------------------------------------------
void CNihiAnimeBeam::OnRestore( void )
{
	BaseClass::OnRestore();
}

//-----------------------------------------------------------------------------
void CNihiAnimeBeam::Touch( CBaseEntity *pOther )
{
	static ConVarRef sk_nihi_ff_damagebeam_dmg( "sk_nihi_ff_damagebeam_dmg" );

	BaseClass::Touch( pOther );
}

//-----------------------------------------------------------------------------
CNihiAnimeBeam *CNihiAnimeBeam::Shoot( CBaseEntity *pOwner, Vector vecOrigin, CBaseEntity *pTarget )
{
	CNihiAnimeBeam *pBeam = CREATE_ENTITY( CNihiAnimeBeam, "nihianimbeam" );

	pBeam->Precache();
	pBeam->SetAbsOrigin( vecOrigin );
	UTIL_SetOrigin( pBeam, vecOrigin );
	pBeam->SetModelScale( 1.0f );
	pBeam->SetOwnerEntity( pOwner );
	pBeam->m_pTarget = pTarget;

	DispatchSpawn( pBeam );
	pBeam->Activate();

	return pBeam;
}

//-----------------------------------------------------------------------------
void CNihiAnimeBeam::UpdateDirectionFromTarget( CBaseEntity *pTarget, bool bSmooth )
{
	static ConVarRef sk_nihi_ff_tracking_speed( "sk_nihi_ff_tracking_speed" );

	if ( pTarget )
	{
		QAngle angles = GetAbsAngles();
		Vector vecForward, vecUp, vecRight;
		AngleVectors( angles, &vecForward, &vecRight, &vecUp );
		VectorNormalize( vecForward );
		VectorNormalize( vecRight );
		VectorNormalize( vecUp );

		Vector vecTarget = pTarget->GetAbsOrigin();
		if ( pTarget->IsPlayer() )
		{
			vecTarget = pTarget->EyePosition();
		}

		Vector vecDir = vecTarget - GetAbsOrigin();
		VectorNormalize( vecDir );

		if ( bSmooth )
		{
			Vector vecDelta = vecDir - vecForward;
			float flDist = vecDelta.Length();
			float flStep = sk_nihi_ff_tracking_speed.GetFloat() * 0.01f;
			if ( flDist <= flStep )
				flStep = flDist;

			VectorNormalize( vecDelta );
			vecDir = vecForward + vecDelta * flStep;
			VectorNormalize( vecDir );
		}

		QAngle angDir;
		VectorAngles( vecDir, angDir );
		SetAbsAngles( angDir );

		if ( m_pBeamTracker )
		{
			m_pBeamTracker->SetEndPos( vecTarget + Vector( 0, 0, -20 ) );
			m_pBeamTracker->RelinkBeam();
		}
	}
	else if ( m_pBeamTracker )
	{
		if ( GetOwnerEntity() )
		{
			QAngle angles = GetAbsAngles();
			Vector vecForward, vecUp, vecRight;
			AngleVectors( angles, &vecForward, &vecRight, &vecUp );
			VectorNormalize( vecForward );
		}

		Vector vecEyes = pTarget->EyePosition();
		m_pBeamTracker->SetEndPos( vecEyes - Vector( 0, 0, 20 ) );
		m_pBeamTracker->RelinkBeam();
	}
}

//-----------------------------------------------------------------------------
void CNihiAnimeBeam::MyThink( void )
{
	static ConVarRef sk_nihi_ff_damagebeam_ttl( "sk_nihi_ff_damagebeam_ttl" );
	static ConVarRef sk_nihi_ff_damagebeam_speed( "sk_nihi_ff_damagebeam_speed" );
	static ConVarRef sk_nihi_ff_damagebeam_rad( "sk_nihi_ff_damagebeam_rad" );
	static ConVarRef sk_nihi_ff_damagebeam_dmg( "sk_nihi_ff_damagebeam_dmg" );
	static ConVarRef sk_nihi_ff_chargeup_delay_2( "sk_nihi_ff_chargeup_delay_2" );

	switch ( m_nState )
	{
	case 0:
		UpdateDirectionFromTarget( m_pTarget, false );

		if ( gpGlobals->curtime > m_fTimeToSpawnBall )
		{
			m_nState = 1;

			if ( m_pLight )
			{
#ifdef _MSC_VER
				m_pLight->m_bEnabled = true;
#else
				if ( !m_pLight->m_bEnabled ) m_pLight->m_bEnabled.GetForModify() = true;
#endif
				DispatchParticleEffect( "nihilanth_attack_final_flash", GetAbsOrigin(), GetAbsAngles(), NULL );
			}
		}
		SetNextThink( gpGlobals->curtime + 0.01f );
		break;

	case 1:
	{
		if ( gpGlobals->curtime < m_fTTLTracking )
		{
			UpdateDirectionFromTarget( m_pTarget, false );
		}
		else
		{
			StopSound( "npc.nihilanth.thinbeam_attack_start" );
			EmitSound( "npc.nihilanth.thinbeam_attack_stop" );
			UTIL_Remove( m_pBeamTracker );
			m_pBeamTracker = NULL;
		}

		m_fChargeUpFactor = ( gpGlobals->curtime - m_fTimeToSpawnDmgBeam ) / m_fTTLChargeUp + 1.0f;
		float flFactor = m_fChargeUpFactor;

		if ( flFactor < sk_nihi_ff_chargeup_delay_2.GetFloat() )
		{
			float flFraction = flFactor * sk_nihi_ff_chargeup_delay_2.GetFloat();
			if ( m_pLight )
			{
				m_GodRaysStart.ChangePoint( m_pLight, &m_GodRaysCharge, flFraction );
				m_LightStart.Change( m_pLight, &m_LightCharge, flFraction );
			}
		}
		else
		{
			if ( m_pLight )
				m_pLight->m_bEnabled = false;

			if ( m_pBeamTracker )
				m_pBeamTracker->SetColor( 255, 255, 255 );
		}

		if ( gpGlobals->curtime > m_fTimeToSpawnDmgBeam )
		{
			EmitSound( "npc.nihilanth.final_flash" );
			m_nState = 2;
			m_fTTLDamage = gpGlobals->curtime + sk_nihi_ff_damagebeam_ttl.GetFloat();

			if ( m_pLight )
			{
				m_GodRaysDamage.ChangePoint( m_pLight, &m_GodRaysDamage, 1.0f );
				m_LightDamage.Change( m_pLight, &m_LightDamage, 1.0f );
#ifdef _MSC_VER
				m_pLight->m_bEnabled = true;
#else
				if ( !m_pLight->m_bEnabled ) m_pLight->m_bEnabled.GetForModify() = true;
#endif
			}
		}
		SetNextThink( gpGlobals->curtime + 0.01f );
	}
		break;

	case 2:
		{
			if ( gpGlobals->curtime < m_fTTLTracking )
			{
				DevMsg( "CNihiAnimeBeam Damaged State Tracking \n" );
				UpdateDirectionFromTarget( m_pTarget, false );
			}
			else
			{
				UTIL_Remove( m_pBeamTracker );
				m_pBeamTracker = NULL;
			}

			if ( gpGlobals->curtime > m_fTTLDamage )
			{
				StopSound( "npc.nihilanth.final_flash" );

				CNPC_Nihilanth *pNihilanth = (CNPC_Nihilanth *)GetOwnerEntity();
				pNihilanth->myParams.NotifyAttackInternal( NIHI_WT_ZAP, false );

				UTIL_Remove( this );
				return;
			}

			m_fDamageLength = m_fDamageLength + sk_nihi_ff_damagebeam_speed.GetFloat() * 0.01f;
			m_fRadiusMdlZ = m_fDamageLength * 0.01f;

			QAngle angles = GetAbsAngles();
			Vector vecForward, vecUp, vecRight;
			AngleVectors( angles, &vecForward, &vecRight, &vecUp );
			VectorNormalize( vecForward );
			VectorNormalize( vecRight );
			VectorNormalize( vecUp );

			Vector vecOrigin = GetAbsOrigin();
			Vector vecEnd = vecOrigin + vecForward * m_fDamageLength;
			float flRadius = sk_nihi_ff_damagebeam_rad.GetFloat();

			Ray_t ray;
			ray.Init( vecOrigin, vecEnd, Vector( 0, -flRadius, -flRadius ), Vector( m_fDamageLength, flRadius, flRadius ) );

			CBaseEntity *pList[256];
			int nCount = UTIL_EntitiesAlongRay( pList, 256, ray, FL_CLIENT );
			for ( int i = 0; i < nCount; i++ )
			{
				if ( !pList[i] )
					continue;

				Vector vecDelta = pList[i]->GetAbsOrigin() - GetAbsOrigin();
				if ( vecDelta.Length2DSqr() < flRadius * flRadius )
					continue;

				CTakeDamageInfo info( this, this, sk_nihi_ff_damagebeam_dmg.GetFloat(), DMG_BURN );
				UTIL_GetLocalPlayer();
				pList[i]->TakeDamage( info );
			}

			SetNextThink( gpGlobals->curtime + 0.01f );
		}
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
void CNihiAnimeBeam::Spawn( void )
{
	static ConVarRef sk_nihi_ff_chargeup_delay( "sk_nihi_ff_chargeup_delay" );
	static ConVarRef sk_nihi_ff_damagebeam_delay( "sk_nihi_ff_damagebeam_delay" );
	static ConVarRef sk_nihi_ff_tracking_time( "sk_nihi_ff_tracking_time" );
	static ConVarRef sk_nihi_ff_tracking_rad( "sk_nihi_ff_tracking_rad" );

	m_fTimeToSpawnBall = gpGlobals->curtime + sk_nihi_ff_chargeup_delay.GetFloat();
	m_fTimeToSpawnDmgBeam = gpGlobals->curtime + sk_nihi_ff_damagebeam_delay.GetFloat();
	m_fTTLTracking = gpGlobals->curtime + sk_nihi_ff_tracking_time.GetFloat();
	m_fTTLChargeUp = sk_nihi_ff_damagebeam_delay.GetFloat() - sk_nihi_ff_chargeup_delay.GetFloat();
	m_fDamageLength = 0;

	SetThink( &CNihiAnimeBeam::MyThink );
	SetNextThink( gpGlobals->curtime + 0.1f );

	if ( m_pTarget )
	{
#ifdef _MSC_VER
		Vector vecTarget = m_pTarget->GetAbsOrigin();
		Vector vecDir = ( GetAbsOrigin() - vecTarget ).Normalized();
		QAngle angles;
#else
		QAngle angles;
		Vector vecTarget = m_pTarget->GetAbsOrigin();
		Vector vecDir = ( GetAbsOrigin() - vecTarget ).Normalized();
#endif

		VectorAngles( vecDir, Vector( 0, 0, 1 ), angles );
		SetAbsAngles( angles );
	}

	SetModel( ANIMBEAM_MODEL );
	BaseClass::Spawn();

	SetCollisionGroup( COLLISION_GROUP_DEBRIS );
	SetSolid( SOLID_BBOX );
	SetMoveType( MOVETYPE_NONE );
	SetName( MAKE_STRING( "AnimBeamName" ) );

	m_pBeamTracker = CBeam::BeamCreate( "sprites/rollermine_shock.vmt", sk_nihi_ff_tracking_rad.GetFloat() );
	if ( m_pBeamTracker )
	{
		m_pBeamTracker->PointsInit( GetAbsOrigin(), GetAbsOrigin() );
		m_pBeamTracker->SetColor( 255, 32, 32 );
		m_pBeamTracker->SetBrightness( 255 );
		m_pBeamTracker->RelinkBeam();
	}

	UpdateDirectionFromTarget( m_pTarget, false );

	m_pLight = (CNewLightPoint *)CreateEntityByName( "newlight_point" );
	m_pLight->SetParent( this );
	m_pLight->SetLocalOrigin( vec3_origin );
	m_pLight->m_bEnabled = false;
	m_pLight->m_tColor.SetR( 27 );
	m_pLight->m_tColor.SetG( 220 );
	m_pLight->m_tColor.SetB( 255 );
	m_pLight->m_tColor.SetA( 255 );
	m_pLight->m_fRange = 99999.0f;
	m_pLight->m_fIntensity = 99999.0f;
	m_pLight->m_tLightType = 2;
#ifdef _MSC_VER
	m_pLight->m_bHasShadow = true;
#else
	if ( !m_pLight->m_bHasShadow ) m_pLight->m_bHasShadow.GetForModify() = true;
#endif
	m_pLight->m_tShadowLod = 2;
	m_pLight->m_fShadowRadius = -1.0f;
	m_pLight->m_fNearZ = 1.0f;
	m_pLight->m_fDepthBias = 0.005f;
	m_pLight->m_fSlopeDepthBias = 2.0f;
	m_pLight->m_fNormalBias = 1.0f;
	m_pLight->m_bLightnGodRayMode = 2;
#ifdef _MSC_VER
	m_pLight->m_bEnableGodRays = true;
#else
	if ( !m_pLight->m_bEnableGodRays ) m_pLight->m_bEnableGodRays.GetForModify() = true;
#endif
	m_pLight->m_fDensity = 1.0f;
	m_pLight->m_fWeight = 1.0f;
	m_pLight->m_fDecay = 1.0f;
	m_pLight->m_fDistFactor = 4.0f;
	m_pLight->m_fExposure = 2.0f;
	m_pLight->m_tColorInner.SetR( 27 );
	m_pLight->m_tColorInner.SetG( 220 );
	m_pLight->m_tColorInner.SetB( 255 );
	m_pLight->m_tColorInner.SetA( 164 );
	m_pLight->m_tColorOuter.SetR( 27 );
	m_pLight->m_tColorOuter.SetG( 220 );
	m_pLight->m_tColorOuter.SetB( 255 );
	m_pLight->m_tColorOuter.SetA( 32 );
	m_pLight->m_tColorRays.SetR( 27 );
	m_pLight->m_tColorRays.SetG( 220 );
	m_pLight->m_tColorRays.SetB( 255 );
	m_pLight->m_tColorRays.SetA( 120 );
	m_pLight->m_nGodRaysType = 1;
	m_pLight->m_fDiskRadius = 64.0f;
	m_pLight->m_fDiskInnerSizePercent = 0.75f;
	m_pLight->m_fEll_FR_ConstA = 0.9f;
	m_pLight->m_fEll_FR_ConstB = 0.1f;
	m_pLight->m_fEll_SR_ConstA = 0.95f;
	m_pLight->m_fEll_SR_ConstB = 0.05f;
	m_pLight->m_fEll_RRF_ConstA = 0.97f;
	m_pLight->m_fEll_RRF_ConstB = 0.03f;
	m_pLight->m_fRotSpeed = 3.14f;
	m_pLight->m_fRotPatternFreq = 100.0f;
#ifdef _MSC_VER
	m_pLight->m_bEnableWorldSpace = true;
#else
	if ( !m_pLight->m_bEnableWorldSpace ) m_pLight->m_bEnableWorldSpace.GetForModify() = true;
#endif

	if ( m_pLight )
	{
		DispatchSpawn( m_pLight );

		m_LightStart.SetUpFromLight( m_pLight );
		m_LightCharge.SetUpFromLight( m_pLight );
		m_LightDamage.SetUpFromLight( m_pLight );
		m_LightStart.m_fIntensity = 99999.0f;
		m_LightStart.m_bEnabled = true;
		m_LightCharge.m_fIntensity = 9999999.0f;
		m_LightCharge.m_bEnabled = true;
		m_LightDamage.m_fIntensity = 9999999.0f;
		m_LightStart.Change( m_pLight, &m_LightStart, 1.0f );

		m_GodRaysStart.SetUpFromLight( m_pLight );
		m_GodRaysCharge.SetUpFromLight( m_pLight );
		m_GodRaysDamage.SetUpFromLight( m_pLight );
		m_GodRaysStart.m_fDiskRadius = 64.0f;
		m_GodRaysStart.m_tColorRays.a = 1;
		m_GodRaysStart.m_fDistFactor = 1.0f;
		m_GodRaysCharge.m_fDiskRadius = 64.0f;
		m_GodRaysCharge.m_tColorRays.a = 120;
		m_GodRaysCharge.m_fDistFactor = 4.0f;
		m_GodRaysDamage.m_fDiskRadius = 64.0f;
		m_GodRaysDamage.m_tColorRays.a = 64;
		m_GodRaysDamage.m_fDistFactor = 2.0f;
		m_GodRaysStart.ChangePoint( m_pLight, &m_GodRaysStart, 1.0f );
	}

	EmitSound( "npc.nihilanth.thinbeam_attack_start" );
}

//-----------------------------------------------------------------------------
void CNihiAnimeBeam::Precache( void )
{
	BaseClass::Precache();

	PrecacheModel( ANIMBEAM_MODEL );
	PrecacheParticleSystem( "nihilanth_attack_final_flash" );
	PrecacheParticleSystem( "nihilanth_attack_finalflash_beam" );
	PrecacheScriptSound( "npc.nihilanth.thinbeam_attack_start" );
	PrecacheScriptSound( "npc.nihilanth.thinbeam_attack_stop" );
	PrecacheScriptSound( "npc.nihilanth.final_flash" );
}

//-----------------------------------------------------------------------------
Class_T CNihiAnimeBeam::Classify( void )
{
	return CLASS_ALIEN_MONSTER;
}
