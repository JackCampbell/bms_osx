//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Hologram emitter prop with a small blue light beam that inputs switch on and off.
//			The model is fixed, and the beam starts off.
//
//=============================================================================//

#include "cbase.h"
#include "baseanimating.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define HOLO_EMITTER_MODEL		"models/items/holo_emitter.mdl"
#define SF_SPOTLIGHT_NO_DYNAMIC_LIGHT	0x2

class CEnv_Holo_Emitter : public CBaseAnimating
{
public:
	DECLARE_CLASS( CEnv_Holo_Emitter, CBaseAnimating );
	DECLARE_DATADESC();

	void InputTurnOn( inputdata_t &inputdata );
	void InputTurnOff( inputdata_t &inputdata );

	virtual void Precache();
	virtual void Spawn();
	void CreateLight();

private:
	EHANDLE m_hLight;
};

BEGIN_DATADESC( CEnv_Holo_Emitter )
	DEFINE_FIELD( m_hLight, FIELD_EHANDLE ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOn", InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOff", InputTurnOff ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_holo_emitter, CEnv_Holo_Emitter );

void CEnv_Holo_Emitter::InputTurnOn( inputdata_t &inputdata )
{
	if ( m_hLight )
	{
		m_hLight->AcceptInput( "LightOn", this, this, variant_t(), 3 );
	}
}

void CEnv_Holo_Emitter::InputTurnOff( inputdata_t &inputdata )
{
	if ( m_hLight )
	{
		m_hLight->AcceptInput( "LightOff", this, this, variant_t(), 3 );
	}
}

void CEnv_Holo_Emitter::Precache()
{
	BaseClass::Precache();
	PrecacheModel( HOLO_EMITTER_MODEL );
}

void CEnv_Holo_Emitter::Spawn()
{
	BaseClass::Spawn();
	SetModel( HOLO_EMITTER_MODEL );
	CreateLight();
}

void CEnv_Holo_Emitter::CreateLight()
{
	if ( m_hLight )
		return;

	m_hLight = CBaseEntity::CreateNoSpawn( "point_spotlight", vec3_origin, vec3_angle );
	if ( !m_hLight )
		return;

	// Only the visible beam, 16 units long. It lights nothing around it.
	m_hLight->KeyValue( "SpotlightWidth", "16" );
	m_hLight->KeyValue( "SpotlightLength", "16" );
	m_hLight->AddSpawnFlags( SF_SPOTLIGHT_NO_DYNAMIC_LIGHT );
	m_hLight->Spawn();
	m_hLight->SetRenderColor( 20, 181, 214, 255 );
	m_hLight->SetParent( this );
	m_hLight->m_nRenderFX = 15;
	m_hLight->SetLocalOrigin( Vector( 0, 0, 1 ) );
	m_hLight->SetLocalAngles( QAngle( -90, 0, 0 ) );
}
