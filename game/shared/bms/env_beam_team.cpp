//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Beam that everyone but its owner sees in the team's color in team games. Used by the tripmine.
//
//=============================================================================//

#include "cbase.h"
#include "env_beam_team.h"
#ifdef CLIENT_DLL
#include "bm_mp_teamplay_gamerules.h"
#include "c_bms_player.h"
#endif
#line 12

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_NETWORKCLASS_ALIASED( EnvBeamTeam, DT_EnvBeamTeam )

LINK_ENTITY_TO_CLASS( beamteam, CEnvBeamTeam );

BEGIN_NETWORK_TABLE( CEnvBeamTeam, DT_EnvBeamTeam )
#ifdef CLIENT_DLL
	RecvPropInt( RECVINFO( m_iTeamNum ) ),
	RecvPropInt( RECVINFO( m_iOwnerEntIdx ) ),
#endif
#ifndef CLIENT_DLL
	SendPropInt( SENDINFO( m_iTeamNum ), 6 ),
	SendPropInt( SENDINFO( m_iOwnerEntIdx ) ),
#endif
END_NETWORK_TABLE()

#ifdef CLIENT_DLL
BEGIN_PREDICTION_DATA( CEnvBeamTeam )
	DEFINE_PRED_FIELD( m_iTeamNum, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()
#endif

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

#ifdef CLIENT_DLL
int C_EnvBeamTeam::DrawModel( int flags )
{
	color32 clrOld = GetRenderColor();
	color32 clrDraw = clrOld;

	if ( g_pGameRules->IsMultiplayer() && g_pGameRules->IsTeamplay() && BlackMesaMPTeamplayGameRules() )
	{
		Color clrTeam( clrOld.r, clrOld.g, clrOld.b, clrOld.a );

		C_BlackMesaPlayer *pLocalPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		if ( pLocalPlayer && m_iOwnerEntIdx != pLocalPlayer->entindex() )
			BlackMesaMPTeamplayGameRules()->GetTeamColor( GetTeamNumber(), clrTeam );

		clrDraw.r = clrTeam.r();
		clrDraw.g = clrTeam.g();
		clrDraw.b = clrTeam.b();
		clrDraw.a = GetRenderColor().a;
	}

	SetRenderColor( clrDraw.r, clrDraw.g, clrDraw.b, clrDraw.a );
	int ret = BaseClass::DrawModel( flags );
	SetRenderColor( clrOld.r, clrOld.g, clrOld.b, clrOld.a );

	return ret;
}
#endif
