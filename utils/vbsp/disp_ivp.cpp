//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include "vbsp.h"
#include "disp_vbsp.h"
#include "disp_ivp.h"

void Disp_AddCollisionModels( CUtlVector<CPhysCollide *> & /*collisionList*/, dmodel_t * /*pModel*/, int /*contentsMask*/ )
{
}

void Disp_BuildVirtualMesh( int /*contentsMask*/ )
{
}

bool Disp_HasPower4Displacements( void )
{
	return false;
}
