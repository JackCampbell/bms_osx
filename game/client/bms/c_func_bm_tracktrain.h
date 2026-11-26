//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa track train: networks speed and spawnflags.
//
//=============================================================================//

#ifndef C_FUNC_BM_TRACKTRAIN_H
#define C_FUNC_BM_TRACKTRAIN_H
#ifdef _WIN32
#pragma once
#endif

#include "c_func_tracktrain.h"

class C_BMS_FuncTrackTrain : public C_FuncTrackTrain
{
public:
	DECLARE_CLASS( C_BMS_FuncTrackTrain, C_FuncTrackTrain );
	DECLARE_CLIENTCLASS();

	virtual bool HasSpawnFlags( int nFlags ) { return ( m_spawnflags & nFlags ) != 0; }

	float GetSpeed() const { return m_flSpeed; }
	float GetMaxSpeed() const { return m_maxSpeed; }

#ifdef PLATFORM_64BITS
public:		// read by the tram control screen
#else
private:
#endif
	float	m_flSpeed;
	float	m_maxSpeed;
	float	m_flDesiredSpeed;
	int		m_spawnflags;
};

#endif // C_FUNC_BM_TRACKTRAIN_H
