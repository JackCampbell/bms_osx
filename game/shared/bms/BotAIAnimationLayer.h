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
#else
class CBotAI;
#endif

class CAnimationLayer;

class CBotAIAnimationLayer
{
public:
	DECLARE_CLASS_NOBASE( CBotAIAnimationLayer );
	DECLARE_EMBEDDED_NETWORKVAR();

	CBotAIAnimationLayer();

	void Bind( CBotAI *pOwner, int iLayer );
	void Update( CAnimationLayer *pLayer );
#ifdef CLIENT_DLL
	int DrawDebugInfo( CAnimationLayer *pLayer, int nLine );
#endif

private:
	CBotAI *m_pOwner;
#ifdef CLIENT_DLL
	float m_flLastUpdate;
	int m_iLayer;
#else
	int m_iLayer;
	float m_flLastUpdate;
#endif

	CNetworkVar( int, m_nSequence );
	CNetworkVar( float, m_flStartTime );
	CNetworkVar( int, m_nOrder );
	CNetworkVar( bool, m_bLooping );

#ifdef CLIENT_DLL
	int m_nLastSequence;
	float m_flLastStartTime;
	bool m_bLastLooping;
#endif
};

EXTERN_SEND_TABLE( DT_BotAIAnimationLayer );

#endif // BOTAIANIMATIONLAYER_H
