//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Physics prop that the psychokinesis attack component (attackcomponent_psychokinesis.cpp) can make glow.
//			Otherwise a normal prop_physics. The glow itself is up to the material: the "PsychokinesisCharge"
//			proxy (c_prop_physics_psychokinesis.cpp) reads m_bIsGlowing.
//
//=============================================================================//

#include "cbase.h"
#include "prop_physics_psychokinesis.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_DATADESC( CPropPhysicsPsychokinesis )
	DEFINE_FIELD( m_bIsGlowing, FIELD_BOOLEAN ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CPropPhysicsPsychokinesis, DT_PropPhysicsPsychokinesis )
	SendPropBool( SENDINFO( m_bIsGlowing ) ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( prop_physics_psychokinesis, CPropPhysicsPsychokinesis );

bool CPropPhysicsPsychokinesis::IsGlowing() const
{
	return m_bIsGlowing;
}

void CPropPhysicsPsychokinesis::SetGlowing( bool bGlowing )
{
	m_bIsGlowing = bGlowing;
}
