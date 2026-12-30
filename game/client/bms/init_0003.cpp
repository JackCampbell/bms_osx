//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: domination markers: a "dominated" sprite above players the local player dominates
//			and a "nemesis" sprite above players dominating the local player.
//
//=============================================================================//

#include "cbase.h"
#include "bms_player_markers.h"
#include "hud_bms_player.h"
#include "view.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/imesh.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CDominationMarker g_DominationMarker;

bool CDominationMarker::Init()
{
	if ( !m_pDominatedMaterial )
	{
		m_pDominatedMaterial = materials->FindMaterial( "sprites/particle_dominated", TEXTURE_GROUP_VGUI );
		m_pDominatedMaterial->IncrementReferenceCount();
	}

	if ( !m_pNemesisMaterial )
	{
		m_pNemesisMaterial = materials->FindMaterial( "sprites/particle_nemesis", TEXTURE_GROUP_VGUI );
		m_pNemesisMaterial->IncrementReferenceCount();
	}

	if ( IsErrorMaterial( m_pDominatedMaterial ) || IsErrorMaterial( m_pNemesisMaterial ) )
		return false;

	return true;
}

void CDominationMarker::Shutdown()
{
	if ( m_pDominatedMaterial )
	{
		m_pDominatedMaterial->DecrementReferenceCount();
	}
	if ( m_pNemesisMaterial )
	{
		m_pNemesisMaterial->DecrementReferenceCount();
	}
	m_pDominatedMaterial = NULL;
	m_pNemesisMaterial = NULL;
}

CDominationMarker *DominationMarker()
{
	return &g_DominationMarker;
}

CDominationMarker::CDominationMarker()
{
}

CDominationMarker::~CDominationMarker()
{
}

void CDominationMarker::Draw()
{
	if ( !m_pDominatedMaterial || !m_pNemesisMaterial )
		return;

	C_BlackMesaPlayer *pLocalPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( !pLocalPlayer )
		return;

	CMatRenderContextPtr pRenderContext( materials );

	for ( int i = 0; i < MAX_PLAYERS; i++ )
	{
		IClientNetworkable *pClient = cl_entitylist->GetClientEntity( i + 1 );
		if ( !pClient || pClient->IsDormant() )
			continue;

		C_BasePlayer *pPlayer = ToBasePlayer( static_cast< C_BaseEntity * >( pClient ) );
		if ( !pPlayer || pPlayer == pLocalPlayer )
			continue;

		if ( pPlayer->IsPlayerDead() )
			continue;

		IMaterial *pMaterial = NULL;
		// Dominating wins if both are true
		if ( pLocalPlayer->IsPlayerDominated( i + 1 ) )
			pMaterial = m_pDominatedMaterial;
		else if ( pLocalPlayer->IsPlayerDominatingMe( i + 1 ) )
			pMaterial = m_pNemesisMaterial;

		if ( !pMaterial )
			continue;

		Vector vOrigin = pPlayer->WorldSpaceCenter();
		vOrigin.z += 42.0f;								// units above the middle of the body

		Vector vUp( 0, 0, 1 );
		Vector vRight = CurrentViewRight();
		if ( fabs( vRight.z ) > 0.95 )
			continue;

		vRight.z = 0;
		VectorNormalize( vRight );

		float flSize = g_flHeadIconSize;

		pRenderContext->Bind( pMaterial );
		IMesh *pMesh = pRenderContext->GetDynamicMesh();
		CMeshBuilder meshBuilder;
		meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

		meshBuilder.Color3f( 1.0, 0.0, 0.0 );
		meshBuilder.TexCoord2f( 0, 0, 0 );
		meshBuilder.Position3fv( ( vOrigin + ( vRight * -flSize ) + ( vUp * flSize ) ).Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color3f( 1.0, 0.0, 0.0 );
		meshBuilder.TexCoord2f( 0, 1, 0 );
		meshBuilder.Position3fv( ( vOrigin + ( vRight * flSize ) + ( vUp * flSize ) ).Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color3f( 1.0, 0.0, 0.0 );
		meshBuilder.TexCoord2f( 0, 1, 1 );
		meshBuilder.Position3fv( ( vOrigin + ( vRight * flSize ) + ( vUp * -flSize ) ).Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color3f( 1.0, 0.0, 0.0 );
		meshBuilder.TexCoord2f( 0, 0, 1 );
		meshBuilder.Position3fv( ( vOrigin + ( vRight * -flSize ) + ( vUp * -flSize ) ).Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.End();
		pMesh->Draw();
	}
}

// Not called. The colour is set at each vertex above.
color32 GetDominationMarkerColor()
{
	color32 color = { 255, 0, 0, 255 };
	return color;
}
