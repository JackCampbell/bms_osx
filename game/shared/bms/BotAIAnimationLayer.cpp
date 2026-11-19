//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Animation layer of the BotAI bots, networked to the client
//
//=============================================================================//

#include "cbase.h"
#ifndef CLIENT_DLL
#include "BotAIAnimationLayer.h"
#include "BotAI.h"
#include "BaseAnimatingOverlay.h"
#include "Path/NextBotChasePath.h"
#endif
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"
#ifndef CLIENT_DLL
#define BOTAI_ANIMLAYER_NO_ORDER	6

BEGIN_SEND_TABLE_NOBASE( CBotAIAnimationLayer, DT_BotAIAnimationLayer )
	SendPropInt( SENDINFO( m_nSequence ), 12, SPROP_UNSIGNED ),
	SendPropFloat( SENDINFO( m_flStartTime ), 0, SPROP_NOSCALE ),
	SendPropInt( SENDINFO( m_nOrder ), 4, SPROP_UNSIGNED ),
	SendPropBool( SENDINFO( m_bLooping ) ),
END_SEND_TABLE()

CBotAIAnimationLayer::CBotAIAnimationLayer()
{
}

void CBotAIAnimationLayer::Bind( CBotAI *pOwner, int iLayer )
{
	m_pOwner = pOwner;
	m_iLayer = iLayer;
	Reset();
}

void CBotAIAnimationLayer::Reset()
{
	m_nSequence = 0;
	m_flStartTime = 0.0f;
	m_nOrder = BOTAI_ANIMLAYER_NO_ORDER;
	m_bLooping = false;
	m_flLastUpdate = 0.0f;
}

void CBotAIAnimationLayer::Update( CAnimationLayer *pLayer )
{
	if ( !( pLayer->m_fFlags & ANIM_LAYER_ACTIVE ) || pLayer->m_nOrder == CBaseAnimatingOverlay::MAX_OVERLAYS )
	{
		m_nOrder = BOTAI_ANIMLAYER_NO_ORDER;
		return;
	}

	if ( m_nSequence != pLayer->m_nSequence || m_bLooping != pLayer->m_bLooping || m_nOrder == CBaseAnimatingOverlay::MAX_OVERLAYS ||
		( !m_bLooping && pLayer->m_flCycle < m_flLastUpdate ) )
	{
		m_nSequence = pLayer->m_nSequence;
		m_nOrder = pLayer->m_nOrder;
		m_bLooping = pLayer->m_bLooping;
		m_flStartTime = gpGlobals->curtime;
	}

	m_flLastUpdate = pLayer->m_flCycle;
}
#endif // !CLIENT_DLL
