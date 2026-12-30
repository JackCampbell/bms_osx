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
#else
#include "c_BotAI.h"
#include "activitylist.h"
#include "animation.h"
#endif
#line 14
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
		if ( m_nOrder.Get() != pLayer->m_nOrder )
			m_nOrder = pLayer->m_nOrder;
#line 64
		m_bLooping = pLayer->m_bLooping;
		m_flStartTime = gpGlobals->curtime;
	}

	m_flLastUpdate = pLayer->m_flCycle;
}
#else
#define BOTAI_ANIMLAYER_NO_ORDER	6

extern ConVar cl_showanimstate;

void CBotAIAnimationLayer::RecvProxy_Sequence( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	CBotAIAnimationLayer *pLayer = (CBotAIAnimationLayer *)pStruct;
	if ( pData->m_Value.m_Int != pLayer->m_nSequence )
	{
		if ( pData->m_Value.m_Int == 0 )
		{
			C_AnimationLayer *pAnimLayer = pLayer->m_pOwner->GetAnimOverlay( pLayer->m_iLayer );
			if ( pLayer->m_nOrder < BOTAI_ANIMLAYER_NO_ORDER && pAnimLayer && pAnimLayer->m_flLayerFadeOuttime == 0.0f )
			{
				pAnimLayer->m_flLayerAnimtime = gpGlobals->curtime;
				pAnimLayer->m_flLayerFadeOuttime = 0.3f;
			}
			return;
		}

		RecvProxy_Int32ToInt32( pData, pStruct, pOut );
		pLayer->m_bChanged = true;
	}
}

void CBotAIAnimationLayer::RecvProxy_Order( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	CBotAIAnimationLayer *pLayer = (CBotAIAnimationLayer *)pStruct;
	if ( pLayer->m_nOrder == pData->m_Value.m_Int )
		return;

	if ( pData->m_Value.m_Int >= BOTAI_ANIMLAYER_NO_ORDER )
	{
		C_AnimationLayer *pAnimLayer = pLayer->m_pOwner->GetAnimOverlay( pLayer->m_iLayer );
		if ( pLayer->m_nOrder < BOTAI_ANIMLAYER_NO_ORDER )
		{
			if ( pAnimLayer && pAnimLayer->m_flLayerFadeOuttime == 0.0f )
			{
				pAnimLayer->m_flLayerAnimtime = gpGlobals->curtime;
				pAnimLayer->m_flLayerFadeOuttime = 0.5f;
			}
			return;
		}
		RecvProxy_Int32ToInt32( pData, pStruct, pOut );
		pLayer->m_bChanged = true;
		return;
	}

	RecvProxy_Int32ToInt32( pData, pStruct, pOut );
	pLayer->m_bChanged = true;
}

void CBotAIAnimationLayer::RecvProxy_StartTime( const CRecvProxyData *pData, void *pStruct, void *pOut )
{
	CBotAIAnimationLayer *pLayer = (CBotAIAnimationLayer *)pStruct;
	if ( pLayer->m_flNetworkStartTime == pData->m_Value.m_Float )
		return;

	pLayer->m_bChanged = true;
	if ( gpGlobals->curtime > pLayer->m_pOwner->m_flLastUnknown80Time + 1.0f )
	{
		pLayer->m_flStartTime = gpGlobals->curtime;
	}
	else
	{
		RecvProxy_FloatToFloat( pData, pStruct, pOut );
	}
	pLayer->m_flNetworkStartTime = pData->m_Value.m_Float;
}

BEGIN_RECV_TABLE_NOBASE( CBotAIAnimationLayer, DT_BotAIAnimationLayer )
	RecvPropInt( RECVINFO( m_nSequence ), 0, CBotAIAnimationLayer::RecvProxy_Sequence ),
	RecvPropFloat( RECVINFO( m_flStartTime ), 0, CBotAIAnimationLayer::RecvProxy_StartTime ),
	RecvPropInt( RECVINFO( m_nOrder ), 0, CBotAIAnimationLayer::RecvProxy_Order ),
	RecvPropBool( RECVINFO( m_bLooping ) ),
END_RECV_TABLE()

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
	m_iActivity = ACT_INVALID;
	m_flNetworkStartTime = 0.0f;
	m_bChanged = false;
}

