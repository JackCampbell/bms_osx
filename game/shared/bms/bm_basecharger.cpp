//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the wall-mounted health and HEV chargers. Holds up to 100 points (key "charge", 0 to 100).
//			Each step gives half a point and steps are at least 0.051 s apart: about 8 points a second, 16 in
//			multiplayer. In single player an empty charger stays empty unless the map sends Fill.
//
//=============================================================================//

#include "cbase.h"
#include "bm_basecharger.h"

#ifndef CLIENT_DLL
#include "globalstate.h"
#include "gamerules.h"
#include "eventqueue.h"
#else
#include "gamerules.h"
#endif
#line 15

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

ConVar sk_charger_refill_delay( "sk_charger_refill_delay", "15", 0 );	// seconds from empty to refilled, multiplayer only; not in skill.cfg

BEGIN_DATADESC( CBaseCharger )
	DEFINE_FIELD( m_flCharge, FIELD_FLOAT ),
	DEFINE_FIELD( m_flInitialCharge, FIELD_FLOAT ),
	// skintype: 0 clean while the global "predisaster" is on, otherwise dirty; 1 clean; 2 dirty.
	// mprate: speed multiplier. Despite its name it only works in single player, multiplayer always uses 2 (Spawn).
	DEFINE_KEYFIELD( m_iModel, FIELD_INTEGER, "skintype" ),
	DEFINE_KEYFIELD( m_flChargeRate, FIELD_FLOAT, "mprate" ),
	DEFINE_OUTPUT( m_OnEmpty, "OnEmpty" ),
	DEFINE_OUTPUT( m_OnUse, "OnUse" ),
	DEFINE_OUTPUT( m_OnTurnOn, "OnTurnOn" ),
	DEFINE_OUTPUT( m_OnTurnOff, "OnTurnOff" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Disable", InputDisable ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Enable", InputEnable ),
	// Trap: values up to 1 are a fraction, above 1 a percentage. Fill 1 is completely full, Fill 2 is 2 percent.
	// It can only add: a value below the present charge changes nothing.
	DEFINE_INPUTFUNC( FIELD_FLOAT, "Fill", InputFill ),
	DEFINE_FIELD( m_flNextUse, FIELD_TIME ),
	DEFINE_FIELD( m_bOn, FIELD_BOOLEAN ),
	DEFINE_FIELD( m_iAdditonalObjectCaps, FIELD_INTEGER ),
	DEFINE_FUNCTION( StopCharging ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CBaseCharger, DT_BaseCharger )
	SendPropExclude( "DT_BaseAnimating", "m_flPoseParameter" ),
	SendPropExclude( "DT_BaseAnimating", "m_flPlaybackRate" ),
	SendPropExclude( "DT_BaseAnimating", "m_nSequence" ),
	SendPropExclude( "DT_BaseAnimating", "m_nNewSequenceParity" ),
	SendPropExclude( "DT_BaseAnimating", "m_nResetEventsParity" ),
	SendPropExclude( "DT_BaseAnimatingOverlay", "overlay_vars" ),
	SendPropExclude( "DT_ServerAnimationData", "m_flCycle" ),
	SendPropExclude( "DT_AnimTimeMustBeFirst", "m_flAnimTime" ),
	SendPropFloat( SENDINFO( m_flCharge ), 8, 0, 0.0f, 1.0f ),
	SendPropBool( SENDINFO( m_bOn ) ),
	SendPropInt( SENDINFO( m_iResetCounter ), 4 ),
	SendPropInt( SENDINFO( m_iAdditonalObjectCaps ) ),
	SendPropFloat( SENDINFO( m_flChargeRate ) ),
END_SEND_TABLE()

void CBaseCharger::StopCharging( void )
{
	if ( m_bCharging )
	{
		SetImpuseUse();
		DenySound();
		m_bCharging = false;
	}
}

bool CBaseCharger::KeyValue( const char *szKeyName, const char *szValue )
{
	if ( FStrEq( szKeyName, "charge" ) )
	{
		IncrementResetCounter();
		m_flCharge = clamp( (float)( atof( szValue ) * 0.01 ), 0.0f, 100.0f );
		return true;
	}

	return BaseClass::KeyValue( szKeyName, szValue );
}

void CBaseCharger::InputDisable( inputdata_t &inputdata )
{
	if ( m_bOn == true )
	{
		TurnOff();
	}
}

CBaseCharger::CBaseCharger()
{
	m_flCharge = 1.0f;
	m_bOn = false;
	m_iResetCounter = 0;
	m_iAdditonalObjectCaps = 0;
	m_flChargeRate = 1.0f;
	m_flNextUse = 0.0f;
	m_bCharging = false;
	m_flInitialCharge = 1.0f;

	UseClientSideAnimation();
}

