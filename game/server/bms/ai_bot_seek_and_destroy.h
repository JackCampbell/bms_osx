//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Bot behavior: roam the map looking for threats.
//
//=============================================================================//

#ifndef AI_BOT_SEEK_AND_DESTROY_H
#define AI_BOT_SEEK_AND_DESTROY_H
#ifdef _WIN32
#pragma once
#endif

#include "BotAI.h"
#include "Path/NextBotPathFollow.h"

class CBlackMesaNavArea;

class CBotSeekAndDestroy : public Action< CBotAI >
{
public:
	CBotSeekAndDestroy( float duration = -1.0f );

	virtual ActionResult< CBotAI > OnStart( CBotAI *me, Action< CBotAI > *priorAction );
	virtual ActionResult< CBotAI > Update( CBotAI *me, float interval );
	virtual ActionResult< CBotAI > OnResume( CBotAI *me, Action< CBotAI > *interruptingAction );

	virtual EventDesiredResult< CBotAI > OnStuck( CBotAI *me );
	virtual EventDesiredResult< CBotAI > OnMoveToSuccess( CBotAI *me, const Path *path );
	virtual EventDesiredResult< CBotAI > OnMoveToFailure( CBotAI *me, const Path *path, MoveToFailureType reason );

	virtual const char *GetName( void ) const;

private:
	CBlackMesaNavArea *ChooseGoalArea( CBotAI *me );
	void RecomputeSeekPath( CBotAI *me );

	CBlackMesaNavArea *m_goalArea;
	PathFollower m_path;
	CountdownTimer m_repathTimer;
	CountdownTimer m_giveUpTimer;
};

#endif // AI_BOT_SEEK_AND_DESTROY_H
