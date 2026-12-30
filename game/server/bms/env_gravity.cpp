//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Changes gravity, friction and fall damage for the whole level by setting sv_gravity, sv_friction and
//			sv_falldamagescale. Kept in saves; gravityresetter.cpp undoes it at the next level start.
//			For one area only and players only, use trigger_gravity.
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern ConVar sv_gravity;
extern ConVar sv_friction;
extern ConVar sv_falldamagescale;

#define ENV_GRAVITY_UNSET	-666

class CEnvGravity : public CPointEntity
{
public:
	DECLARE_CLASS( CEnvGravity, CPointEntity );
	DECLARE_DATADESC();

	CEnvGravity();

	virtual void OnRestore();

	void InputSetGravity( inputdata_t &inputdata );
	void InputSetFriction( inputdata_t &inputdata );
	void InputSetFallDamageScale( inputdata_t &inputdata );

private:
	int m_Gravity;
	int m_Friction;
	float m_fallDamageScale;
};

BEGIN_DATADESC( CEnvGravity )
	// Gravity and friction are whole numbers here: SetFriction 0.5 becomes 0.
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetGravity", InputSetGravity ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetFriction", InputSetFriction ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "SetFallDamageScale", InputSetFallDamageScale ),
	DEFINE_FIELD( m_Gravity, FIELD_INTEGER ),
	DEFINE_FIELD( m_Friction, FIELD_INTEGER ),
	DEFINE_FIELD( m_fallDamageScale, FIELD_FLOAT ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_gravity, CEnvGravity );

CEnvGravity::CEnvGravity()
{
	m_Gravity = ENV_GRAVITY_UNSET;
	m_Friction = ENV_GRAVITY_UNSET;
	m_fallDamageScale = ENV_GRAVITY_UNSET;
}

void CEnvGravity::InputSetGravity( inputdata_t &inputdata )
{
	sv_gravity.SetValue( inputdata.value.Int() );
	m_Gravity = inputdata.value.Int();
}

void CEnvGravity::InputSetFriction( inputdata_t &inputdata )
{
	sv_friction.SetValue( inputdata.value.Int() );
	m_Friction = inputdata.value.Int();
}

void CEnvGravity::OnRestore()
{
	BaseClass::OnRestore();

	if ( m_Gravity != ENV_GRAVITY_UNSET )
	{
		sv_gravity.SetValue( m_Gravity );
	}

	if ( m_Friction != ENV_GRAVITY_UNSET )
	{
		sv_friction.SetValue( m_Friction );
	}

	if ( m_fallDamageScale > -1.0f )
	{
		sv_falldamagescale.SetValue( m_fallDamageScale );
	}
}

void CEnvGravity::InputSetFallDamageScale( inputdata_t &inputdata )
{
	sv_falldamagescale.SetValue( inputdata.value.Float() );
	m_fallDamageScale = inputdata.value.Float();
}
