//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the flying, non-physics Black Mesa projectiles
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "hl2_shareddefs.h"

#ifndef CLIENT_DLL
extern void SendProxy_Angles( const SendProp *pProp, const void *pStruct, const void *pData, DVariant *pOut, int iElement, int objectID );
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

BEGIN_DATADESC( CBlackMesaBaseProjectile )
	DEFINE_FIELD( m_vInitialVelocity, FIELD_VECTOR ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CBlackMesaBaseProjectile, DT_BlackMesaBaseProjectile )
	SendPropExclude( "DT_BaseEntity", "m_vecOrigin" ),
	SendPropExclude( "DT_BaseEntity", "m_angRotation" ),
	SendPropVector( SENDINFO( m_vecOrigin ), -1, SPROP_CHANGES_OFTEN|SPROP_COORD_MP_INTEGRAL, 0.0f, HIGH_DEFAULT, SendProxy_Origin ),
	SendPropQAngles( SENDINFO( m_angRotation ), 6, SPROP_CHANGES_OFTEN, SendProxy_Angles ),
	// Clamped to 2000 units/s per axis. Clients only use it to smooth the first moments of the flight.
	SendPropVector( SENDINFO( m_vInitialVelocity ), 12, 0, -2000.0f, 2000.0f ),
END_SEND_TABLE()

#else

BEGIN_DATADESC( CBlackMesaBaseProjectile )
	DEFINE_FIELD( m_vInitialVelocity, FIELD_VECTOR ),
END_DATADESC()

IMPLEMENT_CLIENTCLASS( C_BlackMesaBaseProjectile, DT_BlackMesaBaseProjectile, CBlackMesaBaseProjectile )

BEGIN_RECV_TABLE( C_BlackMesaBaseProjectile, DT_BlackMesaBaseProjectile )
	RecvPropVector( RECVINFO_NAME( m_vecNetworkOrigin, m_vecOrigin ) ),
	RecvPropQAngles( RECVINFO_NAME( m_angNetworkAngles, m_angRotation ) ),
	RecvPropVector( RECVINFO( m_vInitialVelocity ) ),
END_RECV_TABLE()

BEGIN_PREDICTION_DATA( CBlackMesaBaseProjectile )
	DEFINE_PRED_FIELD_TOL( m_vecVelocity, FIELD_VECTOR, FTYPEDESC_INSENDTABLE, 0.5f ),
END_PREDICTION_DATA()

#endif // !CLIENT_DLL
#line 32
CBlackMesaBaseProjectile::~CBlackMesaBaseProjectile()
{
}

#ifdef CLIENT_DLL
C_BlackMesaBaseProjectile::C_BlackMesaBaseProjectile()
{
	m_vInitialVelocity.Init();
}
#endif
#line 36
unsigned int CBlackMesaBaseProjectile::PhysicsSolidMaskForEntity( void ) const
{
	// Hits the hitboxes of a character, not its bounding box
	return BaseClass::PhysicsSolidMaskForEntity() | CONTENTS_HITBOX;
}

#ifndef CLIENT_DLL
#line 41
void CBlackMesaBaseProjectile::Spawn( void )
{
	Precache();

	SetSolid( SOLID_BBOX );
	SetMoveType( MOVETYPE_FLY, MOVECOLLIDE_FLY_CUSTOM );
	AddEFlags( EFL_NO_WATER_VELOCITY_CHANGE );
	AddEffects( EF_NOSHADOW );
	SetCollisionGroup( BMSCOLLISION_GROUP_PROJECTILE );
	UTIL_SetSize( this, -Vector( 0, 0, 0 ), Vector( 0, 0, 0 ) );
	m_takedamage = DAMAGE_NO;
	// Trap: 0 means "not set" to the movement code. It is weightless because of MOVETYPE_FLY. A child that
	// switches to MOVETYPE_FLYGRAVITY without its own SetGravity() falls with full sv_gravity.
	SetGravity( 0.0f );
	AddFlag( FL_GRENADE );
}

CBlackMesaBaseProjectile::CBlackMesaBaseProjectile()
{
	m_vInitialVelocity.Init();
}

#endif // !CLIENT_DLL
#line 61
void CBlackMesaBaseProjectile::Precache( void )
{
	BaseClass::Precache();
}

#ifdef CLIENT_DLL

void C_BlackMesaBaseProjectile::PostDataUpdate( DataUpdateType_t type )
{
	// Pass through to the base class.
	BaseClass::PostDataUpdate( type );

	if ( type == DATA_UPDATE_CREATED )
	{
		// Now stick our initial velocity and angles into the interpolation history.
		CInterpolatedVar<Vector> &interpolator = GetOriginInterpolator();
		interpolator.ClearHistory();

		CInterpolatedVar<QAngle> &rotInterpolator = GetRotationInterpolator();
		rotInterpolator.ClearHistory();

		float flChangeTime = GetLastChangeTime( LATCH_SIMULATION_VAR );

		// Add a sample 1 second back.
		Vector vCurOrigin = GetLocalOrigin() - m_vInitialVelocity;
		interpolator.AddToHead( flChangeTime - 1.0f, &vCurOrigin, false );

		QAngle vCurAngles = GetLocalAngles();
		rotInterpolator.AddToHead( flChangeTime - 1.0f, &vCurAngles, false );

		// Add the current sample.
		vCurOrigin = GetLocalOrigin();
		interpolator.AddToHead( flChangeTime, &vCurOrigin, false );

		rotInterpolator.AddToHead( flChangeTime - 1.0, &vCurAngles, false );
	}
}

#else
#line 66
void CBlackMesaBaseProjectile::Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower )
{
	BaseClass::Init( vecVelocity, vecAngVelocity, pThrower );

	m_vInitialVelocity = vecVelocity;
}

#endif // !CLIENT_DLL
