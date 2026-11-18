//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa track train: networks speed and spawnflags.
//
//=============================================================================//

#include "cbase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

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

private:
	float	m_flSpeed;
	float	m_maxSpeed;
	float	m_flDesiredSpeed;
	int		m_spawnflags;
};

IMPLEMENT_CLIENTCLASS_DT( C_BMS_FuncTrackTrain, DT_BMS_FuncTrackTrain, CBMS_FuncTrackTrain )
	RecvPropFloat( RECVINFO( m_flDesiredSpeed ) ),
	RecvPropFloat( RECVINFO( m_flSpeed ) ),
	RecvPropFloat( RECVINFO( m_maxSpeed ) ),
	RecvPropInt( RECVINFO( m_spawnflags ) ),
END_RECV_TABLE()
