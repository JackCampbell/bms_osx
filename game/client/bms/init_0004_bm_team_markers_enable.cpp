//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: team markers: an arrow in the local player's team colour above every living
//			teammate the client knows about. Team games only.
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

CTeamMarker::~CTeamMarker()
{
}

static float g_flHeadOffset = 42.0f;					// units above the middle of the body

void CTeamMarker::Draw()
{
	if ( !bm_team_markers_enable.GetBool() )
		return;

	// mp_show_voice_icons 0 hides the arrows too, through ShouldDrawHeadLabels()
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

		if ( pPlayer->IsPlayerDead() )
			continue;

		if ( pPlayer->GetTeamNumber() == iTeam )
		{
			float r = clrTeam.r() / 255.0;
			float g = clrTeam.g() / 255.0;
			float b = clrTeam.b() / 255.0;

			Vector vOrigin = pPlayer->WorldSpaceCenter();
			vOrigin.z += g_flHeadOffset;

			Vector vUp( 0, 0, 1 );
			Vector vRight = CurrentViewRight();
			if ( fabs( vRight.z ) > 0.95 )
				continue;

			vRight.z = 0;
			VectorNormalize( vRight );

			float flSize = g_flHeadIconSize;

			pRenderContext->Bind( m_pMaterial );
			IMesh *pMesh = pRenderContext->GetDynamicMesh();
			CMeshBuilder meshBuilder;
			meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

			meshBuilder.Color3f( r, g, b );
			meshBuilder.TexCoord2f( 0, 0, 0 );
			meshBuilder.Position3fv( ( vOrigin + ( vRight * -flSize ) + ( vUp * flSize ) ).Base() );
			meshBuilder.AdvanceVertex();

			meshBuilder.Color3f( r, g, b );
			meshBuilder.TexCoord2f( 0, 1, 0 );
			meshBuilder.Position3fv( ( vOrigin + ( vRight * flSize ) + ( vUp * flSize ) ).Base() );
			meshBuilder.AdvanceVertex();

			meshBuilder.Color3f( r, g, b );
			meshBuilder.TexCoord2f( 0, 1, 1 );
			meshBuilder.Position3fv( ( vOrigin + ( vRight * flSize ) + ( vUp * -flSize ) ).Base() );
			meshBuilder.AdvanceVertex();

			meshBuilder.Color3f( r, g, b );
			meshBuilder.TexCoord2f( 0, 0, 1 );
			meshBuilder.Position3fv( ( vOrigin + ( vRight * -flSize ) + ( vUp * -flSize ) ).Base() );
			meshBuilder.AdvanceVertex();

			meshBuilder.End();
			pMesh->Draw();
		}
	}
}
