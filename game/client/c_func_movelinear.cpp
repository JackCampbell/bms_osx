//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "c_func_movelinear.h"
#include "materialsystem/imaterialvar.h"
#include "vphysics_interface.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMPLEMENT_CLIENTCLASS( C_FuncMoveLinear, DT_FuncMoveLinear, CFuncMoveLinear )
BEGIN_RECV_TABLE( C_FuncMoveLinear, DT_FuncMoveLinear )
	RecvPropVector( RECVINFO(m_vecVelocity), 0, RecvProxy_LocalVelocity ),
	RecvPropInt( RECVINFO( m_fFlags ) ),
	RecvPropString( RECVINFO( m_netWaterMaterial ) ),
END_RECV_TABLE()

C_FuncMoveLinear::C_FuncMoveLinear()
{
	m_flLastMoveTargetTime = 0;
	m_pWaterMaterial = NULL;
	m_bRefract = false;
}

void C_FuncMoveLinear::OnDataChanged( DataUpdateType_t type )
{
	BaseClass::OnDataChanged( type );

	VPhysicsShadowDataChanged( type == DATA_UPDATE_CREATED, this );

	m_pWaterMaterial = materials->FindMaterial( m_netWaterMaterial, TEXTURE_GROUP_WORLD );
	if ( m_pWaterMaterial )
	{
		IMaterialVar *pRefractTexture = m_pWaterMaterial->FindVar( "$refracttexture", NULL );
		IMaterialVar *pFogColor = m_pWaterMaterial->FindVar( "$fogcolor", NULL );
		IMaterialVar *pFogEnable = m_pWaterMaterial->FindVar( "$fogenable", NULL );
		IMaterialVar *pFogStart = m_pWaterMaterial->FindVar( "$fogstart", NULL );
		IMaterialVar *pFogEnd = m_pWaterMaterial->FindVar( "$fogend", NULL );
		IMaterialVar *pBottomMaterial = m_pWaterMaterial->FindVar( "$bottommaterial", NULL );

		if ( pBottomMaterial->IsDefined() )
		{
			const char *pszBottomMaterial = pBottomMaterial->GetStringValue();
			if ( pszBottomMaterial[0] != '0' )
			{
				m_BottomMaterial.Init( pszBottomMaterial, TEXTURE_GROUP_OTHER );
			}

			if ( m_BottomMaterial )
			{
				IMaterialVar *pUnderwaterOverlay = m_BottomMaterial->FindVar( "$underwateroverlay", NULL );
				const char *pszUnderwaterOverlay = pUnderwaterOverlay->GetStringValue();
				if ( pszUnderwaterOverlay[0] != '0' )
				{
					m_UnderwaterOverlay.Init( pszUnderwaterOverlay, TEXTURE_GROUP_OTHER );
				}
			}
		}

		if ( pRefractTexture->GetType() == MATERIAL_VAR_TYPE_TEXTURE )
		{
			m_bRefract = true;
		}

		if ( pFogEnable->GetIntValueFast() )
		{
			m_bFogEnabled = true;
			pFogColor->GetVecValueFast( m_vecFogColor.Base(), 3 );
			m_flFogStart = pFogStart->GetFloatValueFast();
			m_flFogEnd = pFogEnd->GetFloatValueFast();
		}
	}

#ifdef _MSC_VER
	if ( type == DATA_UPDATE_CREATED )
	{
		if ( IsSolidFlagSet( FSOLID_VOLUME_CONTENTS ) )
		{
			SetupFluidController();
		}
	}
	else if ( type == DATA_UPDATE_DATATABLE_CHANGED && m_flLastMoveTargetTime != m_flMoveTargetTime )
	{
		WakeFluidController();
		m_flLastMoveTargetTime = m_flMoveTargetTime;
	}
#else
	if ( (type == DATA_UPDATE_CREATED) && IsSolidFlagSet( FSOLID_VOLUME_CONTENTS ) )
	{
		SetupFluidController();
	}

	if ( type == DATA_UPDATE_DATATABLE_CHANGED && m_flMoveTargetTime != m_flLastMoveTargetTime )
	{
		WakeFluidController();
		m_flLastMoveTargetTime = m_flMoveTargetTime;
	}
#endif
}

void C_FuncMoveLinear::WakeFluidController( void )
{
	if ( m_pFluidController )
	{
		m_pFluidController->WakeAllSleepingObjects();
	}
}

C_FuncMoveLinear *GetWaterAnalogEntity( C_BaseEntity *pEntity )
{
	IHandleEntity *pHandleEntity = NULL;
	Vector vecEyePosition = pEntity->EyePosition();
	if ( ( enginetrace->GetPointContents( vecEyePosition, CONTENTS_WATER, &pHandleEntity ) & CONTENTS_WATER ) && pHandleEntity )
	{
		C_BaseEntity *pWater = static_cast<IClientUnknown *>( pHandleEntity )->GetBaseEntity();
		if ( !V_strcmp( pWater->GetClassname(), "func_water_analog" ) )
			return NULL;
		return dynamic_cast<C_FuncMoveLinear *>( pWater );
	}

	return NULL;
}
