//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Conveyor belt that pushes physics objects with a motion controller
//
//=============================================================================//

#include "cbase.h"
#include "vphysics/friction.h"
#include "physics.h"
#include "physics_saverestore.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SF_CONVEYOR_ACTIVE	0x0001

class CFuncConveyor : public CBaseEntity, public IMotionEvent
{
public:
	DECLARE_CLASS( CFuncConveyor, CBaseEntity );
	DECLARE_DATADESC();

	CFuncConveyor() : m_flSpeed( 35.0f ) { }

	virtual void Spawn( void );
	virtual bool CreateVPhysics( void );
	virtual void StartTouch( CBaseEntity *pOther );
	virtual void EndTouch( CBaseEntity *pOther );
	virtual void GetGroundVelocityToApply( Vector &vecGroundVel );

	// IMotionEvent
	virtual simresult_e Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular );

	void InputActivate( inputdata_t &inputdata );
	void InputDeactivate( inputdata_t &inputdata );
	void InputReverseDirection( inputdata_t &inputdata );
	void InputToggle( inputdata_t &inputdata );

private:
	float m_flSpeed;
	QAngle m_angDirection;
	IPhysicsMotionController *m_pController;
};

LINK_ENTITY_TO_CLASS( func_conveyor_bms, CFuncConveyor );
LINK_ENTITY_TO_CLASS( func_conveyor, CFuncConveyor );

BEGIN_DATADESC( CFuncConveyor )
	DEFINE_KEYFIELD( m_angDirection, FIELD_VECTOR, "Direction" ),
	DEFINE_KEYFIELD( m_flSpeed, FIELD_FLOAT, "Speed" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Activate", InputActivate ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Deactivate", InputDeactivate ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ReverseDirection", InputReverseDirection ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Toggle", InputToggle ),
	DEFINE_PHYSPTR( m_pController ),
	DEFINE_FUNCTION( Think ),
END_DATADESC()

void CFuncConveyor::InputReverseDirection( inputdata_t &inputdata )
{
	m_angDirection.x = -m_angDirection.x;
	m_angDirection.y = -m_angDirection.y;
	m_angDirection.z = -m_angDirection.z;
}

bool CFuncConveyor::CreateVPhysics( void )
{
	return VPhysicsInitShadow( false, false ) != NULL;
}

void CFuncConveyor::EndTouch( CBaseEntity *pOther )
{
	IPhysicsObject *pPhysics = pOther->VPhysicsGetObject();
	if ( pPhysics )
	{
		m_pController->DetachObject( pPhysics );
	}

	BaseClass::EndTouch( pOther );
}

void CFuncConveyor::Spawn( void )
{
	SetSolid( SOLID_VPHYSICS );
	SetModel( STRING( GetModelName() ) );
	SetMoveType( MOVETYPE_PUSH );
	AddFlag( FL_WORLDBRUSH | FL_CONVEYOR );

	CreateVPhysics();

	m_pController = physenv->CreateMotionController( this );
	if ( !m_pController )
	{
		RemoveDeferred();
		return;
	}

	m_pController->SetPriority( IPhysicsMotionController::HIGH_PRIORITY );

	IPhysicsObject *pPhysics = VPhysicsGetObject();
	if ( pPhysics )
	{
		pPhysics->SetMaterialIndex( physprops->GetSurfaceIndex( HasSpawnFlags( SF_CONVEYOR_ACTIVE ) ? "conveyor_on" : "conveyor_off" ) );
	}
}

void CFuncConveyor::StartTouch( CBaseEntity *pOther )
{
	if ( !pOther || !pOther->IsPlayer() )
	{
		IPhysicsObject *pPhysics = pOther->VPhysicsGetObject();
		if ( pPhysics )
		{
			pOther->SetGroundEntity( this );
			m_pController->AttachObject( pPhysics, true );
		}
	}

	BaseClass::StartTouch( pOther );
}

void CFuncConveyor::GetGroundVelocityToApply( Vector &vecGroundVel )
{
	if ( !HasSpawnFlags( SF_CONVEYOR_ACTIVE ) )
	{
		vecGroundVel.Init();
		return;
	}

	AngleVectors( m_angDirection, &vecGroundVel );
	vecGroundVel *= m_flSpeed;
}

IMotionEvent::simresult_e CFuncConveyor::Simulate( IPhysicsMotionController *pController, IPhysicsObject *pObject, float deltaTime, Vector &linear, AngularImpulse &angular )
{
	if ( !HasSpawnFlags( SF_CONVEYOR_ACTIVE ) )
		return SIM_NOTHING;

	linear.Init();
	angular.Init();

	Vector vecTarget;
	GetGroundVelocityToApply( vecTarget );

	Vector vecVelocity;
	AngularImpulse angVelocity;
	pObject->GetVelocity( &vecVelocity, &angVelocity );

	Vector vecDelta;
	vecDelta.z = 0.0f;

	if ( fabs( vecVelocity.x ) < fabs( vecTarget.x ) )
		vecDelta.x = vecTarget.x - vecVelocity.x;
	else
		vecDelta.x = -vecVelocity.x * 0.1f;

	if ( fabs( vecVelocity.y ) < fabs( vecTarget.y ) )
		vecDelta.y = vecTarget.y - vecVelocity.y;
	else
		vecDelta.y = -vecVelocity.y * 0.1f;

	if ( fabs( vecTarget.z ) > fabs( vecVelocity.z ) )
		vecDelta.z = vecTarget.z - vecVelocity.z;

	angular = -angVelocity * ( 1.0f / deltaTime );

	pObject->ApplyForceCenter( vecDelta * pObject->GetMass() );

	return SIM_GLOBAL_ACCELERATION;
}

void CFuncConveyor::InputToggle( inputdata_t &inputdata )
{
	if ( !HasSpawnFlags( SF_CONVEYOR_ACTIVE ) )
	{
		AddSpawnFlags( SF_CONVEYOR_ACTIVE );
	}
	else
	{
		RemoveSpawnFlags( SF_CONVEYOR_ACTIVE );
	}
}

void CFuncConveyor::InputDeactivate( inputdata_t &inputdata )
{
	IPhysicsObject *pPhysics = VPhysicsGetObject();
	if ( pPhysics )
	{
		pPhysics->SetMaterialIndex( physprops->GetSurfaceIndex( "conveyor_off" ) );
	}

	RemoveSpawnFlags( SF_CONVEYOR_ACTIVE );
}

void CFuncConveyor::InputActivate( inputdata_t &inputdata )
{
	IPhysicsObject *pPhysics = VPhysicsGetObject();
	if ( pPhysics )
	{
		pPhysics->SetMaterialIndex( physprops->GetSurfaceIndex( "conveyor_on" ) );
	}

	AddSpawnFlags( SF_CONVEYOR_ACTIVE );
}
