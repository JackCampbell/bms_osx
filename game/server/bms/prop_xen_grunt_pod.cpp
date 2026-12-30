//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen alien grunt pods: break open and release an alien grunt, or any entity named in "SpawnEntityName".
//			prop_xen_grunt_pod is a physics object, prop_xen_grunt_pod_dynamic stays where it is.
//			"PodLightColor" has to be set: without it the pod's light is black.
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "particle_parse.h"
#include "saverestore_utlvector.h"
#include "physics_saverestore.h"
#include "phys_controller.h"
#include <algorithm>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static const char SoundBreak[] = "GruntPodBreak";

#define XEN_GRUNT_POD_IGNORE_SLOTS	16

//-----------------------------------------------------------------------------
// Purpose: Physics grunt pod
//-----------------------------------------------------------------------------
class CXenGruntPod : public CPhysicsProp, public IMotionEvent
{
public:
	DECLARE_CLASS( CXenGruntPod, CPhysicsProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CXenGruntPod();

	virtual void Spawn();
	virtual void Precache();
	virtual bool KeyValue( const char *szKeyName, const char *szValue );
	virtual void OnRestore();
	virtual void Event_Killed( const CTakeDamageInfo &info );
	virtual void UpdateOnRemove();

	virtual simresult_e Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular );

	void UpdateShouldKeepUpright();
	void UpdateEntityCollisionsWith( const char *pszEntityName, bool bEnable );
	void ProcessEntitiesToIgnoreCollisionWith( bool bEnable );

	void InputBreakNSpawn( inputdata_t &inputdata );
	void InputForceInvisON( inputdata_t &inputdata );
	void InputForceInvisOFF( inputdata_t &inputdata );
	void InputSetPodLightColor( inputdata_t &inputdata );
	void InputSetShouldKeepUpright( inputdata_t &inputdata );
	void InputAddTargetEntityToIgnore( inputdata_t &inputdata );
	void InputRemoveTargetEntityToIgnore( inputdata_t &inputdata );

	string_t	m_szSpawnEntityName;
	float		m_fCustomMass;
	IPhysicsMotionController	*m_pPhysicsMotionController;
	bool		m_bShouldKeepUpright;
	string_t	m_strIgnoreCollisionWithTargetEntityNameSlots[XEN_GRUNT_POD_IGNORE_SLOTS];
	CUtlVector< string_t >	m_IgnoreCollisionWithTargetEntityNamesList;
	CNetworkVar( bool, m_bEnablePodLight );
	CNetworkVar( bool, m_bEnableShadows );
	CNetworkVar( color32, m_PodLightColor32 );
};

