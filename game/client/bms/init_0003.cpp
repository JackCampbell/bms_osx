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

color32 GetDominationMarkerColor()
{
	color32 color = { 255, 0, 0, 255 };
	return color;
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
		IClientEntity *pClientEntity = cl_entitylist->GetClientEntity( i + 1 );
		if ( !pClientEntity || pClientEntity->IsDormant() )
			continue;

		C_BaseEntity *pEntity = static_cast< C_BaseEntity * >( pClientEntity );
		if ( !pEntity->IsPlayer() || pEntity == pLocalPlayer )
			continue;

		C_BasePlayer *pPlayer = static_cast< C_BasePlayer * >( pEntity );
		if ( pPlayer->IsPlayerDead() )
			continue;

		IMaterial *pMaterial = NULL;
		if ( pLocalPlayer->IsPlayerDominated( i + 1 ) )
			pMaterial = m_pDominatedMaterial;
		else if ( pLocalPlayer->IsPlayerDominatingMe( i + 1 ) )
			pMaterial = m_pNemesisMaterial;

		if ( !pMaterial )
			continue;

		Vector vecOrigin = pPlayer->WorldSpaceCenter();
		const Vector &vecViewRight = CurrentViewRight();
		if ( fabs( vecViewRight.z ) > 0.95 )
			continue;

		Vector vecRight( vecViewRight.x, vecViewRight.y, 0.0f );
		VectorNormalize( vecRight );

		color32 color = GetDominationMarkerColor();
		float flSize = g_flHeadIconSize;
		Vector vecUp( 0.0f, 0.0f, 1.0f );

		pRenderContext->Bind( pMaterial );
		IMesh *pMesh = pRenderContext->GetDynamicMesh();

		CMeshBuilder meshBuilder;
		Vector vecPoint;
		meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );
		vecOrigin.z += 42.0f;

		meshBuilder.Color4ub( color.r, color.g, color.b, color.a );
		meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
		VectorMA( vecOrigin, flSize, vecUp, vecPoint );
		VectorMA( vecPoint, -flSize, vecRight, vecPoint );
		meshBuilder.Position3fv( vecPoint.Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color4ub( color.r, color.g, color.b, color.a );
		meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
		VectorMA( vecOrigin, flSize, vecUp, vecPoint );
		VectorMA( vecPoint, flSize, vecRight, vecPoint );
		meshBuilder.Position3fv( vecPoint.Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color4ub( color.r, color.g, color.b, color.a );
		meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
		VectorMA( vecOrigin, -flSize, vecUp, vecPoint );
		VectorMA( vecPoint, flSize, vecRight, vecPoint );
		meshBuilder.Position3fv( vecPoint.Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color4ub( color.r, color.g, color.b, color.a );
		meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
		VectorMA( vecOrigin, -flSize, vecUp, vecPoint );
		VectorMA( vecPoint, -flSize, vecRight, vecPoint );
		meshBuilder.Position3fv( vecPoint.Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.End();
		pMesh->Draw();
	}
}
