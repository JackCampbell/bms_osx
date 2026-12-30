//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The Nihilanth's rain of charged blasts on a set of ground points
//
//=============================================================================//

#include "cbase.h"
#include "attackcomponent_blastrain.h"
#include "npc_nihilanth.h"
#include "particle_system.h"
#include "particle_parse.h"
#include "saverestore_utlvector.h"
#include "world.h"
#include <algorithm>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

float CBlastRainSingleAttackController::s_flNextAvailableSoundCue;

BEGIN_DATADESC_NO_BASE( CBlastRainSingleAttackController )
	DEFINE_ARRAY( m_ArrayStateTimeTargets, FIELD_TIME, CBlastRainSingleAttackController::STATE_COUNT ),
	DEFINE_FIELD( m_hWarningParticleSystem, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flDamageAmount, FIELD_FLOAT ),
	DEFINE_FIELD( m_flDamageRadius, FIELD_FLOAT ),
	DEFINE_FIELD( m_vecObjectOrigin, FIELD_VECTOR ),
	DEFINE_FIELD( m_hParentCombatCharacter, FIELD_EHANDLE ),
	DEFINE_FIELD( m_StateCurrent, FIELD_INTEGER ),
END_DATADESC()

BEGIN_DATADESC( CAttackComponentBlastRain )
	DEFINE_UTLVECTOR( m_BlastRainSingleAttackControllersList, FIELD_EMBEDDED ),
	DEFINE_FIELD( m_pNihi, FIELD_CLASSPTR ),
END_DATADESC()

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
inline void CBlastRainSingleAttackController::Explode()
{
	float flCurTime = gpGlobals->curtime;

	CParticleSystem *pParticles = m_hWarningParticleSystem;
	if ( pParticles && !pParticles->IsMarkedForDeletion() )
	{
		pParticles->StopSound( "npc.nihilanth.mortar_charge" );

		if ( s_flNextAvailableSoundCue < flCurTime )
		{
			s_flNextAvailableSoundCue = flCurTime + 0.09375f;
			pParticles->EmitSound( "npc.nihilanth.mortar_explode" );
		}

		pParticles->StopParticleSystem();
	}

	if ( m_bPhase3 )
	{
		DispatchParticleEffect( "nihilanth_attack_bullethell_zap_explode_phase3", m_vecObjectOrigin, vec3_angle );
	}
	else
	{
		DispatchParticleEffect( "nihilanth_attack_bullethell_zap_explode", m_vecObjectOrigin, vec3_angle );
	}

	CBaseCombatCharacter *pParent = m_hParentCombatCharacter;
	if ( pParent && !pParent->IsMarkedForDeletion() )
	{
		CTakeDamageInfo info( pParent, pParent, m_flDamageAmount, DMG_GENERIC );
		info.SetMaxDamage( m_flDamageAmount * 0.5f + 1.0f );
		RadiusDamage( info, m_vecObjectOrigin + Vector( 0, 0, 10 ), m_flDamageRadius, CLASS_NONE, pParent );
	}
}

