//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#ifndef DISP_IVP_H
#define DISP_IVP_H
#ifdef _WIN32
#pragma once
#endif

#include "../../public/disp_tesselate.h"
#include "utlvector.h"

class CPhysPolysoup;
class CPhysCollide;
class CPhysCollisionEntry;
class IPhysicsCollision;
struct dmodel_t;
struct mapdispinfo_t;

class CVBSPTesselateHelper : public CBaseTesselateHelper
{
public:
	void EndTriangle()
	{
		m_pIndices->AddToTail( m_TempIndices[0] );
		m_pIndices->AddToTail( m_TempIndices[1] );
		m_pIndices->AddToTail( m_TempIndices[2] );
	}

	DispNodeInfo_t& GetNodeInfo( int /*iNodeBit*/ )
	{
		static DispNodeInfo_t dummy;
		return dummy;
	}

	CUtlVector<unsigned short> *m_pIndices;
};

extern void Disp_AddCollisionModels( CUtlVector<CPhysCollisionEntry *> &collisionList, dmodel_t *pModel, int contentsMask );
extern void Disp_BuildVirtualMesh( int contentsMask );
extern bool Disp_HasPower4Displacements( void );

#endif // DISP_IVP_H
