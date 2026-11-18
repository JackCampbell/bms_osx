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

class C_FuncTrackTrain : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_FuncTrackTrain, C_BaseEntity );
	DECLARE_CLIENTCLASS();

public:
	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual bool GetSoundSpatialization( SpatializationInfo_t& info );

	virtual bool IsBaseTrain( void ) const { return true; }


private:
	int m_nLongAxis;
	float m_flRadius;
	float m_flLineLength;
};

class C_BMS_FuncTrackTrain : public C_FuncTrackTrain
{
public:
	DECLARE_CLASS( C_BMS_FuncTrackTrain, C_FuncTrackTrain );
	DECLARE_CLIENTCLASS();

	virtual bool HasUnknownFlags67c( int nFlags ) { return ( m_spawnflags & nFlags ) != 0; }

	float GetSpeed() const { return m_flSpeed; }
	float GetMaxSpeed() const { return m_maxSpeed; }

private:
	float	m_flSpeed;
	float	m_maxSpeed;
	float	m_flDesiredSpeed;
	int		m_spawnflags;
};

#endif // C_FUNC_BM_TRACKTRAIN_H