//-----------------------------------------------------------------------------
// Purpose: Animated (non-physics) grunt pod
//-----------------------------------------------------------------------------
class CDynamicXenGruntPod : public CDynamicProp
{
public:
	DECLARE_CLASS( CDynamicXenGruntPod, CDynamicProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CDynamicXenGruntPod();

	virtual void Spawn();
	virtual void Precache();
	virtual bool KeyValue( const char *szKeyName, const char *szValue );
	virtual void Event_Killed( const CTakeDamageInfo &info );

	void InputBreakNSpawn( inputdata_t &inputdata );
	void InputForceInvisON( inputdata_t &inputdata );
	void InputForceInvisOFF( inputdata_t &inputdata );
	void InputSetPodLightColor( inputdata_t &inputdata );

	string_t	m_szSpawnEntityName;
	float		m_fCustomMass;
	CNetworkVar( bool, m_bEnablePodLight );
	CNetworkVar( bool, m_bEnableShadows );
	CNetworkVar( color32, m_PodLightColor32 );
};

LINK_ENTITY_TO_CLASS( prop_xen_grunt_pod, CXenGruntPod );

IMPLEMENT_SERVERCLASS_ST( CXenGruntPod, DT_XenGruntPod )
	SendPropBool( SENDINFO( m_bEnablePodLight ) ),
	SendPropBool( SENDINFO( m_bEnableShadows ) ),
	SendPropInt( SENDINFO( m_PodLightColor32 ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CXenGruntPod )
	DEFINE_KEYFIELD( m_szSpawnEntityName, FIELD_STRING, "SpawnEntityName" ),
	DEFINE_KEYFIELD( m_fCustomMass, FIELD_FLOAT, "MyCustomMass" ),
	DEFINE_KEYFIELD( m_bEnablePodLight, FIELD_BOOLEAN, "EnablePodLight" ),
	DEFINE_KEYFIELD( m_bEnableShadows, FIELD_BOOLEAN, "EnablePodShadows" ),
	DEFINE_KEYFIELD( m_PodLightColor32, FIELD_COLOR32, "PodLightColor" ),
	// Turns itself upright while it moves. This and the entities to ignore only exist on the physics pod.
	DEFINE_KEYFIELD( m_bShouldKeepUpright, FIELD_BOOLEAN, "ShouldKeepUpright" ),
	DEFINE_PHYSPTR( m_pPhysicsMotionController ),
	DEFINE_INPUTFUNC( FIELD_BOOLEAN, "SetShouldKeepUpright", InputSetShouldKeepUpright ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[0], FIELD_STRING, "TargetEntityToIgnore01" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[1], FIELD_STRING, "TargetEntityToIgnore02" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[2], FIELD_STRING, "TargetEntityToIgnore03" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[3], FIELD_STRING, "TargetEntityToIgnore04" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[4], FIELD_STRING, "TargetEntityToIgnore05" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[5], FIELD_STRING, "TargetEntityToIgnore06" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[6], FIELD_STRING, "TargetEntityToIgnore07" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[7], FIELD_STRING, "TargetEntityToIgnore08" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[8], FIELD_STRING, "TargetEntityToIgnore09" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[9], FIELD_STRING, "TargetEntityToIgnore10" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[10], FIELD_STRING, "TargetEntityToIgnore11" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[11], FIELD_STRING, "TargetEntityToIgnore12" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[12], FIELD_STRING, "TargetEntityToIgnore13" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[13], FIELD_STRING, "TargetEntityToIgnore14" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[14], FIELD_STRING, "TargetEntityToIgnore15" ),
	DEFINE_KEYFIELD( m_strIgnoreCollisionWithTargetEntityNameSlots[15], FIELD_STRING, "TargetEntityToIgnore16" ),
	DEFINE_UTLVECTOR( m_IgnoreCollisionWithTargetEntityNamesList, FIELD_STRING ),
	DEFINE_INPUTFUNC( FIELD_STRING, "AddTargetEntityToIgnore", InputAddTargetEntityToIgnore ),
	DEFINE_INPUTFUNC( FIELD_STRING, "RemoveTargetEntityToIgnore", InputRemoveTargetEntityToIgnore ),
	// Unlike breaking it with damage: no burst effect or sound, and no default grunt. With an empty
	// "SpawnEntityName" nothing comes out. The three inputs below really start with "Input".
	DEFINE_INPUTFUNC( FIELD_VOID, "BreakNSpawn", InputBreakNSpawn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputForceInvisON", InputForceInvisON ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputForceInvisOFF", InputForceInvisOFF ),
	DEFINE_INPUTFUNC( FIELD_COLOR32, "InputSetPodLightColor", InputSetPodLightColor ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_xen_grunt_pod_dynamic, CDynamicXenGruntPod );

IMPLEMENT_SERVERCLASS_ST( CDynamicXenGruntPod, DT_DynamicXenGruntPod )
	SendPropBool( SENDINFO( m_bEnablePodLight ) ),
	SendPropBool( SENDINFO( m_bEnableShadows ) ),
	SendPropInt( SENDINFO( m_PodLightColor32 ) ),
END_SEND_TABLE()

BEGIN_DATADESC( CDynamicXenGruntPod )
	DEFINE_KEYFIELD( m_szSpawnEntityName, FIELD_STRING, "SpawnEntityName" ),
	DEFINE_KEYFIELD( m_fCustomMass, FIELD_FLOAT, "MyCustomMass" ),
	DEFINE_KEYFIELD( m_bEnablePodLight, FIELD_BOOLEAN, "EnablePodLight" ),
	DEFINE_KEYFIELD( m_bEnableShadows, FIELD_BOOLEAN, "EnablePodShadows" ),
	DEFINE_KEYFIELD( m_PodLightColor32, FIELD_COLOR32, "PodLightColor" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "BreakNSpawn", InputBreakNSpawn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputForceInvisON", InputForceInvisON ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputForceInvisOFF", InputForceInvisOFF ),
	DEFINE_INPUTFUNC( FIELD_COLOR32, "InputSetPodLightColor", InputSetPodLightColor ),
END_DATADESC()

void CXenGruntPod::Precache()
{
	BaseClass::Precache();

	PrecacheScriptSound( SoundBreak );
}

void CXenGruntPod::Event_Killed( const CTakeDamageInfo &info )
{
	if ( m_szSpawnEntityName == NULL_STRING )
	{
		m_szSpawnEntityName = AllocPooledString( "npc_alien_grunt_melee" );
	}

	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		Vector vecOrigin = GetAbsOrigin();
		// 100 units above the pod's origin; there is no check for free space.
		pEntity->SetAbsOrigin( vecOrigin + Vector( 0, 0, 100 ) );
		DispatchSpawn( pEntity );
	}

	DispatchParticleEffect( "agrunt_pod_a", GetAbsOrigin() + Vector( 0, 0, 4 ), GetAbsAngles() );
	EmitSound( SoundBreak );

	BaseClass::Event_Killed( info );
}

void CDynamicXenGruntPod::Event_Killed( const CTakeDamageInfo &info )
{
	if ( m_szSpawnEntityName == NULL_STRING )
	{
		m_szSpawnEntityName = AllocPooledString( "npc_alien_grunt_melee" );
	}

	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		Vector vecOrigin = GetAbsOrigin();
		pEntity->SetAbsOrigin( vecOrigin + Vector( 0, 0, 100 ) );
		DispatchSpawn( pEntity );
	}

