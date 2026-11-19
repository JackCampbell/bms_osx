//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: team markers: an arrow in the local player's team colour above every living
//			teammate.
//
//=============================================================================//

#include "cbase.h"
#include "bms_player_markers.h"
#include "hud_bms_player.h"
#include "gamerules.h"
#include "view.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imesh.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CTeamMarker g_TeamMarker;

ConVar bm_team_markers_enable( "bm_team_markers_enable", "1", FCVAR_ARCHIVE );

void CTeamMarker::Shutdown()
{
	if ( m_pMaterial )
	{
		m_pMaterial->DecrementReferenceCount();
	}
	m_pMaterial = NULL;
}

bool CTeamMarker::Init()
{
	if ( !m_pMaterial )
	{
		m_pMaterial = materials->FindMaterial( "sprites/arrow", TEXTURE_GROUP_VGUI );
	}

	if ( IsErrorMaterial( m_pMaterial ) )
		return false;

	m_pMaterial->IncrementReferenceCount();
	return true;
}

CTeamMarker *TeamMarker()
{
	return &g_TeamMarker;
}

CTeamMarker::CTeamMarker()
{
}

void CTeamMarker::Draw()
{
	if ( !bm_team_markers_enable.GetBool() )
		return;

	if ( g_pGameRules && !( g_pGameRules->IsTeamplay() && g_pGameRules->ShouldDrawHeadLabels() ) )
		return;

	if ( !m_pMaterial )
		return;

	C_BlackMesaPlayer *pLocalPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( !pLocalPlayer )
		return;

	CMatRenderContextPtr pRenderContext( materials );

	int iTeam = pLocalPlayer->GetTeamNumber();
	Color clrTeam;
	if ( !pLocalPlayer->GetTeamColor( clrTeam ) )
		return;

	for ( int i = 0; i < MAX_PLAYERS; i++ )
	{
		IClientNetworkable *pNetworkable = cl_entitylist->GetClientEntity( i + 1 );
		if ( !pNetworkable || pNetworkable->IsDormant() )
			continue;

		C_BasePlayer *pPlayer = dynamic_cast< C_BasePlayer * >( pNetworkable );
		if ( !pPlayer || pPlayer == pLocalPlayer )
			continue;

		if ( pPlayer->IsPlayerDead() || pPlayer->GetTeamNumber() != iTeam )
			continue;

		color32 color = { (byte)clrTeam.r(), (byte)clrTeam.g(), (byte)clrTeam.b(), 255 };

		Vector vecOrigin = pPlayer->WorldSpaceCenter();
		const Vector &vecViewRight = CurrentViewRight();
		if ( fabs( vecViewRight.z ) > 0.95 )
			continue;

		Vector vecRight( vecViewRight.x, vecViewRight.y, 0.0f );
		VectorNormalize( vecRight );

		float flSize = g_flPlayerMarkerSize;
		Vector vecUp( 0.0f, 0.0f, 1.0f );

		pRenderContext->Bind( m_pMaterial );
		IMesh *pMesh = pRenderContext->GetDynamicMesh();

		CMeshBuilder meshBuilder;
		Vector vecPoint;
		meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );
		vecOrigin.z += 42.0f;

		meshBuilder.Color4f( color.r / 255.0, color.g / 255.0, color.b / 255.0, color.a / 255.0 );
		meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
		VectorMA( vecOrigin, flSize, vecUp, vecPoint );
		VectorMA( vecPoint, -flSize, vecRight, vecPoint );
		meshBuilder.Position3fv( vecPoint.Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color4f( color.r / 255.0, color.g / 255.0, color.b / 255.0, color.a / 255.0 );
		meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
		VectorMA( vecOrigin, flSize, vecUp, vecPoint );
		VectorMA( vecPoint, flSize, vecRight, vecPoint );
		meshBuilder.Position3fv( vecPoint.Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color4f( color.r / 255.0, color.g / 255.0, color.b / 255.0, color.a / 255.0 );
		meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
		VectorMA( vecOrigin, -flSize, vecUp, vecPoint );
		VectorMA( vecPoint, flSize, vecRight, vecPoint );
		meshBuilder.Position3fv( vecPoint.Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color4f( color.r / 255.0, color.g / 255.0, color.b / 255.0, color.a / 255.0 );
		meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
		VectorMA( vecOrigin, -flSize, vecUp, vecPoint );
		VectorMA( vecPoint, -flSize, vecRight, vecPoint );
		meshBuilder.Position3fv( vecPoint.Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.End();
		pMesh->Draw();
	}
}