int CBotAIAnimationLayer::DrawDebugInfo( C_AnimationLayer *pLayer, int nLine )
{
	if ( cl_showanimstate.GetInt() == m_pOwner->entindex() )
	{
#ifdef _MSC_VER
		float flFadeout = pLayer->GetFadeout( gpGlobals->curtime );
		double flWeight = (float)pLayer->m_flWeight;
		double flCycle = (float)pLayer->m_flCycle;
		engine->Con_NPrintf( nLine++, "%s(%d) / seq %d, cycle %f, weight %f, fadeout %f, order %d",
			ActivityList_NameForIndex( m_iActivity ), m_nSequence, (int)pLayer->m_nSequence,
			flCycle, flWeight, flFadeout, pLayer->m_nOrder );
#else
		engine->Con_NPrintf( nLine++, "%s(%d) / seq %d, cycle %f, weight %f, fadeout %f, order %d",
			ActivityList_NameForIndex( m_iActivity ), m_nSequence, (int)pLayer->m_nSequence,
			(float)pLayer->m_flCycle, (float)pLayer->m_flWeight, pLayer->GetFadeout( gpGlobals->curtime ), pLayer->m_nOrder );
#endif
	}

	return nLine;
}

void CBotAIAnimationLayer::Update( C_AnimationLayer *pLayer )
{
	CStudioHdr *pStudioHdr = m_pOwner->GetModelPtr();
	if ( m_nOrder >= BOTAI_ANIMLAYER_NO_ORDER || !pStudioHdr )
	{
		m_bChanged = false;
		pLayer->Reset();
		pLayer->SetOrder( C_BaseAnimatingOverlay::MAX_OVERLAYS );
		return;
	}

	if ( !m_bChanged )
	{
		if ( m_nSequence >= 0 && m_nSequence < pStudioHdr->GetNumSeq() )
		{
			float flElapsed = gpGlobals->curtime - m_flStartTime;
			float flCycle = m_pOwner->GetSequenceCycleRate( pStudioHdr, m_nSequence ) * flElapsed;
			if ( flCycle >= 1.0f )
			{
				if ( !m_bLooping )
				{
					m_bChanged = false;
					pLayer->Reset();
					pLayer->SetOrder( C_BaseAnimatingOverlay::MAX_OVERLAYS );
					m_nOrder = C_BaseAnimatingOverlay::MAX_OVERLAYS;
					return;
				}
				flCycle -= (int)flCycle;
			}

			pLayer->SetOrder( m_iLayer );
			pLayer->SetCycle( flCycle );

			float flWeight = pLayer->m_flLayerFadeOuttime > 0.0f ? pLayer->GetFadeout( gpGlobals->curtime ) : 1.0f;
			if ( flWeight <= 0.0f )
			{
				m_bChanged = false;
				pLayer->Reset();
				pLayer->SetOrder( C_BaseAnimatingOverlay::MAX_OVERLAYS );
				m_nOrder = C_BaseAnimatingOverlay::MAX_OVERLAYS;
				return;
			}

			mstudioseqdesc_t &seqdesc = pStudioHdr->pSeqdesc( m_nSequence );
			if ( !( seqdesc.flags & STUDIO_SNAP ) )
			{
				float flDuration = m_pOwner->SequenceDuration( pStudioHdr, m_nSequence );
				float flTime = flCycle * flDuration;
				if ( m_bLooping )
				{
					if ( gpGlobals->curtime - m_flStartTime > flDuration * 0.5f )
					{
						pLayer->SetWeight( flWeight );
						return;
					}
				}

				if ( flTime < seqdesc.fadeintime )
				{
					pLayer->SetWeight( ( 1.0f - ( seqdesc.fadeintime - flTime ) / seqdesc.fadeintime ) * flWeight );
				}
				else if ( flDuration - flTime < seqdesc.fadeouttime )
				{
					pLayer->SetWeight( ( 1.0f - ( seqdesc.fadeouttime - flDuration + flTime ) / seqdesc.fadeouttime ) * flWeight );
				}
				else
				{
					pLayer->SetWeight( flWeight );
				}
				return;
			}

			pLayer->SetWeight( flWeight );
			return;
		}

		m_bChanged = false;
		pLayer->Reset();
		pLayer->SetOrder( C_BaseAnimatingOverlay::MAX_OVERLAYS );
		return;
	}

	m_bChanged = false;
	m_iActivity = GetSequenceActivity( pStudioHdr, m_nSequence );
	pLayer->SetSequence( m_nSequence );
	pLayer->m_flPrevCycle = 0.0f;
	pLayer->SetWeight( 1.0f );
	pLayer->SetOrder( m_nOrder );
	pLayer->m_flPlaybackRate = 1.0f;
	pLayer->SetCycle( 0.0f );
	pLayer->m_flLayerAnimtime = 0.0f;
	pLayer->m_flLayerFadeOuttime = 0.0f;
}
#endif // !CLIENT_DLL
