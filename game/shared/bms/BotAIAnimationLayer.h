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

private:
	CBotAI *m_pOwner;
	int m_iLayer;
	float m_flLastUpdate;

	CNetworkVar( int, m_nSequence );
	CNetworkVar( float, m_flStartTime );
	CNetworkVar( int, m_nOrder );
	CNetworkVar( bool, m_bLooping );
};

EXTERN_SEND_TABLE( DT_BotAIAnimationLayer );

#endif // BOTAIANIMATIONLAYER_H