bool CBaseCharger::UseCleanSkin( void ) const
{
#ifdef _MSC_VER
	if ( m_iModel <= 1 )
	{
		if ( m_iModel == 1 || GlobalEntity_GetState( "predisaster" ) == GLOBAL_ON )
			return true;
	}

	return false;
#else
	if ( m_iModel > 1 )
		return false;

	if ( m_iModel == 1 )
		return true;

	return GlobalEntity_GetState( "predisaster" ) == GLOBAL_ON;
#endif
}

bool CBaseCharger::HasCharge( void ) const
{
	return m_flCharge > 0.005f;							// 1 is full, so this is half a point
}

void CBaseCharger::ChargeDecrement( float flAmount )
{
	m_flCharge = clamp( m_flCharge - flAmount / 100.0f, 0.0f, 1.0f );
}

void CBaseCharger::StartCharging( void )
{
	if ( !m_bCharging )
	{
		SetContinousUse();
		ChargeSound();
		m_bCharging = true;
	}
}

void CBaseCharger::SetContinousUse( void )
{
	m_iAdditonalObjectCaps = FCAP_CONTINUOUS_USE | FCAP_USE_IN_RADIUS;
}

void CBaseCharger::SetImpuseUse( void )
{
	m_iAdditonalObjectCaps = FCAP_IMPULSE_USE | FCAP_USE_IN_RADIUS;
}

void CBaseCharger::TurnOff( void )
{
	m_bOn = false;
	m_nSkin = 1;
	m_OnTurnOff.FireOutput( this, this );
}

void CBaseCharger::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if ( m_flNextUse > gpGlobals->curtime )
		return;

	if ( !m_bOn || !HasCharge() || !ChargeEntity( pActivator ) )
	{
		SetImpuseUse();
		DenySound();
		// Refused (off, empty, or nothing to heal): wait a second before the next try.
		m_flNextUse = gpGlobals->curtime + 1.0f;
		return;
	}

	StartCharging();

	if ( HasCharge() )
	{
		m_OnUse.FireOutput( pActivator, this );
	}
	else
	{
		TurnOff();

		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		{
			variant_t value;
			// Refills to what the map gave it at the start, which may be less than full.
			value.SetFloat( m_flInitialCharge );
			g_EventQueue.CancelEventOn( this, "Fill" );
			g_EventQueue.AddEvent( this, "Fill", value, sk_charger_refill_delay.GetFloat(), this, this );
		}

		m_OnEmpty.FireOutput( pActivator, this );
	}

	SetThink( &CBaseCharger::StopCharging );
	SetNextThink( gpGlobals->curtime + 0.102f );
	m_flNextUse = gpGlobals->curtime + 0.051f;
}

void CBaseCharger::TurnOn( void )
{
	if ( !HasCharge() )
	{
		TurnOff();
		return;
	}

	m_bOn = true;
	m_OnTurnOn.FireOutput( this, this );
	m_nSkin = 0;
}

void CBaseCharger::Spawn( void )
{
	SelectModel();
	Precache();
	SetModel( STRING( GetModelName() ) );
	SetMoveType( MOVETYPE_NONE );
	SetSolid( SOLID_VPHYSICS );
	VPhysicsInitStatic();
	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );

	m_flNextUse = gpGlobals->curtime;
	IncrementResetCounter();
	SetImpuseUse();

	if ( !HasCharge() || HasSpawnFlags( 8 ) )			// 8: starts turned off
	{
		TurnOff();
	}
	else
	{
		TurnOn();
	}

	if ( g_pGameRules->IsMultiplayer() )
	{
		m_flChargeRate = 2.0f;
	}

	m_flInitialCharge = m_flCharge;
}

void CBaseCharger::InputFill( inputdata_t &inputdata )
{
	IncrementResetCounter();

	float flCur = m_flCharge;
	float flCharge = inputdata.value.Float();
	if ( flCharge > 1.0f )
	{
		flCharge *= 0.01f;
	}

	m_flCharge = MAX( 0.0f, clamp( flCur, flCharge, 1.0f ) );

	if ( !m_bOn && HasCharge() )
	{
		TurnOn();
	}
	else if ( m_bOn == true && !HasCharge() )
	{
		TurnOff();
	}
}

void CBaseCharger::InputEnable( inputdata_t &inputdata )
{
	if ( !m_bOn && HasCharge() )
	{
		TurnOn();
	}
}

void CBaseCharger::IncrementResetCounter( void )
{
	m_iResetCounter = ( m_iResetCounter + 1 ) % 8;
}

