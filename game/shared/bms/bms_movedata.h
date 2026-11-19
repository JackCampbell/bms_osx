//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa movement data (move data and networked jump state).
//
//=============================================================================//

#ifndef BMS_MOVEDATA_H
#define BMS_MOVEDATA_H
#ifdef _WIN32
#pragma once
#endif

#include "hl_movedata.h"

class CBlackMesaMoveData : public CHLMoveData
{
public:
	CBlackMesaMoveData();
	~CBlackMesaMoveData();
};

//-----------------------------------------------------------------------------
// Purpose: Long jump / air jump state, networked to the owning player.
//-----------------------------------------------------------------------------
class CBlackMesaJumpData
{
public:
	DECLARE_CLASS_NOBASE( CBlackMesaJumpData );
#ifdef CLIENT_DLL
	DECLARE_PREDICTABLE();
#endif
	DECLARE_EMBEDDED_NETWORKVAR();
	DECLARE_SIMPLE_DATADESC();

	CBlackMesaJumpData();

	bool JumpMotionBlur() const;

	CNetworkVar( bool, m_bCanAirBoost );
	CNetworkVar( bool, m_bCanDoubleJump );
	CNetworkVar( bool, m_bHasJumpModule );
	CNetworkVar( float, m_flNextAirJump );
	CNetworkVar( float, m_flNextLongJump );
	CNetworkVar( float, m_flLongJumpMana );
	CNetworkVar( bool, m_bIsPerformingLongJump );
	CNetworkVar( bool, m_bIsPerformingJumpPadBoost );
	float m_flLastLongJumpBreakTime;
};

#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_BlackMesaJumpData );
#else
EXTERN_SEND_TABLE( DT_BlackMesaJumpData );
#endif

#endif // BMS_MOVEDATA_H
