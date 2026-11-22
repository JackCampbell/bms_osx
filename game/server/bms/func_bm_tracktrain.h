//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa track train and the tram screen interface it drives
//
//=============================================================================//

#ifndef FUNC_BM_TRACKTRAIN_H
#define FUNC_BM_TRACKTRAIN_H
#ifdef _WIN32
#pragma once
#endif

#include "trains.h"

//-----------------------------------------------------------------------------
// Implemented by entities (env_tram_screen) that take over a train's controls
//-----------------------------------------------------------------------------
class CTramScreenListener
{
public:
	virtual void OnControlChangeState( bool bEnabled ) = 0;
	virtual bool OnTramControls( CBaseEntity *pControls ) = 0;
};

class CBMS_FuncTrackTrain : public CFuncTrackTrain
{
public:
	DECLARE_CLASS( CBMS_FuncTrackTrain, CFuncTrackTrain );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CBMS_FuncTrackTrain();

	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_flSpeed );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_maxSpeed );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_flDesiredSpeed );

	virtual void UpdateTrainVelocity( CPathTrack *pnext, CPathTrack *pNextNext, const Vector &nextPos, float flInterval );
	virtual bool OnControls( CBaseEntity *pControls );

	void InputEmergencyStop( inputdata_t &inputdata );
	void InputEnableControls( inputdata_t &inputdata );
	void InputDisableControls( inputdata_t &inputdata );
	void InputSetVelocityType( inputdata_t &inputdata );

	CTramScreenListener *GetTramScreenListener() { return dynamic_cast<CTramScreenListener *>( m_hTramScreenListener.Get() ); }

	EHANDLE	m_hTramScreenListener;

private:
	bool	m_bEmergencyStop;
};

#endif // FUNC_BM_TRACKTRAIN_H
