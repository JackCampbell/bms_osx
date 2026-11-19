//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the female assassin (cloak fade).
//
//=============================================================================//

#ifndef C_NPC_HUMAN_ASSASSIN_H
#define C_NPC_HUMAN_ASSASSIN_H
#ifdef _WIN32
#pragma once
#endif

#include "c_ai_basenpc.h"
#include "fx_interpvalue.h"

class C_NPC_Human_Assassin : public C_AI_BaseNPC
{
public:
	DECLARE_CLASS( C_NPC_Human_Assassin, C_AI_BaseNPC );
	DECLARE_CLIENTCLASS();

	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual void	ReceiveMessage( int classID, bf_read &msg );

	float			GetCloakBlend( void );

private:
	float				m_flCloakTime;
	CInterpolatedValue	m_CloakBlend;
};

#endif // C_NPC_HUMAN_ASSASSIN_H
