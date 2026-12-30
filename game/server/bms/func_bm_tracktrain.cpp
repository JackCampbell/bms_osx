//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: func_tracktrain as used in Black Mesa: networked speeds, tram screen controls and
//			emergency stop
//
//=============================================================================//

#include "cbase.h"
#ifdef BMS_WIN32_SERVER
#include <algorithm>
#endif
#include "trains.h"
#include "func_bm_tracktrain.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

void CBMS_FuncTrackTrain::InputSetVelocityType( inputdata_t &inputdata )
{
	m_eVelocityType = (TrainVelocityType_t)inputdata.value.Int();
}

BEGIN_DATADESC( CBMS_FuncTrackTrain )
	DEFINE_FIELD( m_hTramScreenListener, FIELD_EHANDLE ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SetEmergencyStop", InputEmergencyStop ),
	DEFINE_INPUTFUNC( FIELD_VOID, "EnableControls", InputEnableControls ),
	DEFINE_INPUTFUNC( FIELD_VOID, "DisableControls", InputDisableControls ),
	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetVelocityType", InputSetVelocityType ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CBMS_FuncTrackTrain, DT_BMS_FuncTrackTrain )
	SendPropFloat( SENDINFO( m_flDesiredSpeed ) ),
	SendPropFloat( SENDINFO( m_flSpeed ) ),
	SendPropFloat( SENDINFO( m_maxSpeed ) ),
	SendPropInt( SENDINFO( m_spawnflags ), 8, SPROP_UNSIGNED ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( func_tracktrain, CBMS_FuncTrackTrain );

//-----------------------------------------------------------------------------
// Purpose: Accelerate towards the desired speed. Only for "velocitytype" 1 with the controls enabled,
//			which prop_trains.cpp sets up; other trains use the normal func_tracktrain code.
//-----------------------------------------------------------------------------
void CBMS_FuncTrackTrain::UpdateTrainVelocity( CPathTrack *pnext, CPathTrack *pNextNext, const Vector &nextPos, float flInterval )
{
#ifdef BMS_WIN32_SERVER
	if ( !( m_spawnflags & SF_TRACKTRAIN_NOCONTROL ) && GetTrainVelocityType() == TrainVelocity_LinearBlend )
#else
	if ( !HasSpawnFlags( SF_TRACKTRAIN_NOCONTROL ) && GetTrainVelocityType() == TrainVelocity_LinearBlend )
#endif
	if ( m_bAccelToSpeed )
	{
		float flPrevSpeed = m_flSpeed;
		float flNextSpeed = m_flDesiredSpeed;

		if ( m_flSpeed != m_flDesiredSpeed )
		{
			float flSpeedChangeTime;
			if ( fabs( flNextSpeed ) > fabs( flPrevSpeed ) )
			{
				flSpeedChangeTime = m_flAccelSpeed;
			}
			// Half the smaller of ManualAccelSpeed and ManualDecelSpeed: an "emergency" stop is gentler than a normal one.
			else if ( m_bEmergencyStop )
			{
#ifdef BMS_WIN32_SERVER
				flSpeedChangeTime = std::min( m_flAccelSpeed, m_flDecelSpeed ) * 0.5f;
#else
				flSpeedChangeTime = Min( m_flDecelSpeed, m_flAccelSpeed ) * 0.5f;
#endif
			}
			else
			{
				flSpeedChangeTime = m_flDecelSpeed;
			}

#ifdef BMS_WIN32_SERVER
			m_flSpeed = UTIL_Approach( m_flDesiredSpeed, m_flSpeed, flSpeedChangeTime * gpGlobals->frametime );
			const float &flSpeed = m_flSpeed.Get();
#else
			float flSpeed = Approach( flNextSpeed, flPrevSpeed, flSpeedChangeTime * gpGlobals->frametime );
			m_flSpeed = flSpeed;
#endif

			if ( m_bEmergencyStop && fabs( flSpeed ) <= 0.01f )
			{
				m_bEmergencyStop = false;
			}

			Vector velDesired = nextPos - GetLocalOrigin();
			VectorNormalize( velDesired );
			velDesired *= fabs( flSpeed );
			SetLocalVelocity( velDesired );
			return;
		}
	}

	BaseClass::UpdateTrainVelocity( pnext, pNextNext, nextPos, flInterval );
}

void CBMS_FuncTrackTrain::InputEmergencyStop( inputdata_t &inputdata )
{
	SetDirForward( true );
	SetSpeed( 0, true );
	m_bEmergencyStop = true;
}

bool CBMS_FuncTrackTrain::OnControls( CBaseEntity *pControls )
{
#ifdef _MSC_VER
	// This form matches retail on Windows; the form below is the Linux one (both match on Linux, only this one on
	// Windows).
	if ( m_spawnflags & SF_TRACKTRAIN_NOCONTROL )
		return false;

	if ( GetTramScreenListener() && GetTramScreenListener()->OnTramControls( pControls ) )
		return true;

	return BaseClass::OnControls( pControls );
#else
	if ( !HasSpawnFlags( SF_TRACKTRAIN_NOCONTROL ) )
	{
		CTramScreenListener *pListener = dynamic_cast<CTramScreenListener *>( m_hTramScreenListener.Get() );
		if ( !pListener || !pListener->OnTramControls( pControls ) )
			return BaseClass::OnControls( pControls );
		return true;
	}

	return false;
#endif
}

void CBMS_FuncTrackTrain::InputEnableControls( inputdata_t &inputdata )
{
	RemoveSpawnFlags( SF_TRACKTRAIN_NOCONTROL );

	if ( dynamic_cast<CTramScreenListener *>( m_hTramScreenListener.Get() ) )
	{
		dynamic_cast<CTramScreenListener *>( m_hTramScreenListener.Get() )->OnControlChangeState( true );
	}
}

void CBMS_FuncTrackTrain::InputDisableControls( inputdata_t &inputdata )
{
	AddSpawnFlags( SF_TRACKTRAIN_NOCONTROL );

	if ( dynamic_cast<CTramScreenListener *>( m_hTramScreenListener.Get() ) )
	{
		dynamic_cast<CTramScreenListener *>( m_hTramScreenListener.Get() )->OnControlChangeState( false );
	}
}

CBMS_FuncTrackTrain::CBMS_FuncTrackTrain()
{
}