	DispatchParticleEffect( "agrunt_pod_a", GetAbsOrigin() + Vector( 0, 0, 4 ), GetAbsAngles() );
	EmitSound( SoundBreak );

	BaseClass::Event_Killed( info );
}

void CXenGruntPod::InputBreakNSpawn( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		Vector vecOrigin = GetAbsOrigin();
		pEntity->SetAbsOrigin( vecOrigin + Vector( 0, 0, 100 ) );
		DispatchSpawn( pEntity );
	}

	CTakeDamageInfo info;
	Break( this, info );
}

void CDynamicXenGruntPod::InputBreakNSpawn( inputdata_t &inputdata )
{
	CBaseEntity *pEntity = CreateEntityByName( STRING( m_szSpawnEntityName ) );
	if ( pEntity )
	{
		Vector vecOrigin = GetAbsOrigin();
		pEntity->SetAbsOrigin( vecOrigin + Vector( 0, 0, 100 ) );
		DispatchSpawn( pEntity );
	}

	CTakeDamageInfo info;
	Break( this, info );
}

void CXenGruntPod::InputForceInvisON( inputdata_t &inputdata )
{
	AddEffects( EF_NODRAW | EF_NOSHADOW | EF_NORECEIVESHADOW );
}

void CDynamicXenGruntPod::InputForceInvisON( inputdata_t &inputdata )
{
	AddEffects( EF_NODRAW | EF_NOSHADOW | EF_NORECEIVESHADOW );
}

void CDynamicXenGruntPod::Precache()
{
	BaseClass::Precache();

	PrecacheScriptSound( SoundBreak );
}

IMotionEvent::simresult_e CXenGruntPod::Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular )
{
	Vector vecUp( 0, 0, 1 );
	linear.Init();

	AngularImpulse angVel;
	pObject->GetVelocity( NULL, &angVel );

	matrix3x4_t matrix;
	pObject->GetPositionMatrix( &matrix );

	Vector vecLocalUp;
	VectorIRotate( vecUp, matrix, vecLocalUp );

	float invDeltaTime = 1.0f / deltaTime;
	angular = ComputeRotSpeedToAlignAxes( vecUp, vecLocalUp, angVel, 1.0f, invDeltaTime, 15.0f );
	angular *= invDeltaTime;

	return SIM_LOCAL_ACCELERATION;
}

void CDynamicXenGruntPod::Spawn()
{
	BaseClass::Spawn();

	PrecacheParticleSystem( "agrunt_pod_a" );

	if ( IsMarkedForDeletion() )
		return;

	RemoveFlag( FL_STATICPROP );

	IPhysicsObject *pPhysics = VPhysicsGetObject();
	if ( m_fCustomMass > 1.0f )
	{
		if ( pPhysics )
		{
			pPhysics->SetMass( m_fCustomMass );
		}
		else
		{
			Warning( "Tried to call SetMass() on Agrunt POD %s but it has no physics.\n", STRING( GetEntityName() ) );
		}
	}
}

