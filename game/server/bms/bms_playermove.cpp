//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa player movement setup
//
//=============================================================================//

#include "cbase.h"
#include "player_command.h"
#include "igamemovement.h"
#include "bms_player.h"
#include "bms_movedata.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CBlackMesaPlayerMove : public CPlayerMove
{
	DECLARE_CLASS( CBlackMesaPlayerMove, CPlayerMove );

public:
	virtual void	StartCommand( CBasePlayer *player, CUserCmd *cmd );
	virtual void	SetupMove( CBasePlayer *player, CUserCmd *ucmd, IMoveHelper *pHelper, CMoveData *move );
	virtual void	FinishMove( CBasePlayer *player, CUserCmd *ucmd, CMoveData *move );
};

static CBlackMesaMoveData g_MoveData;
CMoveData *g_pMoveData = &g_MoveData;

static CBlackMesaPlayerMove g_PlayerMove;

CPlayerMove *PlayerMove()
{
	return &g_PlayerMove;
}

void CBlackMesaPlayerMove::StartCommand( CBasePlayer *player, CUserCmd *cmd )
{
	BaseClass::StartCommand( player, cmd );
}

void CBlackMesaPlayerMove::SetupMove( CBasePlayer *player, CUserCmd *ucmd, IMoveHelper *pHelper, CMoveData *move )
{
	static_cast< CBlackMesaMoveData * >( move )->m_bIsSprinting = static_cast< CBlackMesaPlayer * >( player )->IsSprinting();

	BaseClass::SetupMove( player, ucmd, pHelper, move );
}

void CBlackMesaPlayerMove::FinishMove( CBasePlayer *player, CUserCmd *ucmd, CMoveData *move )
{
	BaseClass::FinishMove( player, ucmd, move );
}

IPredictionSystem *IPredictionSystem::g_pPredictionSystems = NULL;
