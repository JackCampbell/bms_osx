//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The Nihilanth.
//
//=============================================================================//

#ifndef NPC_NIHILANTH_H
#define NPC_NIHILANTH_H
#ifdef _WIN32
#pragma once
#endif

#include "ai_basenpc.h"

class CNPC_NihilanthPylon;

// Retail: CAI_BaseFlyer, CEntityWithNihiShield, IMotionEvent, IPsychokinesisEventListener.
// Only the interface the other Nihilanth TUs call is declared until npc_nihilanth.cpp is written.
class CNPC_Nihilanth : public CAI_BaseNPC
{
	DECLARE_CLASS( CNPC_Nihilanth, CAI_BaseNPC );

public:
	void	RegisterPylon( CNPC_NihilanthPylon *pPylon );
	void	UnRegisterPylon( CNPC_NihilanthPylon *pPylon );
};

#endif // NPC_NIHILANTH_H