void CDynamicXenGruntPod::InputForceInvisOFF( inputdata_t &inputdata )
{
	RemoveEffects( EF_NODRAW | EF_NOSHADOW | EF_NORECEIVESHADOW );
}

void CXenGruntPod::InputSetPodLightColor( inputdata_t &inputdata )
{
	color32 clr = inputdata.value.Color32();
	clr.a = 255;
	m_PodLightColor32.Set( clr );
}

void CDynamicXenGruntPod::InputSetPodLightColor( inputdata_t &inputdata )
{
	color32 clr = inputdata.value.Color32();
	clr.a = 255;
	m_PodLightColor32.Set( clr );
}

void CXenGruntPod::InputForceInvisOFF( inputdata_t &inputdata )
{
	RemoveEffects( EF_NODRAW | EF_NOSHADOW | EF_NORECEIVESHADOW );
}

bool CDynamicXenGruntPod::KeyValue( const char *szKeyName, const char *szValue )
{
	bool bRet = BaseClass::KeyValue( szKeyName, szValue );

	if ( !szKeyName )
		return bRet;

	if ( FStrEq( szKeyName, "EnablePodLight" ) )
	{
		NetworkStateChanged( &m_bEnablePodLight );
	}

	if ( FStrEq( szKeyName, "EnablePodShadows" ) )
	{
		NetworkStateChanged( &m_bEnableShadows );
	}

	if ( FStrEq( szKeyName, "PodLightColor" ) )
	{
		NetworkStateChanged( &m_PodLightColor32 );
	}

	return bRet;
}

bool CXenGruntPod::KeyValue( const char *szKeyName, const char *szValue )
{
	bool bRet = BaseClass::KeyValue( szKeyName, szValue );

	if ( !szKeyName )
		return bRet;

	if ( FStrEq( szKeyName, "EnablePodLight" ) )
	{
		NetworkStateChanged( &m_bEnablePodLight );
	}

	if ( FStrEq( szKeyName, "EnablePodShadows" ) )
	{
		NetworkStateChanged( &m_bEnableShadows );
	}

	if ( FStrEq( szKeyName, "PodLightColor" ) )
	{
		NetworkStateChanged( &m_PodLightColor32 );
	}

	return bRet;
}

void CXenGruntPod::InputSetShouldKeepUpright( inputdata_t &inputdata )
{
	m_bShouldKeepUpright = inputdata.value.Bool();
	UpdateShouldKeepUpright();
}

CDynamicXenGruntPod::CDynamicXenGruntPod()
{
	if ( GetModelName() == NULL_STRING )
	{
		SetModelName( AllocPooledString( "models/props_xen/agruntpod.mdl" ) );
	}

	if ( g_pGameRules->IsMultiplayer() )
	{
		UseClientSideAnimation();
	}

	m_fCustomMass = 0;
	m_bEnablePodLight = true;
	m_bEnableShadows = false;
}

void CXenGruntPod::UpdateShouldKeepUpright()
{
	if ( m_bShouldKeepUpright )
	{
		if ( !m_pPhysicsMotionController )
		{
			m_pPhysicsMotionController = physenv->CreateMotionController( this );
			m_pPhysicsMotionController->AttachObject( VPhysicsGetObject(), true );
			m_pPhysicsMotionController->WakeObjects();
		}
	}
	else if ( m_pPhysicsMotionController )
	{
		m_pPhysicsMotionController->ClearObjects();
		physenv->DestroyMotionController( m_pPhysicsMotionController );
		m_pPhysicsMotionController = NULL;
	}
}

CXenGruntPod::CXenGruntPod()
{
	if ( GetModelName() == NULL_STRING )
	{
		SetModelName( AllocPooledString( "models/props_xen/agruntpod.mdl" ) );
	}

	if ( g_pGameRules->IsMultiplayer() )
	{
		UseClientSideAnimation();
	}

	m_fCustomMass = 0;
	m_bEnablePodLight = true;
	m_bEnableShadows = false;
}

