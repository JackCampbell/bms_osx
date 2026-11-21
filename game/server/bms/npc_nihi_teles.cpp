//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Portals that teleport props in for the Nihilanth.
//
//=============================================================================//

#include "cbase.h"
#include "npc_nihi_teles.h"
#include "hl2_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

LINK_ENTITY_TO_CLASS( nihiportals_teleprops, CNihiPortalsTeleProp );

BEGIN_DATADESC( CNihiPortalsTeleProp )
	DEFINE_EMBEDDED( m_AttackPsychokinesis ),
	DEFINE_FIELD( m_szPropName, FIELD_STRING ),
	DEFINE_FIELD( m_bPropSpawned, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_fTimeToSpawnProp, FIELD_FLOAT ),
	DEFINE_FIELD( m_fTimePropHover, FIELD_FLOAT ),
	DEFINE_FIELD( m_pMyTeleProp, FIELD_CLASSPTR ),
	DEFINE_FIELD( m_bHoldingTeleprop, FIELD_BOOLEAN ),
	DEFINE_THINKFUNC( MyThink ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CNihiPortalsTeleProp, DT_NihiPortalsTeleProp )
	SendPropBool( SENDINFO( m_bHoldingTeleprop ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( prop_physics_teleprop, CPhysicsProp_Teleprop );

BEGIN_DATADESC( CPhysicsProp_Teleprop )
	DEFINE_KEYFIELD( m_bHammerEntity, FIELD_BOOLEAN, "m_bHammerEntity" ),
	DEFINE_KEYFIELD( m_szOwnnerPortalName, FIELD_STRING, "m_szOwnnerPortalName" ),
	DEFINE_FIELD( m_bLightNeeded, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_nTeleState, FIELD_INTEGER ),
	DEFINE_FIELD( m_hMyPortalHandle, FIELD_EHANDLE ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CPhysicsProp_Teleprop, DT_PhysicsProp_Teleprop )
	SendPropBool( SENDINFO( m_bLightNeeded ) ),
	SendPropInt( SENDINFO( m_nTeleState ) ),
	SendPropEHandle( SENDINFO( m_hMyPortalHandle ) ),
END_SEND_TABLE()

//-----------------------------------------------------------------------------
CNihiPortalsTeleProp::CNihiPortalsTeleProp()
{
	m_fTimeToSpawnProp = 0;
	m_fTimePropHover = 0;
	m_fPropLiftForce = 0;
	m_bPropSpawned = false;
	m_pTarget = NULL;
	m_pMyTeleProp = NULL;
	m_bHoldingTeleprop = false;

	SetModelName( AllocPooledString( "models/props_xen/c4a4/nihilanth_teleprop_portal.mdl" ) );

	m_fForceStart = 0;
	m_fForceEnd = 0;
}

//-----------------------------------------------------------------------------
CNihiPortalsTeleProp::~CNihiPortalsTeleProp()
{
}

//-----------------------------------------------------------------------------
void CNihiPortalsTeleProp::Precache( void )
{
	BaseClass::Precache();

	PrecacheModel( STRING( GetModelName() ) );
}

//-----------------------------------------------------------------------------
void CNihiPortalsTeleProp::Spawn( void )
{
	BaseClass::Spawn();

	m_fTimeToSpawnProp += gpGlobals->curtime;
}

//-----------------------------------------------------------------------------
void CNihiPortalsTeleProp::Event_Killed( const CTakeDamageInfo &info )
{
	if ( m_pMyTeleProp )
	{
		OnPsychokinesisObjectLaunched( m_pMyTeleProp, true );
	}

	BaseClass::Event_Killed( info );
}

//-----------------------------------------------------------------------------
void CNihiPortalsTeleProp::MyThinkSleep( void )
{
	if ( gpGlobals->curtime > m_fTimeToActivate )
	{
		m_fTimeToDie = gpGlobals->curtime + m_fTimeToDie;
		SetThink( &CNihiPortalsTeleProp::MyThink );
		SetNextThink( gpGlobals->curtime );
	}
	else
	{
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}

//-----------------------------------------------------------------------------
void CNihiPortalsTeleProp::MyThink( void )
{
	if ( gpGlobals->curtime > m_fTimeToDie )
	{
		UTIL_Remove( this );
		return;
	}

	if ( !m_bPropSpawned && gpGlobals->curtime > m_fTimeToSpawnProp )
	{
		SpawnTheProp();
	}

	SetNextThink( gpGlobals->curtime + 0.1f );
}

//-----------------------------------------------------------------------------
void CNihiPortalsTeleProp::SpawnTheProp( void )
{
	QAngle angles = GetAbsAngles();
	Vector vecForward;
	AngleVectors( angles, &vecForward );

	ConVarRef sk_nihi_teloported_junk_launch_duration( "sk_nihi_teloported_junk_launch_duration" );

	PsychokinesisAttackConfiguration config;
	config.m_flDelayTime = 0;
	config.m_flDelayTimeIncrement = 0;
	config.m_flLiftTime = m_fTimePropHover;
	config.m_vecLiftDirection = vecForward;
	float flLiftForce = m_fPropLiftForce / m_fTimePropHover;
	config.m_flLiftForceStarting = flLiftForce * 0.75f;
	config.m_flLiftForceEnding = flLiftForce * 1.5f;
	config.m_flHoldTime = 0;
	config.m_flHoldTimeIncrement = 0;
	config.m_flLaunchTime = sk_nihi_teloported_junk_launch_duration.GetFloat();
	config.m_flLaunchForceStarting = m_fForceStart;
	config.m_flLaunchForceEnding = m_fForceEnd;
	config.m_pLaunchTargetEntity = m_pTarget;
	config.m_pPossiblePsychokinesisEventListener = this;

	PsychokinesisSummonPosition position = { GetAbsOrigin(), GetAbsAngles() };
	config.m_TeleportDestinations.AddToTail( position );

	PsychokinesisSummonConfiguration summon;
	summon.m_flWeight = 1.0f;
	summon.m_strModelName = m_szPropName;
	config.m_SummonConfigurations.AddToTail( summon );

	m_AttackPsychokinesis.LaunchTeleportedObjects( config );

	m_bPropSpawned = true;
}

//-----------------------------------------------------------------------------
void CNihiPortalsTeleProp::OnPsychokinesisObjectLifted( CBaseEntity *pObject, bool bSummoned )
{
	CPhysicsProp_Teleprop *pTeleProp = dynamic_cast<CPhysicsProp_Teleprop *>( pObject );
	if ( pTeleProp )
	{
		m_pMyTeleProp = pTeleProp;
#ifdef _MSC_VER
		m_bHoldingTeleprop = true;
#else
		if ( !m_bHoldingTeleprop )
			m_bHoldingTeleprop.GetForModify() = true;
#endif
		pTeleProp->m_hMyPortalHandle = this;
		pTeleProp->m_nTeleState = 1;
	}
	else
	{
		Warning( "NihiTelePropPORTALS: NULL Phys Prop ??" );
	}
}

//-----------------------------------------------------------------------------
void CNihiPortalsTeleProp::OnPsychokinesisObjectLaunched( CBaseEntity *pObject, bool bSummoned )
{
	m_pMyTeleProp->m_hMyPortalHandle = NULL;
	m_pMyTeleProp->m_nTeleState = 2;
	m_bHoldingTeleprop = false;
	m_pMyTeleProp = NULL;
}

//-----------------------------------------------------------------------------
CNihiPortalsTeleProp *CNihiPortalsTeleProp::Shoot( CBaseEntity *pOwner, Vector vecOrigin, CBaseEntity *pTarget, NIHI_TELEPROP_PROP_VARIANT_t variant, float flTimeToSpawnProp, float flTimeToDie, float flTimePropHover, float flForceStart, float flForceEnd )
{
	static int tempNihiBallzID = 0;

	CNihiPortalsTeleProp *pPortal = CREATE_ENTITY( CNihiPortalsTeleProp, "nihiportals_teleprops" );
	if ( !pPortal )
		return NULL;

	pPortal->SetAbsOrigin( vecOrigin );
	pPortal->__ballID = GenerateNewBallID();
	pPortal->m_bManualAwake = 0;
	pPortal->m_fTimeToActivate = 0;
	pPortal->m_fTimeToDie = flTimeToDie;
	pPortal->m_fTimeToSpawnProp = flTimeToSpawnProp;
	pPortal->m_fTimePropHover = flTimePropHover;
	pPortal->m_bLightNeeded = true;
	pPortal->m_pTarget = pTarget;
	pPortal->m_szPropName = variant.iszModel;
	pPortal->m_fPropLiftForce = variant.fPortalScale;
	pPortal->m_fForceStart = flForceStart;
	pPortal->m_fForceEnd = flForceEnd;
	pPortal->SetModelName( variant.iszPortalModel );

	pPortal->Precache();
	DispatchSpawn( pPortal );
	pPortal->UpdateFacingToTarget( pTarget );
	pPortal->Activate();
	pPortal->SetOwnerEntity( pOwner );

	tempNihiBallzID++;

	return pPortal;
}

//-----------------------------------------------------------------------------
CPhysicsProp_Teleprop::CPhysicsProp_Teleprop()
{
	m_bLightNeeded = false;
	m_nTeleState = 0;
	m_bHammerEntity = false;
}

//-----------------------------------------------------------------------------
CPhysicsProp_Teleprop::~CPhysicsProp_Teleprop()
{
}

//-----------------------------------------------------------------------------
bool CPhysicsProp_Teleprop::KeyValue( const char *szKeyName, const char *szValue )
{
	return BaseClass::KeyValue( szKeyName, szValue );
}

//-----------------------------------------------------------------------------
void CPhysicsProp_Teleprop::Precache( void )
{
	BaseClass::Precache();

	PrecacheScriptSound( "npc.nihilanth.pportal.throw_attack" );
}

//-----------------------------------------------------------------------------
void CPhysicsProp_Teleprop::Spawn( void )
{
	SetClassname( "prop_physics" );

	BaseClass::Spawn();

	SetBlocksLOS( false );
	SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
	SetClassname( "prop_physics_dissolve" );

	if ( m_bHammerEntity )
	{
		SetMoveType( MOVETYPE_NONE );

		CBaseEntity *pPortalEnt = gEntList.FindEntityByName( NULL, STRING( m_szOwnnerPortalName ) );
		CNihiPortalsTeleProp *pPortal = dynamic_cast<CNihiPortalsTeleProp *>( pPortalEnt );
		if ( pPortal )
		{
			m_hMyPortalHandle = pPortal;
			m_nTeleState = 1;
#ifdef _MSC_VER
			pPortal->m_bHoldingTeleprop = true;
#else
			if ( !pPortal->m_bHoldingTeleprop )
				pPortal->m_bHoldingTeleprop = true;
#endif
		}
	}

	EmitSound( "npc.nihilanth.pportal.throw_attack" );
}
