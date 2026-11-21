//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//



// Client-side CBasePlayer

#ifndef C_PHYSBOX_H
#define C_PHYSBOX_H
#pragma once


#include "c_baseentity.h"


class C_Breakable : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_Breakable, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	virtual void OnDataChanged( DataUpdateType_t type )
	{
		BaseClass::OnDataChanged( type );
		VPhysicsShadowDataChanged( type == DATA_UPDATE_CREATED, this );
	}
};

class C_PhysBox : public C_Breakable
{
public:
	DECLARE_CLASS( C_PhysBox, C_Breakable );
	DECLARE_CLIENTCLASS();

					C_PhysBox();
	virtual			~C_PhysBox();
	virtual ShadowType_t ShadowCastType();
	
public:
	float			m_mass;	// TEST..
};


#endif