void CXenGruntPod::UpdateEntityCollisionsWith( const char *pszEntityName, bool bEnable )
{
	IPhysicsObject *pMyPhys = VPhysicsGetObject();
	CBaseEntity *pEntity = NULL;
#ifdef BMS_WIN32_SERVER
	do
	{
		pEntity = gEntList.FindEntityByName( pEntity, pszEntityName );
		if ( !pEntity )
			continue;
#else
	for ( ;; )
	{
		pEntity = gEntList.FindEntityByName( pEntity, pszEntityName );
		if ( !pEntity )
			break;
#endif

		IPhysicsObject *pOtherPhys = pEntity->VPhysicsGetObject();
		if ( pMyPhys && pOtherPhys )
		{
			if ( bEnable )
			{
				PhysEnableEntityCollisions( pMyPhys, pOtherPhys );
			}
			else
			{
				PhysDisableEntityCollisions( pMyPhys, pOtherPhys );
			}
		}
#ifdef BMS_WIN32_SERVER
	} while ( pEntity );
#else
	}
#endif

	// Bug: the list is kept the wrong way round. Names are added when collision is turned back on and removed when it
	// is turned off, so after loading a save the pod collides with the entities it should ignore.
	int nIndex = m_IgnoreCollisionWithTargetEntityNamesList.FindPredicate( [pszEntityName]( const string_t &iszName )
	{
		return !V_stricmp( STRING( iszName ), pszEntityName );
	} );
	if ( bEnable )
	{
		if ( nIndex == -1 )
		{
			m_IgnoreCollisionWithTargetEntityNamesList.AddToTail( MAKE_STRING( pszEntityName ) );
		}
	}
	else if ( nIndex != -1 )
	{
		m_IgnoreCollisionWithTargetEntityNamesList.Remove( nIndex );
	}
}

void CXenGruntPod::Spawn()
{
	BaseClass::Spawn();

	PrecacheParticleSystem( "agrunt_pod_a" );

	if ( IsMarkedForDeletion() )
		return;

	RemoveFlag( FL_STATICPROP );

	IPhysicsObject *pPhysics = VPhysicsGetObject();
	if ( m_fCustomMass > 1.0f )
	{
		if ( pPhysics )
		{
			pPhysics->SetMass( m_fCustomMass );
		}
		else
		{
			Warning( "Tried to call SetMass() on Agrunt POD %s but it has no physics.\n", STRING( GetEntityName() ) );
		}
	}

	UpdateShouldKeepUpright();

	for ( int i = 0; i < XEN_GRUNT_POD_IGNORE_SLOTS; i++ )
	{
		if ( m_strIgnoreCollisionWithTargetEntityNameSlots[i] != NULL_STRING )
		{
			UpdateEntityCollisionsWith( STRING( m_strIgnoreCollisionWithTargetEntityNameSlots[i] ), false );
		}
	}
}

void CXenGruntPod::ProcessEntitiesToIgnoreCollisionWith( bool bEnable )
{
#ifdef BMS_WIN32_SERVER
	const string_t *p = m_IgnoreCollisionWithTargetEntityNamesList.Base();
	const string_t *pEnd = p + m_IgnoreCollisionWithTargetEntityNamesList.Count();
	for ( ; p != pEnd; ++p )
	{
		UpdateEntityCollisionsWith( STRING( *p ), bEnable );
	}
#else
	for ( string_t iszName : m_IgnoreCollisionWithTargetEntityNamesList )
	{
		UpdateEntityCollisionsWith( STRING( iszName ), bEnable );
	}
#endif
}

void CXenGruntPod::InputAddTargetEntityToIgnore( inputdata_t &inputdata )
{
	UpdateEntityCollisionsWith( inputdata.value.String(), false );
}

void CXenGruntPod::InputRemoveTargetEntityToIgnore( inputdata_t &inputdata )
{
	UpdateEntityCollisionsWith( inputdata.value.String(), true );
}

void CXenGruntPod::OnRestore()
{
	BaseClass::OnRestore();

	UpdateShouldKeepUpright();
	ProcessEntitiesToIgnoreCollisionWith( false );
}

void CXenGruntPod::UpdateOnRemove()
{
	m_bShouldKeepUpright = false;
	UpdateShouldKeepUpright();
	ProcessEntitiesToIgnoreCollisionWith( true );

	BaseClass::UpdateOnRemove();
}
