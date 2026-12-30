//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Animation layer of the BotAI bots, networked to the client
//
//=============================================================================//

#ifndef BOTAIANIMATIONLAYER_H
#define BOTAIANIMATIONLAYER_H
#ifdef _WIN32
#pragma once
#endif

#include "networkvar.h"

#ifdef CLIENT_DLL
class C_BotAI;
#define CBotAI C_BotAI
#define CBotAIAnimationLayer C_BotAIAnimationLayer
#else
class CBotAI;
#endif

class CAnimationLayer;

// Instead of the cycle of a gesture only its sequence and start time are sent, and the client plays it by itself.
// Up to 6 layers per bot.
class CBotAIAnimationLayer
{
public:
	DECLARE_CLASS_NOBASE( CBotAIAnimationLayer );
	DECLARE_EMBEDDED_NETWORKVAR();

	CBotAIAnimationLayer();

	void Bind( CBotAI *pOwner, int iLayer );
#ifdef GAME_DLL
	void Reset();
#endif
	void Update( CAnimationLayer *pLayer );
#ifdef CLIENT_DLL
	void Reset();
	int DrawDebugInfo( CAnimationLayer *pLayer, int nLine );

	static void RecvProxy_Sequence( const CRecvProxyData *pData, void *pStruct, void *pOut );
	static void RecvProxy_Order( const CRecvProxyData *pData, void *pStruct, void *pOut );
	static void RecvProxy_StartTime( const CRecvProxyData *pData, void *pStruct, void *pOut );
#endif

private:
	CBotAI *m_pOwner;
	float m_flLastUpdate;
	int m_iLayer;

	CNetworkVar( int, m_nSequence );
	CNetworkVar( float, m_flStartTime );
	CNetworkVar( int, m_nOrder );
	CNetworkVar( bool, m_bLooping );

#ifdef CLIENT_DLL
	int m_iActivity;
	float m_flNetworkStartTime;
	bool m_bChanged;
#endif
};

#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_BotAIAnimationLayer );
#else
EXTERN_SEND_TABLE( DT_BotAIAnimationLayer );
#endif

#endif // BOTAIANIMATIONLAYER_H