int CBaseCharger::ObjectCaps( void )
{
	return BaseClass::ObjectCaps() | m_iAdditonalObjectCaps;
}

void CBaseCharger::Precache( void )
{
	PrecacheModel( STRING( GetModelName() ) );

	BaseClass::Precache();
}

void CBaseCharger::Activate( void )
{
	BaseClass::Activate();

	IncrementResetCounter();
}

void CBaseCharger::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( m_flChargeRate == 0.0f )
	{
		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		{
			m_flChargeRate = 2.0f;
		}
		else
		{
			m_flChargeRate = 1.0f;
		}
	}
}

#else // !CLIENT_DLL

ConVar cl_charger_animspeed( "cl_charger_animspeed", "0.5", 0 );

#define CBaseCharger C_BaseCharger

BEGIN_DATADESC( CBaseCharger )
END_DATADESC()
#undef CBaseCharger

IMPLEMENT_CLIENTCLASS( C_BaseCharger, DT_BaseCharger, CBaseCharger )
BEGIN_RECV_TABLE( C_BaseCharger, DT_BaseCharger )
	RecvPropFloat( RECVINFO( m_flCharge ) ),
	RecvPropBool( RECVINFO( m_bOn ) ),
	RecvPropInt( RECVINFO( m_iResetCounter ) ),
	RecvPropInt( RECVINFO( m_iAdditonalObjectCaps ) ),
	RecvPropFloat( RECVINFO( m_flChargeRate ) ),
END_RECV_TABLE()

void C_BaseCharger::UpdateClientSideAnimation( void )
{
	CStudioHdr *pStudioHdr = GetModelPtr();
	if ( !pStudioHdr )
		return;

	float flCurTime = gpGlobals->curtime;
	float flDelta = flCurTime - m_flAnimTime;
	if ( flDelta <= 0.001f )
		return;

	if ( m_flAnimTime == 0.0f )
		flDelta = 0.0f;

	float flTargetCycle = GetCycleForCharge( m_flCharge );
	float flCycle = GetCycle();
	if ( flTargetCycle + 0.001f < GetEmptyChargeCycle() )
	{
		float flAnimSpeed = cl_charger_animspeed.GetFloat();
#ifdef _MSC_VER
		flCycle = Approach( flTargetCycle, GetCycle(), m_flChargeRate * flAnimSpeed * flDelta );
#else
		flCycle = Approach( flTargetCycle, GetCycle(), flDelta * m_flChargeRate * flAnimSpeed );
#endif
	}
	else
	{
		flCycle += GetSequenceCycleRate( pStudioHdr, GetSequence() ) * flDelta;
	}

	m_flAnimTime = flCurTime;
	SetCycle( flCycle );
	InvalidatePhysicsRecursive( ANIMATION_CHANGED );
}

C_BaseCharger::C_BaseCharger()
{
	m_flCharge = 1.0f;
	m_bOn = false;
	m_iResetCounter = 0;
	m_iAdditonalObjectCaps = 0;
	m_flChargeRate = 1.0f;
	m_iLastResetCounter = 0;
	UseClientSideAnimation();
}

float C_BaseCharger::GetCycleForCharge( float flCharge )
{
#ifdef _MSC_VER
	float flEmptyCycle = GetEmptyChargeCycle();
	float flFullCycle = GetFullChargeCycle();
	return RemapValClamped( flCharge, 0.0f, 1.0f, flEmptyCycle, flFullCycle );
#else
	float flFullCycle = GetFullChargeCycle();
	float flEmptyCycle = GetEmptyChargeCycle();
	return ( flFullCycle - flEmptyCycle ) * clamp( flCharge, 0.0f, 1.0f ) + flEmptyCycle;
#endif
}

int C_BaseCharger::ObjectCaps( void )
{
	return BaseClass::ObjectCaps() | m_iAdditonalObjectCaps;
}

void C_BaseCharger::PostDataUpdate( DataUpdateType_t updateType )
{
	BaseClass::PostDataUpdate( updateType );

	if ( updateType == DATA_UPDATE_CREATED || m_iResetCounter != m_iLastResetCounter )
	{
		m_iLastResetCounter = m_iResetCounter;
		SetCycle( GetCycleForCharge( m_flCharge ) );
		InvalidatePhysicsRecursive( ANIMATION_CHANGED );
	}
}

void C_BaseCharger::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( m_flChargeRate == 0.0f )
	{
		if ( g_pGameRules && g_pGameRules->IsMultiplayer() )
		{
			m_flChargeRate = 2.0f;
		}
		else
		{
			m_flChargeRate = 1.0f;
		}
	}
}

#endif // !CLIENT_DLL
