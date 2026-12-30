//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Beam that everyone but its owner sees in the team's color in team games. Used by the tripmine.
//
//=============================================================================//

#ifndef ENV_BEAM_TEAM_H
#define ENV_BEAM_TEAM_H
#ifdef _WIN32
#pragma once
#endif

#include "beam_shared.h"

#ifdef CLIENT_DLL
#define CEnvBeamTeam C_EnvBeamTeam
#endif

class CEnvBeamTeam : public CBeam
{
public:
	DECLARE_CLASS( CEnvBeamTeam, CBeam );
	DECLARE_NETWORKCLASS();
#ifdef CLIENT_DLL
	DECLARE_PREDICTABLE();

	virtual int DrawModel( int flags );
#endif
#ifndef CLIENT_DLL
	DECLARE_DATADESC();

	static CEnvBeamTeam *BeamCreate( int iTeam, int iOwnerEntIdx, const char *pSpriteName, float width );
#endif

	CNetworkVar( int, m_iOwnerEntIdx );
};

#endif // ENV_BEAM_TEAM_H
