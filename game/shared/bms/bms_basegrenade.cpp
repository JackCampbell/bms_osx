//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Physics-driven and contact grenades
//
//=============================================================================//

#include "cbase.h"
#include "bms_basegrenade.h"
#include "hl2_shareddefs.h"

#ifndef CLIENT_DLL
extern void SendProxy_Angles( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

BEGIN_DATADESC( CBlackMesaBaseGrenade )
	DEFINE_FIELD( m_flCoefficientOfRestitution, FIELD_FLOAT ),
	DEFINE_FIELD( m_vInitialVelocity, FIELD_VECTOR ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CBlackMesaBaseGrenade, DT_BlackMesaBaseGrenade )
	SendPropExclude( "DT_BaseEntity", "m_vecOrigin" ),
	SendPropExclude( "DT_BaseEntity", "m_angRotation" ),
	SendPropVector( SENDINFO( m_vecOrigin ), -1, SPROP_CHANGES_OFTEN|SPROP_COORD_MP_INTEGRAL, 0.0f, HIGH_DEFAULT, SendProxy_Origin ),
	SendPropQAngles( SENDINFO( m_angRotation ), 6, SPROP_CHANGES_OFTEN, SendProxy_Angles ),
	SendPropVector( SENDINFO( m_vecVelocity ), 0 ),
	SendPropVector( SENDINFO( m_vInitialVelocity ), 20, 0, -2000.0f, 2000.0f ),
END_SEND_TABLE()

void CBlackMesaBaseGrenade::PreInit( void )
{
}

CBlackMesaBaseGrenade::~CBlackMesaBaseGrenade()
{
}

void CBlackMesaBaseGrenade::VPhysicsUpdate( IPhysicsObject *pPhysics )
{
	BaseClass::VPhysicsUpdate( pPhysics );

	Vector vel;
	AngularImpulse angVel;
	pPhysics->GetVelocity( &vel, &angVel );

	Vector start = GetAbsOrigin();

	// find all entities that my collision group wouldn't hit, but COLLISION_GROUP_NONE would and bounce off of them as a ray cast
	CTraceFilterCollisionGrenades filter( this, GetThrower() );
	trace_t tr;
	UTIL_TraceLine( start, start + vel * gpGlobals->frametime, CONTENTS_HITBOX|CONTENTS_MONSTER|CONTENTS_SOLID, &filter, &tr );

	bool bHitDamageable = tr.m_pEnt && tr.m_pEnt->m_takedamage != DAMAGE_NO;

	if ( tr.startsolid )
	{
		if ( bHitDamageable )
		{
			Touch( tr.m_pEnt );
		}
		else if ( !m_bInSolid )
		{
			// UNDONE: Do a better contact solution that uses relative velocity?
			vel *= -m_flCoefficientOfRestitution; // bounce backwards
			pPhysics->SetVelocity( &vel, NULL );
		}
#line 74
		m_bInSolid = true;
		return;
	}

	m_bInSolid = false;

	if ( tr.DidHit() )
	{
		Touch( tr.m_pEnt );

		// reflect velocity around normal
		vel = -2.0f * tr.plane.normal * DotProduct( vel, tr.plane.normal ) + vel;
		// The elasticity cvars only matter here, for bounces off entities the physics collision passes through.
		// Bounces off the world come from the model's surface properties.
		vel *= GetElasticity();

		if ( bHitDamageable )
		{
			vel *= 0.5f;
		}

		angVel *= -0.5f;
		pPhysics->SetVelocity( &vel, &angVel );
	}
#line 97
}

int CBlackMesaBaseGrenade::OnTakeDamage( const CTakeDamageInfo &info )
{
	CTakeDamageInfo newInfo = info;
	if ( info.GetDamageType() & DMG_BLAST )
	{
		// Other explosions barely push grenades around
		newInfo.SetDamageForce( newInfo.GetDamageForce() * 0.05f );
	}

	return CBaseEntity::OnTakeDamage( newInfo );
}

#else

BEGIN_DATADESC( CBlackMesaBaseGrenade )
END_DATADESC()

IMPLEMENT_CLIENTCLASS( C_BlackMesaBaseGrenade, DT_BlackMesaBaseGrenade, CBlackMesaBaseGrenade )

BEGIN_RECV_TABLE( C_BlackMesaBaseGrenade, DT_BlackMesaBaseGrenade )
	RecvPropVector( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ) ),
	RecvPropQAngles( RECVINFO_NAME( m_angNetworkAngles, m_angRotation ) ),
	RecvPropVector( RECVINFO( m_vecVelocity ), 0, RecvProxy_LocalVelocity ),
	RecvPropVector( RECVINFO( m_vInitialVelocity ) ),
