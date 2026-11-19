//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Animated train props that follow a track train parent.
//
//=============================================================================//

#include "cbase.h"
#include "c_props.h"
#include "c_func_bm_tracktrain.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_BasePropTrain : public C_DynamicProp
{
public:
	DECLARE_CLASS( C_BasePropTrain, C_DynamicProp );
	DECLARE_CLIENTCLASS();

	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual void ClientThink();

	virtual void UpdateTrain() {}

protected:
	CHandle< C_BMS_FuncTrackTrain > m_hTrain;
};

class C_OAR_Awesome_Train : public C_BasePropTrain
{
public:
	DECLARE_CLASS( C_OAR_Awesome_Train, C_BasePropTrain );
	DECLARE_CLIENTCLASS();

	virtual void UpdateTrain();
};

IMPLEMENT_CLIENTCLASS_DT( C_BasePropTrain, DT_BasePropTrain, CBasePropTrain )
END_RECV_TABLE()

IMPLEMENT_CLIENTCLASS_DT( C_OAR_Awesome_Train, DT_OAR_Awesome_Train, COAR_Awesome_Train )
END_RECV_TABLE()

void C_BasePropTrain::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

void C_BasePropTrain::ClientThink()
{
	BaseClass::ClientThink();
	UpdateTrain();
}

void C_OAR_Awesome_Train::UpdateTrain()
{
	C_BaseEntity *pParent = GetMoveParent();
	if ( !pParent )
		return;

	if ( m_hTrain.Get() != pParent )
	{
		C_BMS_FuncTrackTrain *pTrain = dynamic_cast< C_BMS_FuncTrackTrain * >( pParent );
		if ( !pTrain )
		{
			m_hTrain = NULL;
			return;
		}

		m_hTrain = pTrain->GetRefEHandle();
		if ( !m_hTrain )
			return;
	}

	float flSpeed = m_hTrain->GetSpeed();
	float flMaxSpeed = m_hTrain->GetMaxSpeed();

	int iSequence;
	if ( fabs( flSpeed ) >= 0.01 )
	{
		iSequence = LookupSequence( "drive" );
	}
	else
	{
		iSequence = LookupSequence( "idle" );
	}

	if ( iSequence != GetSequence() )
	{
		SetSequence( iSequence );
	}

	float flLeverScale = 1.0f;
	if ( flSpeed <= 0.0f )
	{
		flLeverScale = 0.33f;
	}
	SetPoseParameter( LookupPoseParameter( "turn_speed" ), ( 100.0f / flMaxSpeed ) * flSpeed );
	SetPoseParameter( LookupPoseParameter( "turn_lever" ), ( 100.0f * flSpeed ) / ( flLeverScale * flMaxSpeed ) );
}
