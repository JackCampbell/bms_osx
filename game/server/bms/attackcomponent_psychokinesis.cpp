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
				IPhysicsObject *pPhysicsObject;
				if ( ValidateAndUnpackPsychokinesisObject( &pObject, &pPhysicsObject ) )
				{
					Vector vecMassCenter;
					pPhysicsObject->LocalToWorld( &vecMassCenter, pPhysicsObject->GetMassCenterLocalSpace() );

					Vector vecToParent = pParent->EyePosition() - vecMassCenter;
					float flDistance = vecToParent.NormalizeInPlace();

					Vector vecPull( 0, 0, 0 );
					if ( flLiftForce > 0.0f )
					{
						vecPull = vecToParent * ( flDistance * 0.125f );
					}

					vecForce += vecPull;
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
		Vector vecForce = controller.ComputeForceVector();
		Vector vecImpulse = vecForce * 1.125f * flMass;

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
	if ( !pObject || const_cast< CBaseEntity * >( pObject )->IsMarkedForDeletion() )
		return false;
	if ( !pObject->VPhysicsGetObject() )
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
	VectorNormalize( vecDirection );

	trace_t tr;
	UTIL_TraceLine( vecEyePosition, vecEyePosition + vecDirection * 65536.0f, MASK_VISIBLE_AND_NPCS, pParent, COLLISION_GROUP_NONE, &tr );
	if ( tr.m_pEnt == pObject )
	{
		tr.endpos += vecOffset;
		trace_t trBack;
		UTIL_TraceLine( tr.endpos, tr.startpos, MASK_VISIBLE_AND_NPCS, pObject, COLLISION_GROUP_NONE, &trBack );
		if ( trBack.m_pEnt == pParent )
			return true;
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

	if ( summonConfigurations.Count() > 0 )
	{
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
	}

	FOR_EACH_VEC_BACK( config.m_TeleportDestinations, i )
	{
		const PsychokinesisSummonPosition &dest = config.m_TeleportDestinations[i];
		PsychokinesisObjectControllerConfiguration controllerConfig;
		controllerConfig.m_flDelayTime = std::max( 0.0625f, config.m_flDelayTime + config.m_flDelayTimeIncrement * i );
		controllerConfig.m_flLiftTime = std::max( 0.0625f, config.m_flLiftTime );
		controllerConfig.m_vecLiftDirection = config.m_vecLiftDirection;
		controllerConfig.m_flLiftForceStarting = config.m_flLiftForceStarting;
		controllerConfig.m_flLiftForceEnding = config.m_flLiftForceEnding;
		controllerConfig.m_flHoldTime = std::max( 0.0625f, config.m_flHoldTime + config.m_flHoldTimeIncrement * i );
		controllerConfig.m_flLaunchTime = std::max( 0.0625f, config.m_flLaunchTime );
		controllerConfig.m_flLaunchForceStarting = config.m_flLaunchForceStarting;
		controllerConfig.m_flLaunchForceEnding = config.m_flLaunchForceEnding;
		controllerConfig.m_pPsychokinesisObject = NULL;
		controllerConfig.m_pLaunchTargetEntity = config.m_pLaunchTargetEntity;
		controllerConfig.m_pParentCombatCharacter = GetParentCombatCharacter();

		float flRandom = RandomFloat( 0.0f, 1.0f );
		FOR_EACH_VEC_BACK( summonConfigurations, j )
		{
			if ( flRandom >= summonConfigurations[j].m_flWeight )
			{
				controllerConfig.m_strSummonedObjectModelName = summonConfigurations[j].m_strModelName;
				break;
			}
		}

		controllerConfig.m_bShouldSummonObject = true;
		controllerConfig.m_vecSummonedObjectPosition = dest.m_vecPosition;
		controllerConfig.m_angSummonedObjectRotation = dest.m_angRotation;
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
		controllerConfig.m_flDelayTime = std::max( 0.0625f, config.m_flDelayTime + config.m_flDelayTimeIncrement * i );
		controllerConfig.m_flLiftTime = std::max( 0.0625f, config.m_flLiftTime );
		controllerConfig.m_vecLiftDirection = config.m_vecLiftDirection;
		controllerConfig.m_flLiftForceStarting = config.m_flLiftForceStarting;
		controllerConfig.m_flLiftForceEnding = config.m_flLiftForceEnding;
		controllerConfig.m_flHoldTime = std::max( 0.0625f, config.m_flHoldTime + config.m_flHoldTimeIncrement * i );
		controllerConfig.m_flLaunchTime = std::max( 0.0625f, config.m_flLaunchTime );
		controllerConfig.m_flLaunchForceStarting = config.m_flLaunchForceStarting;
		controllerConfig.m_flLaunchForceEnding = config.m_flLaunchForceEnding;

		m_SelectedPsychokinesisObjectsList.Remove( i );
		m_LaunchedPsychokinesisObjectsList.AddToTail( pObject );

		controllerConfig.m_pPsychokinesisObject = pObject;
		controllerConfig.m_pLaunchTargetEntity = config.m_pLaunchTargetEntity;
		controllerConfig.m_pParentCombatCharacter = GetParentCombatCharacter();
		controllerConfig.m_bShouldSummonObject = false;
		controllerConfig.m_strSummonedObjectModelName = NULL_STRING;
		controllerConfig.m_vecSummonedObjectPosition.Init();
		controllerConfig.m_angSummonedObjectRotation.Init();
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
inline void CPsychokinesisObjectController::BeginLaunch()
{
	CBaseEntity *pObject;
	IPhysicsObject *pPhysicsObject;
	if ( !ValidateAndUnpackPsychokinesisObject( &pObject, &pPhysicsObject ) )
		return;

	StopParticleEffects( pObject );
	DispatchParticleEffect( "controller_obj_lift_throw_warning", PATTACH_ABSORIGIN_FOLLOW, pObject );
	pObject->StopSound( s_pszMindLiftSound );
	pObject->EmitSound( s_pszMindThrowSound );

	Vector vecVelocity( 0, 0, 0 );
	AngularImpulse angVelocity( 135.0f, 11.25f, 1.40625f );
	pPhysicsObject->SetVelocityInstantaneous( &vecVelocity, &angVelocity );

	Vector vecMassCenter;
	pPhysicsObject->LocalToWorld( &vecMassCenter, pPhysicsObject->GetMassCenterLocalSpace() );

	Vector vecToTarget;
	CBaseEntity *pTarget = m_hLaunchTargetEntity;
	if ( pTarget && !pTarget->IsMarkedForDeletion() )
	{
		Vector vecTargetPosition = pTarget->GetAbsOrigin() + pTarget->GetViewOffset();
		float flAcceleration = ( m_flLaunchForceEnding - m_flLaunchForceStarting ) / ( m_ArrayStateTimeTargets[STATE_LAUNCH] - m_ArrayStateTimeTargets[STATE_HOLD] );

		// Lead the target: solve the travel time under constant force growth a few times
		vecToTarget = vecTargetPosition - vecMassCenter;
		for ( int i = 0; i < 4; i++ )
		{
			float flTime = ( sqrtf( vecToTarget.Length() * 2.0f * flAcceleration + m_flLaunchForceStarting * m_flLaunchForceStarting ) - m_flLaunchForceStarting ) / flAcceleration;

			if ( pTarget->GetMoveType() == MOVETYPE_VPHYSICS )
			{
				IPhysicsObject *pTargetPhysicsObject = pTarget->VPhysicsGetObject();
				if ( pTargetPhysicsObject )
				{
					Vector vecTargetVelocity;
					AngularImpulse angTargetVelocity;
					pTargetPhysicsObject->GetVelocity( &vecTargetVelocity, &angTargetVelocity );
					vecToTarget = vecTargetPosition + vecTargetVelocity * flTime - vecMassCenter;
				}
			}
			else
			{
				vecToTarget = vecTargetPosition + pTarget->GetAbsVelocity() * flTime - vecMassCenter;
			}
		}
	}
	else
	{
		vecToTarget = ( vecMassCenter - Vector( 0, 0, 1048576.0f ) ) - vecMassCenter;
	}

	VectorNormalize( vecToTarget );
	m_vecLaunchTargetDirection = vecToTarget;

	IPsychokinesisEventListener *pListener;
	if ( ValidateAndUnpackPsychokinesisEventListener( &pListener ) )
	{
		pListener->OnPsychokinesisObjectLaunched( pObject, m_bShouldSummonObject );
	}
}

inline void CPsychokinesisObjectController::Release()
{
	CBaseEntity *pObject;
	IPhysicsObject *pPhysicsObject;
	if ( !ValidateAndUnpackPsychokinesisObject( &pObject, &pPhysicsObject ) )
		return;

	StopParticleEffects( pObject );
	m_pPhysicsMotionController->DetachObject( pPhysicsObject );
	pPhysicsObject->EnableGravity( m_bWasGravityEnabledOriginally );
	pPhysicsObject->EnableDrag( m_bWasDragEnabledOriginally );

	CPropPhysicsPsychokinesis *pProp = dynamic_cast< CPropPhysicsPsychokinesis * >( pObject );
	if ( pProp )
	{
		pProp->SetGlowing( false );
	}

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

void CPsychokinesisObjectController::OnBeginState( const State &state )
{
	switch ( m_StateCurrent )
	{
	case STATE_LIFT:
		{
			if ( m_bShouldSummonObject )
			{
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

			CBaseEntity *pObject;
			IPhysicsObject *pPhysicsObject;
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

				IPsychokinesisEventListener *pListener;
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
		BeginLaunch();
		break;

	case STATE_FINISHED:
		Release();
		break;

	default:
		break;
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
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
							if ( !IsMassCenterOfPhysicsObjectVisibleAtOffset( pEntity, Vector( 0, 0, 0 ) ) )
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

		nCandidates = MIN( nCandidates, nMaxObjects );
		for ( int i = 0; i < nCandidates; i++ )
		{
			SelectPsychokinesisObject( candidates[i] );
		}

		return true;
	}

	return false;
}

void CPsychokinesisObjectController::Terminate()
{
	m_StateCurrent = STATE_FINISHED;
	Release();
}

CAttackComponentPsychokinesis::~CAttackComponentPsychokinesis()
{
	for ( CPsychokinesisObjectController &controller : m_PsychokinesisObjectControllersList )
	{
		controller.Terminate();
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
			m_StateCurrent = STATE_HOLD;
		break;

	case STATE_HOLD:
		if ( bTimeUp )
		{
			m_StateCurrent = STATE_LAUNCH;
			BeginLaunch();
		}
		break;

	case STATE_LAUNCH:
		if ( bTimeUp )
		{
			Terminate();
		}
		else
		{
			CBaseEntity *pObject = GetPsychokinesisObject();
			if ( !pObject || pObject->IsMarkedForDeletion() )
			{
				Terminate();
			}
			else
			{
				IPhysicsObject *pPhysicsObject = pObject->VPhysicsGetObject();
				if ( !pPhysicsObject )
				{
					GotoState( STATE_FINISHED );
				}
				else
				{
					Vector vecContactPoint;
					if ( pPhysicsObject->GetContactPoint( &vecContactPoint, NULL ) )
					{
						GotoState( STATE_FINISHED );
					}
				}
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
		m_PsychokinesisObjectControllersList[i].Tick( flFrameTime );
		if ( m_PsychokinesisObjectControllersList[i].IsFinished() )
		{
			CBaseEntity *pObject = m_PsychokinesisObjectControllersList[i].GetPsychokinesisObject();
			m_LaunchedPsychokinesisObjectsList.FindAndRemove( pObject );
			ForgetSharedPsychokinesisObject( pObject );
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
