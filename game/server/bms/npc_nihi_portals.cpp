//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Portals the Nihilanth throws.
//
//=============================================================================//

#include "cbase.h"
#include "npc_nihi_portals.h"
#include "hl2_shareddefs.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define PORTAL_MODEL	"models/props_xen/c4a4/nihilanth_dick.mdl"

LINK_ENTITY_TO_CLASS( nihiportalsbase, CNihiPortalsBase );

BEGIN_DATADESC( CNihiPortalsBase )
	DEFINE_FIELD( __ballID, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_bManualAwake, FIELD_FLOAT, "m_bManualAwake" ),
	DEFINE_FIELD( m_nState, FIELD_INTEGER ),
	DEFINE_KEYFIELD( m_fTimeToActivate, FIELD_FLOAT, "m_fTimeToActivate" ),
	DEFINE_KEYFIELD( m_fTimeToDie, FIELD_FLOAT, "m_fTimeToDie" ),
	DEFINE_KEYFIELD( m_bLightNeeded, FIELD_BOOLEAN, "m_bLightNeeded" ),
	DEFINE_FUNCTION( MyThinkSleep ),
	DEFINE_FUNCTION( MyThink ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CNihiPortalsBase, DT_NihiPortalsBase )
	SendPropInt( SENDINFO( m_nState ) ),
	SendPropFloat( SENDINFO( m_fTimeToActivate ) ),
	SendPropFloat( SENDINFO( m_fTimeToDie ) ),
	SendPropBool( SENDINFO( m_bLightNeeded ) ),
END_SEND_TABLE()

//-----------------------------------------------------------------------------
CNihiPortalsBase::CNihiPortalsBase()
{
	__ballID = -1;
	m_bManualAwake = 0;
	m_nState = 0;
	m_bLightNeeded = false;
	m_fTimeToActivate = 0;
	m_fTimeToDie = 0;

	SetModelName( AllocPooledString( PORTAL_MODEL ) );
}

//-----------------------------------------------------------------------------
CNihiPortalsBase::~CNihiPortalsBase()
{
}

//-----------------------------------------------------------------------------
void CNihiPortalsBase::Precache( void )
{
	BaseClass::Precache();

	PrecacheModel( "models/props_xen/c4a4/nihilanth_portalquad_01.mdl" );
	PrecacheModel( "models/props_xen/c4a4/nihilanth_portalquad_02.mdl" );
	PrecacheModel( PORTAL_MODEL );
	PrecacheModel( STRING( GetModelName() ) );

	PrecacheScriptSound( "npc.nihilanth.pportal_spawn" );
	PrecacheScriptSound( "npc.nihilanth.pportal_hangloop" );
}

//-----------------------------------------------------------------------------
void CNihiPortalsBase::Spawn( void )
{
	BaseClass::Spawn();

	Precache();

	UTIL_SetModel( this, STRING( GetModelName() ) );
	SetCollisionGroup( BMSCOLLISION_GROUP_NIHILANTH );
	SetSolid( SOLID_NONE );
	SetMoveType( MOVETYPE_NONE );
	m_takedamage = DAMAGE_NO;

	EmitSound( "npc.nihilanth.pportal_spawn" );
	EmitSound( "npc.nihilanth.pportal_hangloop" );

	m_nState = 1;

	if ( m_bManualAwake == 0 )
	{
		if ( m_fTimeToActivate > 0 )
		{
			m_fTimeToActivate = gpGlobals->curtime + m_fTimeToActivate;
			SetThink( &CNihiPortalsBase::MyThinkSleep );
			SetNextThink( gpGlobals->curtime + 0.1f );
		}
		else
		{
			MyThinkSleep();
		}
	}
}

//-----------------------------------------------------------------------------
Class_T CNihiPortalsBase::Classify( void )
{
	return CLASS_NIHILANTH;
}

//-----------------------------------------------------------------------------
void CNihiPortalsBase::MyThinkSleep( void )
{
	if ( gpGlobals->curtime > m_fTimeToActivate )
	{
		m_fTimeToDie = gpGlobals->curtime + m_fTimeToDie;
		SetThink( &CNihiPortalsBase::MyThink );
		SetNextThink( gpGlobals->curtime );
	}
	else
	{
		SetNextThink( gpGlobals->curtime + 0.1f );
	}
}

//-----------------------------------------------------------------------------
void CNihiPortalsBase::MyThink( void )
{
	if ( gpGlobals->curtime > m_fTimeToDie )
	{
		UTIL_Remove( this );
		return;
	}

	SetNextThink( gpGlobals->curtime + 0.1f );
}

//-----------------------------------------------------------------------------
void CNihiPortalsBase::ManualAwake( float flDelay )
{
	SetThink( &CNihiPortalsBase::MyThink );
	SetNextThink( gpGlobals->curtime );
}

//-----------------------------------------------------------------------------
int CNihiPortalsBase::GenerateNewBallID( void )
{
	static int tempNihiBallzID = 0;
	return tempNihiBallzID++;
}

//-----------------------------------------------------------------------------
CNihiPortalsBase *CNihiPortalsBase::Shoot( CBaseEntity *pOwner, Vector vecOrigin, QAngle angAngles, float flTimeToActivate, float flTimeToDie, bool bManualAwake, bool bLightNeeded )
{
	CNihiPortalsBase *pPortal = CREATE_ENTITY( CNihiPortalsBase, "nihiportalsbase" );
	if ( !pPortal )
		return NULL;

	pPortal->Precache();
	pPortal->SetAbsOrigin( vecOrigin );
	pPortal->SetAbsAngles( angAngles );
	pPortal->__ballID = GenerateNewBallID();
	pPortal->m_bManualAwake = bManualAwake;
	pPortal->m_fTimeToActivate = flTimeToActivate;
	pPortal->m_fTimeToDie = flTimeToDie;
	pPortal->m_bLightNeeded = bLightNeeded;

	DispatchSpawn( pPortal );
	pPortal->Activate();
	pPortal->SetOwnerEntity( pOwner );

	return pPortal;
}

//-----------------------------------------------------------------------------
void CNihiPortalsBase::UpdateFacingToTarget( CBaseEntity *pTarget )
{
	if ( !pTarget )
		return;

	Vector vecDir = pTarget->GetAbsOrigin() - GetAbsOrigin();
	VectorNormalize( vecDir );

	QAngle angles;
	VectorAngles( vecDir, angles );
	SetAbsAngles( angles );
}