inline void CBlastRainSingleAttackController::RemoveWarningEffect()
{
	CParticleSystem *pParticles = m_hWarningParticleSystem;
	if ( pParticles && !pParticles->IsMarkedForDeletion() )
	{
		pParticles->RemoveDeferred();
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAttackComponentBlastRain::OnRestore()
{
	EnsureEverythingReady();
}

CAttackComponentBlastRain::~CAttackComponentBlastRain()
{
	for ( CBlastRainSingleAttackController &controller : m_BlastRainSingleAttackControllersList )
	{
		controller.Terminate( true );
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CBlastRainSingleAttackController::ConfigureSingleAttackController( CBaseCombatCharacter *pParent, const Vector &vecOrigin, float flDelay, float flChargeTime, float flDamage, float flRadius, bool bPhase3 )
{
	float flCurTime = gpGlobals->curtime;

	m_hParentCombatCharacter = pParent;

	float flDelayEnd = flCurTime + flDelay;
	float flChargeEnd = flDelayEnd + flChargeTime;
	m_ArrayStateTimeTargets[STATE_DELAY] = flDelayEnd;
	m_ArrayStateTimeTargets[STATE_CHARGE] = flChargeEnd;
	m_ArrayStateTimeTargets[STATE_EXPLODE] = flChargeEnd + 2.5f;

	m_flDamageAmount = flDamage;
	m_flDamageRadius = flRadius;
	m_vecObjectOrigin = vecOrigin;
	m_bPhase3 = bPhase3;
}

void CBlastRainSingleAttackController::OnRestore()
{
}

// A blast that is already showing its warning goes off at once, so killing the Nihilanth can still hurt.
void CBlastRainSingleAttackController::Terminate( bool bRemove )
{
	if ( m_StateCurrent == STATE_CHARGE )
	{
		GotoState( STATE_EXPLODE );
	}

	if ( bRemove )
	{
		GotoState( STATE_FINISHED );
	}
}

bool CBlastRainSingleAttackController::IsFinished() const
{
	return m_StateCurrent == STATE_FINISHED;
}

void CBlastRainSingleAttackController::GotoState( const State &state )
{
	State oldState = m_StateCurrent;
	OnEndState( oldState );
	m_StateCurrent = state;
	OnBeginState( oldState );
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CBlastRainSingleAttackController::OnBeginState( const State &state )
{
	float flCurTime = gpGlobals->curtime;

	switch ( (unsigned int)m_StateCurrent )
	{
	case STATE_CHARGE:
		{
			CParticleSystem *pParticles = dynamic_cast< CParticleSystem * >( CreateEntityByName( "info_particle_system" ) );
			if ( pParticles )
			{
				pParticles->KeyValue( "start_active", "1" );
				pParticles->KeyValue( "flag_as_weather", "0" );
				if ( m_bPhase3 )
				{
					pParticles->KeyValue( "effect_name", "nihilanth_attack_bullethell_zap_pre_phase3" );
				}
				else
				{
					pParticles->KeyValue( "effect_name", "nihilanth_attack_bullethell_zap_pre" );
				}
				pParticles->SetAbsOrigin( m_vecObjectOrigin );
				pParticles->Precache();
				DispatchSpawn( pParticles );
				pParticles->Activate();

				if ( s_flNextAvailableSoundCue < flCurTime )
				{
					s_flNextAvailableSoundCue = flCurTime + 0.09375f;
					pParticles->EmitSound( "npc.nihilanth.mortar_charge" );
				}

				m_hWarningParticleSystem = pParticles;
			}
		}
		break;

	case STATE_EXPLODE:
		{
			CParticleSystem *pParticles = m_hWarningParticleSystem;
			if ( pParticles && !pParticles->IsMarkedForDeletion() )
			{
				pParticles->StopSound( "npc.nihilanth.mortar_charge" );

				if ( s_flNextAvailableSoundCue < flCurTime )
				{
					s_flNextAvailableSoundCue = flCurTime + 0.09375f;
					pParticles->EmitSound( "npc.nihilanth.mortar_explode" );
				}

				pParticles->StopParticleSystem();
			}

			if ( m_bPhase3 )
			{
				DispatchParticleEffect( "nihilanth_attack_bullethell_zap_explode_phase3", m_vecObjectOrigin, vec3_angle );
			}
			else
			{
				DispatchParticleEffect( "nihilanth_attack_bullethell_zap_explode", m_vecObjectOrigin, vec3_angle );
			}

			CBaseCombatCharacter *pParent = m_hParentCombatCharacter;
			if ( pParent && !pParent->IsMarkedForDeletion() )
			{
				CTakeDamageInfo info( pParent, pParent, m_flDamageAmount, DMG_GENERIC );
				info.SetMaxDamage( m_flDamageAmount * 0.5f + 1.0f );
				RadiusDamage( info, m_vecObjectOrigin + Vector( 0, 0, 10 ), m_flDamageRadius, CLASS_NONE, pParent );
			}
		}
		break;

	case STATE_FINISHED:
		RemoveWarningEffect();
		break;

	default:
		break;
	}
}

void CBlastRainSingleAttackController::OnEndState( const State &state )
{
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CBlastRainSingleAttackController::Tick( float flFrameTime )
{
	bool bTimeUp = gpGlobals->curtime > m_ArrayStateTimeTargets[m_StateCurrent];

	switch ( (unsigned int)m_StateCurrent )
	{
	case STATE_INIT:
		GotoState( STATE_DELAY );
		break;

	case STATE_DELAY:
		if ( bTimeUp )
			GotoState( STATE_CHARGE );
		break;

	case STATE_CHARGE:
		if ( bTimeUp )
			GotoState( STATE_EXPLODE );

	// There is no break above, so a blast is finished in the same tick and the 2.5 s set for this state don't count.
	case STATE_EXPLODE:
		if ( bTimeUp )
			GotoState( STATE_FINISHED );
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAttackComponentBlastRain::Tick( float flFrameTime )
{
	FOR_EACH_VEC_BACK( m_BlastRainSingleAttackControllersList, i )
	{
		CBlastRainSingleAttackController &controller = m_BlastRainSingleAttackControllersList[i];
		controller.Tick( flFrameTime );
		if ( controller.IsFinished() )
		{
			m_BlastRainSingleAttackControllersList.Remove( i );
		}
	}

	if ( m_BlastRainSingleAttackControllersList.Count() == 0 && m_pNihi )
	{
		m_pNihi->myParams.NotifyAttackInternal( NIHI_WT_MORTAR, false );
		m_pNihi = NULL;
	}
}

void CAttackComponentBlastRain::EnsureEverythingReady()
{
	if ( GetWorldEntity() )
	{
		CBaseEntity::PrecacheScriptSound( "weapon_tau.UnderCharge" );
		CBaseEntity::PrecacheScriptSound( "BaseExplosionEffect.Sound" );
		CBaseEntity::PrecacheScriptSound( "npc.nihilanth.mortar_charge" );
		CBaseEntity::PrecacheScriptSound( "npc.nihilanth.mortar_explode" );
	}

	PrecacheParticleSystem( "nihilanth_attack_bullethell_zap_pre" );
	PrecacheParticleSystem( "nihilanth_attack_bullethell_zap_explode" );
	PrecacheParticleSystem( "nihilanth_attack_bullethell_zap_pre_phase3" );
	PrecacheParticleSystem( "nihilanth_attack_bullethell_zap_explode_phase3" );
}

void CAttackComponentBlastRain::LaunchBlastRainOnPoints( const CUtlVector<Vector> &points, const BlastRainAttackConfiguration &config, int nMode, Vector vecCenter, CNPC_Nihilanth *pNihilanth, bool bKeepAllPoints )
{
	EnsureEverythingReady();

	CUtlVector<Vector> attackPoints;

	switch ( nMode )
	{
	case 1:
		{
			Vector vecGround = config.m_vecOrigin;

			trace_t tr;
			UTIL_TraceLine( config.m_vecOrigin + Vector( 0, 0, 96 ), config.m_vecOrigin - Vector( 0, 0, MAX_COORD_INTEGER ), MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );
			if ( tr.DidHit() )
			{
				vecGround = tr.endpos;
			}

			for ( int i = 0; i < points.Count(); i++ )
			{
				attackPoints.AddToTail( vecGround + points[i] );
			}
		}
		break;

	case 2:
		{
			Vector vecGround = config.m_vecOrigin;

			trace_t tr;
			UTIL_TraceLine( config.m_vecOrigin + Vector( 0, 0, 96 ), config.m_vecOrigin - Vector( 0, 0, MAX_COORD_INTEGER ), MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );
			if ( tr.DidHit() )
			{
				vecGround = tr.endpos;
			}

			for ( int i = 0; i < points.Count(); i++ )
			{
				attackPoints.AddToTail( vecGround + points[i] );
			}
		}
		break;

	default:
		attackPoints.AddVectorToTail( points );
		break;
	}

	// Put every point on the floor. Points where the floor is more than 64 units higher or lower are dropped, unless
	// bKeepAllPoints.
	int nRemoved = 0;
	for ( int i = attackPoints.Count() - 1; i >= 0; i-- )
	{
		Vector &vecPoint = attackPoints[i];

		float flHeightDiff = 0.0f;
		trace_t tr;
		UTIL_TraceLine( vecPoint + Vector( 0, 0, 96 ), vecPoint - Vector( 0, 0, 4096 ), MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );
		if ( tr.DidHit() )
		{
			flHeightDiff = abs( tr.endpos.z - vecPoint.z );
			vecPoint.z = tr.endpos.z;
		}

		if ( !bKeepAllPoints && flHeightDiff > 64.0f )
		{
			nRemoved++;
			attackPoints.Remove( i );
		}
	}

	std::random_shuffle( attackPoints.begin(), attackPoints.end() );

	for ( int i = attackPoints.Count() - 1; i >= 0; i-- )
	{
		// i / 4 is a whole number: the first four start at once, the next four one delay later, and so on.
		float flDelay = RandomFloat( config.m_flDelayMin, config.m_flDelayMax ) * ( i / 4 );
		float flChargeTime = RandomFloat( config.m_flChargeTimeMin, config.m_flChargeTimeMax );

		CBlastRainSingleAttackController controller;
		controller.ConfigureSingleAttackController( GetParentCombatCharacter(), attackPoints[i], flDelay, flChargeTime, config.m_flDamage, config.m_flDamageRadius, pNihilanth );
		m_BlastRainSingleAttackControllersList.AddToTail( controller );
	}

	DevMsg( "Number of nihi mortars Fired - %d REMOVED - %d\n\n", m_BlastRainSingleAttackControllersList.Count(), nRemoved );

	m_pNihi = pNihilanth;
}

void CAttackComponentBlastRain::LaunchBlastRain( const BlastRainAttackConfiguration &config, CNPC_Nihilanth *pNihilanth )
{
	Vector vecGround = config.m_vecOrigin;

	trace_t tr;
	UTIL_TraceLine( config.m_vecOrigin + Vector( 0, 0, 96 ), config.m_vecOrigin - Vector( 0, 0, MAX_COORD_INTEGER ), MASK_SOLID_BRUSHONLY, NULL, COLLISION_GROUP_NONE, &tr );
	if ( tr.DidHit() )
	{
		vecGround = tr.endpos;
	}

	CUtlVector<Vector> points;

#ifdef _MSC_VER
	int nRings = ceil( config.m_flAttackRadius / config.m_flSpacing );
	for ( int iRing = 0; iRing < nRings; iRing++ )
	{
		float flRadius = iRing * config.m_flSpacing;
		int nNumPoints = ceil( ( 2.0f * M_PI_F * flRadius ) / config.m_flSpacing + FLT_EPSILON );
		float flAngleStep = ( 2.0f * M_PI_F ) / nNumPoints;

		for ( float flAngle = RandomFloat( 0.0f, 1.0f ) * flAngleStep * 0.5f; flAngle < 2.0f * M_PI_F; flAngle += flAngleStep )
		{
			float flX = sinf( flAngle ) * flRadius;
			float flY = cosf( flAngle ) * flRadius;

			float flJitterX = ( ( RandomFloat( 0.0f, 1.0f ) < 0.5f ) ? -1.0f : 1.0f ) * RandomFloat( 0.0078125f, 1.0f );
			float flJitterY = ( ( RandomFloat( 0.0f, 1.0f ) < 0.5f ) ? -1.0f : 1.0f ) * RandomFloat( 0.0078125f, 1.0f );
			Vector vecJitter( flJitterX, flJitterY, 0.0f );

			points.AddToTail( vecJitter.Normalized() * ( RandomFloat( 0.0f, 1.0f ) * config.m_flSpacing * 0.5f ) + Vector( flX, flY, 0.0f ) + vecGround );
		}
	}
#else
	int nRings = ceilf( config.m_flAttackRadius / config.m_flSpacing );
	for ( int iRing = 0; iRing < nRings; iRing++ )
	{
		float flRadius = iRing * config.m_flSpacing;
		int nNumPoints = ceilf( ( flRadius * 2.0f * M_PI_F ) / config.m_flSpacing + FLT_EPSILON );
		float flAngleStep = 2.0f * M_PI_F / nNumPoints;

		for ( float flAngle = RandomFloat( 0.0f, 1.0f ) * 0.5f * flAngleStep; flAngle < 2.0f * M_PI_F; flAngle += flAngleStep )
		{
			Vector vecOffset;
			vecOffset.x = sinf( flAngle ) * flRadius;
			vecOffset.y = cosf( flAngle ) * flRadius;
			vecOffset.z = 0.0f;

			float flJitterX = RandomFloat( 0.0078125f, 1.0f );
			flJitterX *= ( RandomFloat( 0.0f, 1.0f ) < 0.5f ) ? -1.0f : 1.0f;
			float flJitterY = RandomFloat( 0.0078125f, 1.0f );
			flJitterY *= ( RandomFloat( 0.0f, 1.0f ) < 0.5f ) ? -1.0f : 1.0f;
			Vector vecJitter( flJitterX, flJitterY, 0 );
			float flJitter = RandomFloat( 0.0f, 1.0f ) * ( config.m_flSpacing * 0.5f );
			VectorNormalize( vecJitter );

			points.AddToTail( vecGround + vecOffset + vecJitter * flJitter );
		}
	}
#endif

	LaunchBlastRainOnPoints( points, config, 0, vec3_origin, pNihilanth, false );
}
