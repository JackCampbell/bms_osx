//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the BotAI NextBot NPCs.
//
//=============================================================================//

#ifndef C_BOTAI_H
#define C_BOTAI_H
#ifdef _WIN32
#pragma once
#endif

#include "NextBot/C_NextBot.h"
#include "BotAIAnimationLayer.h"

extern int GetActivityFlags( Activity activity );

class C_BotAI : public C_NextBotCombatCharacter
{
public:
	DECLARE_CLASS( C_BotAI, C_NextBotCombatCharacter );
	DECLARE_CLIENTCLASS();

	C_BotAI();

	virtual void UnknownVirtual80( bool bArg );
	virtual CStudioHdr *OnNewModel();
	virtual float GetInterpolationAmount( int flags );
	virtual void UpdateClientSideAnimation();

	bool HasActivityFlag( int nFlag ) const
	{
		if ( m_iActivity == ACT_INVALID || m_iActivity == ACT_RESET )
			return false;
		return ( GetActivityFlags( (Activity)m_iActivity ) & nFlag ) != 0;
	}

	void UpdateMovementAnimation();
	void UpdateSequenceAnimation( bool bVisible );

	static void RecvProxy_SequenceStartTime( const CRecvProxyData *pData, void *pStruct, void *pOut );
	static void ResizeClientAnimatedOverlay( void *pStruct, int offsetToUtlVector, int len );

	int									m_iActivity;
	float								m_sequenceStartTime;
	bool								m_bSequenceChanged;
	float								m_flLastUnknown80Time;
	CUtlVector<CBotAIAnimationLayer>	m_clientAnimatedOverlay;
	int									m_iMoveYawPoseParam;
};

#endif // C_BOTAI_H
