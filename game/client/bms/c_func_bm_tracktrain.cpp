//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa track train: networks speed and spawnflags.
//
//=============================================================================//

#include "cbase.h"
#include "c_func_bm_tracktrain.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS_DT( C_BMS_FuncTrackTrain, DT_BMS_FuncTrackTrain, CBMS_FuncTrackTrain )
	RecvPropFloat( RECVINFO( m_flDesiredSpeed ) ),
	RecvPropFloat( RECVINFO( m_flSpeed ) ),
	RecvPropFloat( RECVINFO( m_maxSpeed ) ),
	RecvPropInt( RECVINFO( m_spawnflags ) ),
END_RECV_TABLE()