END_RECV_TABLE()

BEGIN_PREDICTION_DATA( CBlackMesaBaseGrenade )
	DEFINE_PRED_FIELD_TOL( m_vecVelocity, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 0.5f ),
END_PREDICTION_DATA()

#endif // !CLIENT_DLL
#line 109
CBlackMesaBaseGrenade::CBlackMesaBaseGrenade()
{
#ifndef CLIENT_DLL
#line 111
	m_bInSolid = false;
	m_flCoefficientOfRestitution = 0.2f;
#endif
#line 113
	SetSimulatedEveryTick( true );
	m_vInitialVelocity.Init();
}

#ifdef CLIENT_DLL

void C_BlackMesaBaseGrenade::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		// Now stick our initial velocity into the interpolation history 
		CInterpolatedVar< Vector > &interpolator = GetOriginInterpolator();

		interpolator.ClearHistory();
		float changeTime = GetLastChangeTime( LATCH_SIMULATION_VAR );

		// Add a sample 1 second back.
		Vector vCurOrigin = GetLocalOrigin() - m_vInitialVelocity;
		interpolator.AddToHead( changeTime - 1.0, &vCurOrigin, false );

		// Add the current sample.
		vCurOrigin = GetLocalOrigin();
		interpolator.AddToHead( changeTime, &vCurOrigin, false );
	}
}

#else
#line 117
void CBlackMesaBaseGrenade::Spawn( void )
{
	BaseClass::Spawn();

	SetSolidFlags( FSOLID_NOT_STANDABLE );
	SetSolid( SOLID_BBOX );
	AddEffects( EF_NOSHADOW );
	UTIL_SetSize( this, Vector( -2, -2, -2 ), Vector( 2, 2, 2 ) );
	SetCollisionGroup( BMSCOLLISION_GROUP_GRENADE );
	VPhysicsInitNormal( SOLID_BBOX, 0, false );
	// Can be pushed by damage but never dies from it, so it cannot be shot down
	m_takedamage = DAMAGE_EVENTS_ONLY;

	ChangeTeam( GetThrower() ? GetThrower()->GetTeamNumber() : TEAM_UNASSIGNED );
}

void CBlackMesaBaseContactGrenade::Spawn( void )
{
	CBlackMesaBaseDetonator::Spawn();

	SetSolidFlags( FSOLID_NOT_STANDABLE );
	SetSolid( SOLID_BBOX );
	AddEffects( EF_NOSHADOW );
	UTIL_SetSize( this, Vector( -2, -2, -2 ), Vector( 2, 2, 2 ) );
	SetCollisionGroup( BMSCOLLISION_GROUP_PROJECTILE );
	SetMoveType( MOVETYPE_FLYGRAVITY );
	m_takedamage = DAMAGE_EVENTS_ONLY;

	ChangeTeam( GetThrower() ? GetThrower()->GetTeamNumber() : TEAM_UNASSIGNED );
}

void CBlackMesaBaseGrenade::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	m_vInitialVelocity = vecVelocity;
}

void CBlackMesaBaseContactGrenade::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	SetTouch( &CBlackMesaBaseDetonator::ExplodeTouch );
}

#endif // !CLIENT_DLL
