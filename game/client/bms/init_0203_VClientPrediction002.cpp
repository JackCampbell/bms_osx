//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa client prediction.
//
//=============================================================================//

#include "cbase.h"
#include "prediction.h"
#include "bms_movedata.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CBlackMesaMoveData g_BlackMesaMoveData;
CMoveData *g_pMoveData = &g_BlackMesaMoveData;

class CBlackMesaPrediction : public CPrediction
{
	DECLARE_CLASS( CBlackMesaPrediction, CPrediction );

public:
	virtual void	SetupMove( C_BasePlayer *player, CUserCmd *ucmd, IMoveHelper *pHelper, CMoveData *move );
	virtual void	FinishMove( C_BasePlayer *player, CUserCmd *ucmd, CMoveData *move );
};

// Expose interface to engine
static CBlackMesaPrediction g_Prediction;

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CBlackMesaPrediction, IPrediction, VCLIENT_PREDICTION_INTERFACE_VERSION, g_Prediction );

CPrediction *prediction = &g_Prediction;

void CBlackMesaPrediction::SetupMove( C_BasePlayer *player, CUserCmd *ucmd, IMoveHelper *pHelper, CMoveData *move )
{
	BaseClass::SetupMove( player, ucmd, pHelper, move );
}

void CBlackMesaPrediction::FinishMove( C_BasePlayer *player, CUserCmd *ucmd, CMoveData *move )
{
	BaseClass::FinishMove( player, ucmd, move );
}
