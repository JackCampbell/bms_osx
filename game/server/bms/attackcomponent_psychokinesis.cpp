//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Lifts physics objects (or summons them through portals) and hurls
//			them at a target
//
//=============================================================================//

#include "cbase.h"
#include "attackcomponent_psychokinesis.h"
#include "baseanimating.h"
#include "props.h"
#include "prop_physics_psychokinesis.h"
#include "particle_parse.h"
#include "physics_shared.h"
#include "saverestore_utlvector.h"
#include "world.h"
#include <algorithm>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Objects in use by any NPC, so that two never grab the same one.
CUtlVector<CBaseEntity *> CAttackComponentPsychokinesis::s_SharedQueuedPsychokinesisObjectsList;

static const char *s_pszMindLiftSound = "npc.nihilanth.mind_lift";
static const char *s_pszMindThrowSound = "npc.nihilanth.mind_throw";

BEGIN_DATADESC_NO_BASE( CPsychokinesisObjectController )
	DEFINE_ARRAY( m_ArrayStateTimeTargets, FIELD_TIME, CPsychokinesisObjectController::STATE_COUNT ),
	DEFINE_FIELD( m_hPsychokinesisObject, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hLaunchTargetEntity, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hParentCombatCharacter, FIELD_EHANDLE ),
	DEFINE_FIELD( m_flLiftForceStarting, FIELD_FLOAT ),
	DEFINE_FIELD( m_flLiftForceEnding, FIELD_FLOAT ),
	DEFINE_FIELD( m_flLaunchForceStarting, FIELD_FLOAT ),
	DEFINE_FIELD( m_flLaunchForceEnding, FIELD_FLOAT ),
	DEFINE_FIELD( m_bWasGravityEnabledOriginally, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bWasDragEnabledOriginally, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_vecLaunchTargetDirection, FIELD_VECTOR ),
	DEFINE_FIELD( m_vecDesiredLiftDirection, FIELD_VECTOR ),
	DEFINE_FIELD( m_bShouldSummonObject, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_strSummonedObjectModelName, FIELD_STRING ),
	DEFINE_FIELD( m_vecSummonedObjectPosition, FIELD_VECTOR ),
	DEFINE_FIELD( m_angSummonedObjectRotation, FIELD_VECTOR ),
	DEFINE_FIELD( m_hPossiblePsychokinesisEventListener, FIELD_EHANDLE ),
	DEFINE_FIELD( m_StateCurrent, FIELD_INTEGER ),
END_DATADESC()

BEGIN_DATADESC( CAttackComponentPsychokinesis )
	DEFINE_UTLVECTOR( m_SelectedPsychokinesisObjectsList, FIELD_EHANDLE ),
	DEFINE_UTLVECTOR( m_LaunchedPsychokinesisObjectsList, FIELD_EHANDLE ),
	DEFINE_UTLVECTOR( m_PsychokinesisObjectControllersList, FIELD_EMBEDDED ),
END_DATADESC()

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
CPsychokinesisObjectController::CPsychokinesisObjectController() :
	m_pPhysicsMotionController( NULL ),
	m_vecLaunchTargetDirection( 0, 0, -1 ),
	m_vecDesiredLiftDirection( 0, 0, 1 ),
	m_bShouldSummonObject( false ),
	m_StateCurrent( STATE_INIT )
{
}

CBaseEntity *CPsychokinesisObjectController::GetPsychokinesisObject()
{
	return m_hPsychokinesisObject;
}

CBaseEntity *CPsychokinesisObjectController::GetPsychokinesisObject() const
{
	return m_hPsychokinesisObject;
}

void CPsychokinesisObjectController::ConfigureObjectController( const PsychokinesisObjectControllerConfiguration &config )
{
	float flDelayEnd = gpGlobals->curtime + config.m_flDelayTime;
	float flLiftEnd = flDelayEnd + config.m_flLiftTime;
	float flHoldEnd = flLiftEnd + config.m_flHoldTime;
	float flLaunchEnd = flHoldEnd + config.m_flLaunchTime;
	m_ArrayStateTimeTargets[STATE_DELAY] = flDelayEnd;
	m_ArrayStateTimeTargets[STATE_LIFT] = flLiftEnd;
	m_ArrayStateTimeTargets[STATE_HOLD] = flHoldEnd;
	m_ArrayStateTimeTargets[STATE_LAUNCH] = flLaunchEnd;

	m_flLiftForceStarting = config.m_flLiftForceStarting;
	m_flLiftForceEnding = config.m_flLiftForceEnding;
	m_flLaunchForceStarting = config.m_flLaunchForceStarting;
	m_flLaunchForceEnding = config.m_flLaunchForceEnding;

	m_hPsychokinesisObject = config.m_pPsychokinesisObject;
	m_hLaunchTargetEntity = config.m_pLaunchTargetEntity;
	m_hParentCombatCharacter = config.m_pParentCombatCharacter;

	m_bShouldSummonObject = config.m_bShouldSummonObject;
	m_strSummonedObjectModelName = config.m_strSummonedObjectModelName;
	m_vecSummonedObjectPosition = config.m_vecSummonedObjectPosition;
	m_angSummonedObjectRotation = config.m_angSummonedObjectRotation;

	m_hPossiblePsychokinesisEventListener = config.m_pPossiblePsychokinesisEventListener;

	m_vecDesiredLiftDirection = config.m_vecLiftDirection;
}

