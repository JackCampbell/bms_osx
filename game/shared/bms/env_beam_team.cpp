//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Beam that is only drawn for one team
//
//=============================================================================//

#include "cbase.h"
#include "env_beam_team.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( EnvBeamTeam, DT_EnvBeamTeam )

LINK_ENTITY_TO_CLASS( beamteam, CEnvBeamTeam );

BEGIN_NETWORK_TABLE( CEnvBeamTeam, DT_EnvBeamTeam )
#ifndef CLIENT_DLL
	SendPropInt( SENDINFO( m_iTeamNum ), 6 ),
	SendPropInt( SENDINFO( m_iOwnerEntIdx ) ),
#endif
END_NETWORK_TABLE()

#ifndef CLIENT_DLL
BEGIN_NETWORK_TABLE( CEnvBeamTeam, DT_EnvBeamTeamPredictableId )
END_NETWORK_TABLE()

BEGIN_DATADESC( CEnvBeamTeam )
	DEFINE_FIELD( m_iTeamNum, FIELD_INTEGER ),
	DEFINE_FIELD( m_iOwnerEntIdx, FIELD_INTEGER ),
END_DATADESC()

CEnvBeamTeam *CEnvBeamTeam::BeamCreate( int iTeam, int iOwnerEntIdx, const char *pSpriteName, float width )
{
	CEnvBeamTeam *pBeam = CREATE_ENTITY( CEnvBeamTeam, "beamteam" );
	pBeam->BeamInit( pSpriteName, width );
	pBeam->ChangeTeam( iTeam );
	pBeam->m_iOwnerEntIdx = iOwnerEntIdx;

	return pBeam;
}

#endif // !CLIENT_DLL
