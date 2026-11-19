//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Physics prop that the psychokinesis attack component can make glow
//
//=============================================================================//

#ifndef PROP_PHYSICS_PSYCHOKINESIS_H
#define PROP_PHYSICS_PSYCHOKINESIS_H
#ifdef _WIN32
#pragma once
#endif

#include "props.h"

class CPropPhysicsPsychokinesis : public CPhysicsProp
{
public:
	DECLARE_CLASS( CPropPhysicsPsychokinesis, CPhysicsProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	bool IsGlowing() const;
	void SetGlowing( bool bGlowing );

private:
	CNetworkVar( bool, m_bIsGlowing );	// 0x709, sizeof 0x70c
};

#endif // PROP_PHYSICS_PSYCHOKINESIS_H
