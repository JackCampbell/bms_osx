//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Decides which players can hear each other over voice chat.
//
//=============================================================================//

#include "cbase.h"
#include "voice_gamemgr.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sv_deadtalk( "sv_deadtalk", "0", 0 );

class CVoiceGameMgrHelper : public IVoiceGameMgrHelper
{
public:
	virtual bool CanPlayerHearPlayer( CBasePlayer *pListener, CBasePlayer *pTalker, bool &bProximity )
	{
		return pListener->InSameTeam( pTalker );
	}
};

CVoiceGameMgrHelper g_VoiceGameMgrHelper;
IVoiceGameMgrHelper *g_pVoiceGameMgrHelper = &g_VoiceGameMgrHelper;
