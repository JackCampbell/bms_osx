//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: The player's jump state (long jump module, mana, timers), sent to the client and saved.
//
//=============================================================================//

#include "cbase.h"
#include "bms_movedata.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL
BEGIN_SIMPLE_DATADESC( CBlackMesaJumpData )
	DEFINE_FIELD( m_flNextLongJump, FIELD_FLOAT ),
	DEFINE_FIELD( m_flLongJumpMana, FIELD_FLOAT ),
	DEFINE_FIELD( m_bHasJumpModule, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsPerformingLongJump, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bIsPerformingJumpPadBoost, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flLastLongJumpBreakTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_bCanAirBoost, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_bCanDoubleJump, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_flNextAirJump, FIELD_FLOAT ),
END_DATADESC()
#endif

#ifdef CLIENT_DLL
BEGIN_RECV_TABLE_NOBASE( CBlackMesaJumpData, DT_BlackMesaJumpData )
	RecvPropTime( RECVINFO( m_flNextLongJump ) ),
	RecvPropTime( RECVINFO( m_flLongJumpMana ) ),
	RecvPropBool( RECVINFO( m_bHasJumpModule ) ),
	RecvPropBool( RECVINFO( m_bIsPerformingLongJump ) ),
	RecvPropBool( RECVINFO( m_bIsPerformingJumpPadBoost ) ),
	RecvPropBool( RECVINFO( m_bCanAirBoost ) ),
	RecvPropBool( RECVINFO( m_bCanDoubleJump ) ),
	RecvPropTime( RECVINFO( m_flNextAirJump ) ),
END_RECV_TABLE()

BEGIN_PREDICTION_DATA_NO_BASE( CBlackMesaJumpData )
	DEFINE_PRED_FIELD( m_flNextLongJump, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flLongJumpMana, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bHasJumpModule, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bIsPerformingLongJump, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bIsPerformingJumpPadBoost, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bCanAirBoost, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_bCanDoubleJump, FIELD_BOOLEAN, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flNextAirJump, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
END_PREDICTION_DATA()
#else
BEGIN_SEND_TABLE_NOBASE( CBlackMesaJumpData, DT_BlackMesaJumpData )
	SendPropTime( SENDINFO( m_flNextLongJump ) ),
	SendPropTime( SENDINFO( m_flLongJumpMana ) ),
	SendPropBool( SENDINFO( m_bHasJumpModule ) ),
	SendPropBool( SENDINFO( m_bIsPerformingLongJump ) ),
	SendPropBool( SENDINFO( m_bIsPerformingJumpPadBoost ) ),
	SendPropBool( SENDINFO( m_bCanAirBoost ) ),
	SendPropBool( SENDINFO( m_bCanDoubleJump ) ),
	SendPropTime( SENDINFO( m_flNextAirJump ) ),
END_SEND_TABLE()
#endif

CBlackMesaMoveData::CBlackMesaMoveData()
{
	m_flJumpPressedTime = 0;
}

CBlackMesaMoveData::~CBlackMesaMoveData()
{
}

CBlackMesaJumpData::CBlackMesaJumpData()
{
	m_flLastLongJumpBreakTime = 0.0f;
	m_flNextLongJump = 0.0f;
	// Starts full. 100 is also the maximum (CBlackMesaGameMovement::ReduceTimers).
	m_flLongJumpMana = 100.0f;
	m_bHasJumpModule = false;
	m_bIsPerformingLongJump = false;
	m_bIsPerformingJumpPadBoost = false;
	m_bCanAirBoost = false;
	m_bCanDoubleJump = true;
	m_flNextAirJump = 0.0f;
}

// Nothing calls this. m_bIsPerformingJumpPadBoost is set by the Xen push pads.
bool CBlackMesaJumpData::JumpMotionBlur() const
{
	return m_bIsPerformingLongJump || m_bIsPerformingJumpPadBoost;
}