void CPsychokinesisObjectController::SetPhysicsMotionController( IPhysicsMotionController *pController )
{
	m_pPhysicsMotionController = pController;
}

void CPsychokinesisObjectController::OnRestore()
{
	if ( m_StateCurrent == STATE_INIT )
		return;
	if ( m_StateCurrent == STATE_FINISHED )
		return;

	CBaseEntity *pObject;
	IPhysicsObject *pPhysicsObject;
	if ( ValidateAndUnpackPsychokinesisObject( &pObject, &pPhysicsObject ) )
	{
		if ( m_StateCurrent == STATE_LIFT )
		{
			DispatchParticleEffect( "controller_obj_lift", PATTACH_ABSORIGIN_FOLLOW, pObject );
			pObject->EmitSound( s_pszMindLiftSound );
		}

		if ( m_StateCurrent != STATE_DELAY )
		{
			m_pPhysicsMotionController->AttachObject( pPhysicsObject, true );
		}
	}
}

bool CPsychokinesisObjectController::IsFinished() const
{
	return m_StateCurrent == STATE_FINISHED;
}

Vector CPsychokinesisObjectController::ComputeForceVector()
{
	Vector vecForce( 0, 0, 0 );
	float flCurTime = gpGlobals->curtime;

	switch ( m_StateCurrent )
	{
	case STATE_LIFT:
		{
			float flStart = m_ArrayStateTimeTargets[STATE_DELAY];
			float flEnd = m_ArrayStateTimeTargets[STATE_LIFT];
			float flLiftForce = RemapValClamped( flCurTime, flStart, flEnd, m_flLiftForceStarting, m_flLiftForceEnding );
			vecForce = m_vecDesiredLiftDirection * flLiftForce;

			CBaseCombatCharacter *pParent = m_hParentCombatCharacter;
			if ( pParent && !pParent->IsMarkedForDeletion() )
			{
				CBaseEntity *pObject;
				IPhysicsObject *pPhysicsObject = NULL;
				if ( ValidateAndUnpackPsychokinesisObject( &pObject, &pPhysicsObject ) )
				{
					Vector vecMassCenter;
					pPhysicsObject->LocalToWorld( &vecMassCenter, pPhysicsObject->GetMassCenterLocalSpace() );

					Vector vecToParent = pParent->EyePosition() - vecMassCenter;
					float flDistance = vecToParent.NormalizeInPlace();
					// While rising it is also pulled towards the eyes of the NPC, harder the further away it is.
					vecToParent *= flDistance * 0.125f;

					vecForce += ( flLiftForce > 0.0f ) ? vecToParent : Vector( 0, 0, 0 );
				}
			}
		}
		break;

	case STATE_LAUNCH:
		{
			float flStart = m_ArrayStateTimeTargets[STATE_HOLD];
			float flEnd = m_ArrayStateTimeTargets[STATE_LAUNCH];
			float flLaunchForce = RemapValClamped( flCurTime, flStart, flEnd, m_flLaunchForceStarting, m_flLaunchForceEnding );
			vecForce = m_vecLaunchTargetDirection * flLaunchForce;
		}
		break;

	default:
		vecForce = Vector( 0, 0, 0 );
		break;
	}

	return vecForce;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
IMotionEvent::simresult_e CAttackComponentPsychokinesis::Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular )
{
	if ( !pObject )
		return SIM_NOTHING;

	pObject->Wake();

	linear.Init();
	angular.Init();

	int iController = m_PsychokinesisObjectControllersList.FindPredicate( [pObject]( const CPsychokinesisObjectController &controller ) -> bool
	{
		CBaseEntity *pEntity = controller.GetPsychokinesisObject();
		if ( !pEntity || pEntity->IsMarkedForDeletion() )
			return false;
		return pEntity->VPhysicsGetObject() == pObject;
	} );

	if ( iController != -1 )
	{
		CPsychokinesisObjectController &controller = m_PsychokinesisObjectControllersList[iController];
		float flMass = pObject->GetMass();
		// 1.125: a bit more than configured. The aim in STATE_LAUNCH doesn't know about it.
		Vector vecImpulse = flMass * controller.ComputeForceVector() * 1.125f;

		Vector vecMassCenter;
		pObject->LocalToWorld( &vecMassCenter, pObject->GetMassCenterLocalSpace() );
		pObject->CalculateVelocityOffset( vecImpulse, vecMassCenter, &linear, &angular );
	}

	return SIM_GLOBAL_ACCELERATION;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CPsychokinesisObjectController::OnEndState( const State &state )
{
}

bool CPsychokinesisObjectController::ValidateAndUnpackPsychokinesisObject( CBaseEntity **ppObject, IPhysicsObject **ppPhysicsObject )
{
	*ppObject = NULL;
	*ppPhysicsObject = NULL;

	CBaseEntity *pObject = GetPsychokinesisObject();
	if ( !pObject || pObject->IsMarkedForDeletion() )
		return false;

	IPhysicsObject *pPhysicsObject = pObject->VPhysicsGetObject();
	if ( !pPhysicsObject )
		return false;

	*ppObject = pObject;
	*ppPhysicsObject = pPhysicsObject;
	return true;
}

bool CPsychokinesisObjectController::ValidateAndUnpackPsychokinesisEventListener( IPsychokinesisEventListener **ppListener )
{
	*ppListener = NULL;

	CBaseEntity *pEntity = m_hPossiblePsychokinesisEventListener;
	if ( !pEntity || pEntity->IsMarkedForDeletion() )
		return false;

	IPsychokinesisEventListener *pListener = dynamic_cast< IPsychokinesisEventListener * >( pEntity );
	if ( !pListener )
		return false;

	*ppListener = pListener;
	return true;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
bool CAttackComponentPsychokinesis::ForgetSharedPsychokinesisObject( CBaseEntity *pObject )
{
	return s_SharedQueuedPsychokinesisObjectsList.FindAndRemove( pObject );
}

bool CAttackComponentPsychokinesis::IsPsychokinesisObjectValid( const CBaseEntity *pObject )
{
	if ( !pObject || const_cast< CBaseEntity * >( pObject )->IsMarkedForDeletion() || !pObject->VPhysicsGetObject() )
		return false;

	return true;
}

bool CAttackComponentPsychokinesis::ContainsSharedPsychokinesisObject( const CBaseEntity *pObject )
{
	return s_SharedQueuedPsychokinesisObjectsList.Find( const_cast< CBaseEntity * >( pObject ) ) != -1;
}

void CAttackComponentPsychokinesis::EnsurePhysicsMotionControllerReady()
{
	if ( m_pPhysicsMotionController )
		return;

	m_pPhysicsMotionController = physenv->CreateMotionController( this );

	if ( GetWorldEntity() )
	{
		CBaseEntity::PrecacheScriptSound( s_pszMindLiftSound );
		CBaseEntity::PrecacheScriptSound( s_pszMindThrowSound );
	}

	PrecacheParticleSystem( "controller_obj_lift" );
	PrecacheParticleSystem( "controller_obj_lift_throw_warning" );
}

// The NPC has to see the object, and a trace back from the point it sees has to hit the NPC.
bool CAttackComponentPsychokinesis::IsMassCenterOfPhysicsObjectVisibleAtOffset( const CBaseEntity *pObject, Vector vecOffset ) const
{
	const CBaseCombatCharacter *pParent = GetParentCombatCharacter();
	if ( !pParent )
		return false;
	if ( !pObject )
		return false;

	IPhysicsObject *pPhysicsObject = pObject->VPhysicsGetObject();
	if ( !pPhysicsObject )
		return false;

	Vector vecEyePosition = pParent->GetAbsOrigin() + pParent->GetViewOffset();

	Vector vecMassCenter;
	pPhysicsObject->LocalToWorld( &vecMassCenter, pPhysicsObject->GetMassCenterLocalSpace() );

	Vector vecDirection = vecMassCenter - vecEyePosition;

	trace_t tr;
	UTIL_TraceLine( vecEyePosition, vecEyePosition + vecDirection.Normalized() * 65536.0f, MASK_VISIBLE_AND_NPCS, pParent, COLLISION_GROUP_NONE, &tr );
	if ( tr.m_pEnt == pObject )
	{
		tr.endpos += vecOffset;
		trace_t trBack;
		UTIL_TraceLine( tr.endpos, tr.startpos, MASK_VISIBLE_AND_NPCS, pObject, COLLISION_GROUP_NONE, &trBack );
		return trBack.m_pEnt == pParent;
	}

	return false;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CAttackComponentPsychokinesis::LaunchTeleportedObjects( const PsychokinesisAttackConfiguration &config )
{
	EnsurePhysicsMotionControllerReady();

	CUtlVector<PsychokinesisSummonConfiguration> summonConfigurations;
	summonConfigurations.AddVectorToTail( config.m_SummonConfigurations );

	float flTotalWeight = 0.0f;
	for ( int i = 0; i < summonConfigurations.Count(); i++ )
	{
		flTotalWeight += summonConfigurations[i].m_flWeight;
	}

	float flCumulativeWeight = 0.0f;
	for ( int i = 0; i < summonConfigurations.Count(); i++ )
	{
		float flWeight = summonConfigurations[i].m_flWeight;
		summonConfigurations[i].m_flWeight = flCumulativeWeight;
		flCumulativeWeight += flWeight / flTotalWeight;
	}

	FOR_EACH_VEC_BACK( config.m_TeleportDestinations, i )
	{
		const PsychokinesisSummonPosition *pDestinations = config.m_TeleportDestinations.Base();
		PsychokinesisObjectControllerConfiguration controllerConfig;
		controllerConfig.m_flDelayTime = Max( 0.0625f, (float)i * config.m_flDelayTimeIncrement + config.m_flDelayTime );
		controllerConfig.m_flLiftTime = Max( 0.0625f, config.m_flLiftTime );
		controllerConfig.m_vecLiftDirection = config.m_vecLiftDirection;
		controllerConfig.m_flLiftForceStarting = config.m_flLiftForceStarting;
		controllerConfig.m_flLiftForceEnding = config.m_flLiftForceEnding;
		controllerConfig.m_flHoldTime = Max( 0.0625f, (float)i * config.m_flHoldTimeIncrement + config.m_flHoldTime );
		controllerConfig.m_flLaunchTime = Max( 0.0625f, config.m_flLaunchTime );
		controllerConfig.m_flLaunchForceStarting = config.m_flLaunchForceStarting;
		controllerConfig.m_flLaunchForceEnding = config.m_flLaunchForceEnding;
		controllerConfig.m_pPsychokinesisObject = NULL;
		controllerConfig.m_pLaunchTargetEntity = config.m_pLaunchTargetEntity;
		controllerConfig.m_pParentCombatCharacter = GetParentCombatCharacter();
		controllerConfig.m_bShouldSummonObject = true;

		float flRandom = RandomFloat( 0.0f, 1.0f );
		FOR_EACH_VEC_BACK( summonConfigurations, j )
		{
			const PsychokinesisSummonConfiguration &summon = summonConfigurations[j];
			if ( flRandom >= summon.m_flWeight )
			{
				controllerConfig.m_strSummonedObjectModelName = summon.m_strModelName;
				break;
			}
		}

		controllerConfig.m_vecSummonedObjectPosition = pDestinations[i].m_vecPosition;
		controllerConfig.m_angSummonedObjectRotation = pDestinations[i].m_angRotation;
		controllerConfig.m_pPossiblePsychokinesisEventListener = config.m_pPossiblePsychokinesisEventListener;

		CPsychokinesisObjectController controller;
		controller.ConfigureObjectController( controllerConfig );
		controller.SetPhysicsMotionController( m_pPhysicsMotionController );
		m_PsychokinesisObjectControllersList.AddToTail( controller );
	}
}

void CAttackComponentPsychokinesis::LaunchSelectedObjects( const PsychokinesisAttackConfiguration &config )
{
	EnsurePhysicsMotionControllerReady();

	FOR_EACH_VEC_BACK( m_SelectedPsychokinesisObjectsList, i )
	{
		CBaseEntity *pObject = m_SelectedPsychokinesisObjectsList[i];

		PsychokinesisObjectControllerConfiguration controllerConfig;
		controllerConfig.m_flDelayTime = Max( 0.0625f, config.m_flDelayTime + i * config.m_flDelayTimeIncrement );
		controllerConfig.m_flLiftTime = Max( 0.0625f, config.m_flLiftTime );
		controllerConfig.m_vecLiftDirection = config.m_vecLiftDirection;
		controllerConfig.m_flLiftForceStarting = config.m_flLiftForceStarting;
		controllerConfig.m_flLiftForceEnding = config.m_flLiftForceEnding;
		controllerConfig.m_flHoldTime = Max( 0.0625f, config.m_flHoldTime + i * config.m_flHoldTimeIncrement );
		controllerConfig.m_flLaunchTime = Max( 0.0625f, config.m_flLaunchTime );
		controllerConfig.m_flLaunchForceStarting = config.m_flLaunchForceStarting;
		controllerConfig.m_flLaunchForceEnding = config.m_flLaunchForceEnding;
		controllerConfig.m_pPsychokinesisObject = pObject;

		m_SelectedPsychokinesisObjectsList.Remove( i );
		m_LaunchedPsychokinesisObjectsList.AddToTail( pObject );

		controllerConfig.m_pLaunchTargetEntity = config.m_pLaunchTargetEntity;
		controllerConfig.m_pParentCombatCharacter = GetParentCombatCharacter();
		controllerConfig.m_bShouldSummonObject = false;
		controllerConfig.m_strSummonedObjectModelName = NULL_STRING;
		controllerConfig.m_vecSummonedObjectPosition.Init();
		controllerConfig.m_pPossiblePsychokinesisEventListener = config.m_pPossiblePsychokinesisEventListener;

		CPsychokinesisObjectController controller;
		controller.ConfigureObjectController( controllerConfig );
		controller.SetPhysicsMotionController( m_pPhysicsMotionController );
		m_PsychokinesisObjectControllersList.AddToTail( controller );
	}
}

bool CAttackComponentPsychokinesis::RememberSharedPsychokinesisObject( CBaseEntity *pObject )
{
	if ( !IsPsychokinesisObjectValid( pObject ) )
		return false;

	if ( ContainsSharedPsychokinesisObject( pObject ) )
		return false;

	s_SharedQueuedPsychokinesisObjectsList.AddToTail( pObject );
	return true;
}

bool CAttackComponentPsychokinesis::SelectPsychokinesisObject( CBaseEntity *pObject )
{
	if ( !IsPsychokinesisObjectValid( pObject ) )
		return false;

	if ( ContainsSharedPsychokinesisObject( pObject ) )
		return false;

	m_SelectedPsychokinesisObjectsList.AddToTail( pObject );
	RememberSharedPsychokinesisObject( pObject );
	return true;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CPsychokinesisObjectController::OnBeginState( const State &state )
{
	switch ( m_StateCurrent )
	{
	case STATE_LIFT:
		{
			if ( m_bShouldSummonObject )
			{
				// 1000 times the mass of the model, but at most 25 damage per hit.
				CBaseEntity *pSummoned = CreateEntityByName( "prop_physics_teleprop" );
				pSummoned->KeyValue( "physicsdamagescale", "1.0" );
				pSummoned->KeyValue( "physicsdamagelimit", "25.0" );
				pSummoned->KeyValue( "inertiascale", "1.0" );
				pSummoned->KeyValue( "massscale", "1000.0" );
				pSummoned->KeyValue( "model", STRING( m_strSummonedObjectModelName ) );
				pSummoned->KeyValue( "modelscale", "1.0" );
				pSummoned->SetAbsOrigin( m_vecSummonedObjectPosition );
				pSummoned->SetAbsAngles( m_angSummonedObjectRotation );
				pSummoned->Precache();
				DispatchSpawn( pSummoned );
				pSummoned->Activate();

				m_hPsychokinesisObject = pSummoned;
				CAttackComponentPsychokinesis::RememberSharedPsychokinesisObject( pSummoned );

				Vector vecVelocity( 0, 0, 0 );
				AngularImpulse angVelocity( 0, 0, 0 );
				IPhysicsObject *pSummonedPhysicsObject = pSummoned->VPhysicsGetObject();
				if ( pSummonedPhysicsObject )
				{
					pSummonedPhysicsObject->SetVelocityInstantaneous( &vecVelocity, &angVelocity );
				}
			}

#ifdef BMS_WIN32_SERVER
			CBaseEntity *pObject = NULL;
			IPhysicsObject *pPhysicsObject = NULL;
#else
			CBaseEntity *pObject;
			IPhysicsObject *pPhysicsObject;
#endif
			if ( ValidateAndUnpackPsychokinesisObject( &pObject, &pPhysicsObject ) )
			{
				pObject->WakeRestingObjects();

				m_bWasGravityEnabledOriginally = pPhysicsObject->IsGravityEnabled();
				m_bWasDragEnabledOriginally = pPhysicsObject->IsDragEnabled();

				pPhysicsObject->Wake();
				pPhysicsObject->EnableGravity( false );
				pPhysicsObject->EnableDrag( false );

				m_pPhysicsMotionController->AttachObject( pPhysicsObject, true );

				DispatchParticleEffect( "controller_obj_lift", PATTACH_ABSORIGIN_FOLLOW, pObject );
				pObject->EmitSound( s_pszMindLiftSound );

#ifdef BMS_WIN32_SERVER
				IPsychokinesisEventListener *pListener = NULL;
#else
				IPsychokinesisEventListener *pListener;
#endif
				if ( ValidateAndUnpackPsychokinesisEventListener( &pListener ) )
				{
					pListener->OnPsychokinesisObjectLifted( pObject, m_bShouldSummonObject );
				}

				CPropPhysicsPsychokinesis *pProp = dynamic_cast< CPropPhysicsPsychokinesis * >( pObject );
				if ( pProp )
				{
					pProp->SetGlowing( true );
				}
			}
		}
		break;

	case STATE_LAUNCH:
		{
#ifdef BMS_WIN32_SERVER
			CBaseEntity *pObject = NULL;
			IPhysicsObject *pPhysicsObject = NULL;
#else
			CBaseEntity *pObject;
			IPhysicsObject *pPhysicsObject;
#endif
			if ( ValidateAndUnpackPsychokinesisObject( &pObject, &pPhysicsObject ) )
			{
				StopParticleEffects( pObject );
				DispatchParticleEffect( "controller_obj_lift_throw_warning", PATTACH_ABSORIGIN_FOLLOW, pObject );
				pObject->StopSound( s_pszMindLiftSound );
				pObject->EmitSound( s_pszMindThrowSound );

				Vector vecVelocity( 0, 0, 0 );
				AngularImpulse angVelocity( 135.0f, 11.25f, 1.40625f );
				pPhysicsObject->SetVelocityInstantaneous( &vecVelocity, &angVelocity );

				Vector vecMassCenter;
				pPhysicsObject->LocalToWorld( &vecMassCenter, pPhysicsObject->GetMassCenterLocalSpace() );

#ifdef BMS_WIN32_SERVER
				Vector vecTargetPosition = vecMassCenter;
				vecTargetPosition.z -= 1048576.0f;
#else
				Vector vecTargetPosition = vecMassCenter - Vector( 0, 0, 1048576.0f );
#endif
				CBaseEntity *pTarget = m_hLaunchTargetEntity;
				if ( pTarget && !pTarget->IsMarkedForDeletion() )
				{
					Vector vecBaseTarget = pTarget->GetAbsOrigin() + pTarget->GetViewOffset();
					float flStartForce = m_flLaunchForceStarting;
					// Leads a moving target. Aimed once, it doesn't home in. Trap: with equal launch forces this is 0 and
					// the division below gives no valid direction.
					float flAcceleration = ( m_flLaunchForceEnding - flStartForce ) / ( m_ArrayStateTimeTargets[STATE_LAUNCH] - m_ArrayStateTimeTargets[STATE_HOLD] );

					vecTargetPosition = vecBaseTarget;
					for ( int i = 0; i < 4; i++ )
					{
						float flTime = ( sqrtf( ( vecTargetPosition - vecMassCenter ).Length() * 2.0f * flAcceleration + flStartForce * flStartForce ) - flStartForce ) / flAcceleration;

						if ( pTarget->GetMoveType() == MOVETYPE_VPHYSICS )
						{
							IPhysicsObject *pTargetPhysicsObject = pTarget->VPhysicsGetObject();
							if ( pTargetPhysicsObject )
							{
								Vector vecTargetVelocity;
								AngularImpulse angTargetVelocity;
								pTargetPhysicsObject->GetVelocity( &vecTargetVelocity, &angTargetVelocity );
								vecTargetPosition = vecBaseTarget + vecTargetVelocity * flTime;
							}
						}
						else
						{
							vecTargetPosition = vecBaseTarget + pTarget->GetAbsVelocity() * flTime;
						}
					}
				}

#ifdef BMS_WIN32_SERVER
				m_vecLaunchTargetDirection = ( vecTargetPosition - vecMassCenter ).Normalized();
#else
				Vector vecToTarget = vecTargetPosition - vecMassCenter;
				vecToTarget.NormalizeInPlace();
				m_vecLaunchTargetDirection = vecToTarget;
#endif

#ifdef BMS_WIN32_SERVER
				IPsychokinesisEventListener *pListener = NULL;
#else
				IPsychokinesisEventListener *pListener;
#endif
				if ( ValidateAndUnpackPsychokinesisEventListener( &pListener ) )
				{
					pListener->OnPsychokinesisObjectLaunched( pObject, m_bShouldSummonObject );
				}
			}
		}
		break;

	case STATE_FINISHED:
		{
#ifdef BMS_WIN32_SERVER
			CBaseEntity *pObject = NULL;
			IPhysicsObject *pPhysicsObject = NULL;
#else
			CBaseEntity *pObject;
			IPhysicsObject *pPhysicsObject;
#endif
			if ( ValidateAndUnpackPsychokinesisObject( &pObject, &pPhysicsObject ) )
			{
				StopParticleEffects( pObject );
				m_pPhysicsMotionController->DetachObject( pPhysicsObject );
				pPhysicsObject->EnableGravity( m_bWasGravityEnabledOriginally );
				pPhysicsObject->EnableDrag( m_bWasDragEnabledOriginally );

				CPropPhysicsPsychokinesis *pProp = dynamic_cast< CPropPhysicsPsychokinesis * >( pObject );
				if ( pProp )
				{
					pProp->SetGlowing( false );
				}

				// Summoned objects dissolve after the throw, real props get their gravity back and stay.
				if ( m_bShouldSummonObject )
				{
					float flCurTime = gpGlobals->curtime;

					CBaseAnimating *pAnimating = dynamic_cast< CBaseAnimating * >( pObject );
					if ( pAnimating )
					{
						pAnimating->Dissolve( NULL, flCurTime + 1.25f, false, ENTITY_DISSOLVE_ELECTRICAL );
					}

					CAttackComponentPsychokinesis::ForgetSharedPsychokinesisObject( pObject );
				}
			}
		}
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// Picks random ones among all that fit. Returns true when something fitted, even if other NPCs already use all of it.
bool CAttackComponentPsychokinesis::FindAndSelectPsychokinesisObjectsByQuery( int nMaxObjects, float flMinMass, float flMaxMass, const Vector &vecOrigin, float flRadius, bool bRequireVisibility )
{
	CHandle<CBaseEntity> candidates[512];
	int nCandidates = 0;

	{
		CEntitySphereQuery sphere( vecOrigin, flRadius, 0, PARTITION_ENGINE_SOLID_EDICTS );
		for ( CBaseEntity *pEntity; ( pEntity = sphere.GetCurrentEntity() ) != NULL; sphere.NextEntity() )
		{
			if ( pEntity->GetMoveType() != MOVETYPE_VPHYSICS || pEntity->IsMarkedForDeletion() || pEntity->CollisionProp()->GetSolidFlags() != 0 )
				continue;

			IPhysicsObject *pPhysicsObject = pEntity->VPhysicsGetObject();
			if ( !pPhysicsObject || !pPhysicsObject->IsMoveable() || !pPhysicsObject->IsCollisionEnabled() )
				continue;

			float flMass = pPhysicsObject->GetMass();
			if ( flMass >= flMinMass && flMass <= flMaxMass )
			{
				if ( !bRequireVisibility || IsMassCenterOfPhysicsObjectVisibleAtOffset( pEntity, Vector( 0, 0, 0 ) ) )
				{
					if ( IsPsychokinesisObjectValid( pEntity ) )
					{
						candidates[nCandidates] = pEntity;
						nCandidates++;
					}
				}
			}
		}
	}

	if ( nCandidates > 0 )
	{
		std::random_shuffle( candidates, candidates + nCandidates );

		nCandidates = MIN( nCandidates, nMaxObjects );
		for ( int i = 0; i < nCandidates; i++ )
		{
			SelectPsychokinesisObject( candidates[i] );
		}

		return true;
	}

	return false;
}

// Room for 512 objects of that name in range, without a check.
bool CAttackComponentPsychokinesis::FindAndSelectPsychokinesisObjectsByName( const char *pszName, int nMaxObjects, float flMinMass, float flMaxMass, const Vector &vecOrigin, float flRadius, bool bRequireVisibility )
{
	CHandle<CBaseEntity> candidates[512];
	int nCandidates = 0;

	CBaseEntity *pEntity = NULL;
	while ( true )
	{
		pEntity = gEntList.FindEntityByName( pEntity, pszName );
		if ( !pEntity )
			break;

		if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS && !pEntity->IsMarkedForDeletion() && pEntity->CollisionProp()->GetSolidFlags() == 0 )
		{
			IPhysicsObject *pPhysicsObject = pEntity->VPhysicsGetObject();
			if ( pPhysicsObject && pPhysicsObject->IsMoveable() && pPhysicsObject->IsCollisionEnabled() )
			{
				float flMass = pPhysicsObject->GetMass();
				if ( flMass >= flMinMass && flMass <= flMaxMass )
				{
					if ( pEntity->GetAbsOrigin().DistTo( vecOrigin ) <= flRadius )
					{
						if ( bRequireVisibility )
						{
							Vector vecOffset( 0, 0, 0 );
							if ( !IsMassCenterOfPhysicsObjectVisibleAtOffset( pEntity, vecOffset ) )
								continue;
						}

						if ( IsPsychokinesisObjectValid( pEntity ) )
						{
							candidates[nCandidates] = pEntity;
							nCandidates++;
						}
					}
				}
			}
		}
	}

	if ( nCandidates > 0 )
	{
		std::random_shuffle( candidates, candidates + nCandidates );

		for ( int i = 0; i < Min( nMaxObjects, nCandidates ); i++ )
		{
			SelectPsychokinesisObject( candidates[i] );
		}

		return true;
	}

	return false;
}

void CPsychokinesisObjectController::Terminate()
{
	GotoState( STATE_FINISHED );
}

CAttackComponentPsychokinesis::~CAttackComponentPsychokinesis()
{
	for ( CPsychokinesisObjectController &controller : m_PsychokinesisObjectControllersList )
	{
		controller.GotoState( CPsychokinesisObjectController::STATE_FINISHED );
	}

	if ( m_pPhysicsMotionController )
	{
		m_pPhysicsMotionController->ClearObjects();
		physenv->DestroyMotionController( m_pPhysicsMotionController );
		m_pPhysicsMotionController = NULL;
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
void CPsychokinesisObjectController::Tick( float flFrameTime )
{
	bool bTimeUp = gpGlobals->curtime > m_ArrayStateTimeTargets[m_StateCurrent];

	switch ( m_StateCurrent )
	{
	case STATE_INIT:
		GotoState( m_pPhysicsMotionController ? STATE_DELAY : STATE_FINISHED );
		break;

	case STATE_DELAY:
		if ( bTimeUp )
			GotoState( STATE_LIFT );
		break;

	case STATE_LIFT:
		if ( bTimeUp )
			GotoState( STATE_HOLD );
		break;

	case STATE_HOLD:
		if ( bTimeUp )
			GotoState( STATE_LAUNCH );
		break;

	case STATE_LAUNCH:
		{
			if ( bTimeUp )
			{
				GotoState( STATE_FINISHED );
				break;
			}

			CBaseEntity *pObject = m_hPsychokinesisObject.Get();
			if ( !pObject || pObject->IsMarkedForDeletion() )
			{
				GotoState( STATE_FINISHED );
				break;
			}

			IPhysicsObject *pPhysicsObject = pObject->VPhysicsGetObject();
			if ( !pPhysicsObject )
			{
				GotoState( STATE_FINISHED );
				break;
			}

			Vector vecContactPoint;
			// The throw ends at the first thing it touches.
			if ( pPhysicsObject->GetContactPoint( &vecContactPoint, NULL ) )
			{
				GotoState( STATE_FINISHED );
			}
		}
		break;

	default:
		break;
	}
}

void CAttackComponentPsychokinesis::Tick( float flFrameTime )
{
	FOR_EACH_VEC_BACK( m_PsychokinesisObjectControllersList, i )
	{
		CPsychokinesisObjectController &controller = m_PsychokinesisObjectControllersList[i];
		controller.Tick( flFrameTime );
		if ( controller.IsFinished() )
		{
			CBaseEntity *pObject = controller.GetPsychokinesisObject();
			m_LaunchedPsychokinesisObjectsList.FindAndRemove( pObject );
			int iShared = s_SharedQueuedPsychokinesisObjectsList.Find( pObject );
			if ( iShared != -1 )
				s_SharedQueuedPsychokinesisObjectsList.Remove( iShared );
			m_PsychokinesisObjectControllersList.Remove( i );
		}
	}
}

void CPsychokinesisObjectController::GotoState( const State &state )
{
	State oldState = m_StateCurrent;
	OnEndState( oldState );
	m_StateCurrent = state;
	OnBeginState( oldState );
}

void CAttackComponentPsychokinesis::OnRestore()
{
	EnsurePhysicsMotionControllerReady();

	for ( CPsychokinesisObjectController &controller : m_PsychokinesisObjectControllersList )
	{
		controller.SetPhysicsMotionController( m_pPhysicsMotionController );
		controller.OnRestore();
	}

	for ( CHandle<CBaseEntity> &hObject : m_SelectedPsychokinesisObjectsList )
	{
		RememberSharedPsychokinesisObject( hObject );
	}

	for ( CHandle<CBaseEntity> &hObject : m_LaunchedPsychokinesisObjectsList )
	{
		RememberSharedPsychokinesisObject( hObject );
	}
}
