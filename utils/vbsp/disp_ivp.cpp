//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include "vbsp.h"
#include "disp_vbsp.h"
#include "disp_ivp.h"
#include "builddisp.h"

void Disp_AddCollisionModels( CUtlVector<CPhysCollide *> & /*collisionList*/, dmodel_t * /*pModel*/, int /*contentsMask*/ )
{
}

void Disp_BuildVirtualMesh( int /*contentsMask*/ )
{
}

bool Disp_HasPower4Displacements( void )
{
	for ( int i = 0; i < g_CoreDispInfos.Count(); i++ )
	{
		if ( g_CoreDispInfos[i]->GetPower() > 3 )
			return true;
	}
	return false;
}
