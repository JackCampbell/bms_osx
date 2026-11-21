//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include "vbsp.h"
#include "disp_vbsp.h"
#include "disp_ivp.h"
#include "ivp.h"
#include "builddisp.h"
#include "vphysics_interface.h"
#include "vphysics/virtualmesh.h"
#include "utlbuffer.h"

class CVirtualTerrain : public IVirtualMeshEvent
{
public:
	CVirtualTerrain( unsigned short *pIndices, int indexCount, CCoreDispInfo *pDisp )
	{
		m_pIndices = pIndices;
		m_nIndices = indexCount;
		int maxVert = 0;
		for ( int i = 0; i < indexCount; i++ )
		{
			if ( pIndices[i] > maxVert )
				maxVert = pIndices[i];
		}

		for ( int i = 0; i < indexCount / 2; i++ )
		{
			unsigned short tmp = pIndices[i];
			pIndices[i] = pIndices[indexCount - 1 - i];
			pIndices[indexCount - 1 - i] = tmp;
		}

		int vertCount = maxVert + 1;
		m_verts.SetSize( vertCount );
		for ( int i = 0; i < vertCount; i++ )
		{
			m_verts[i] = pDisp->GetVert( i );
		}
	}

	virtual void GetVirtualMesh( void * /*userData*/, virtualmeshlist_t *pList )
	{
		pList->pVerts = m_verts.Base();
		pList->indexCount = m_nIndices;
		pList->triangleCount = m_nIndices / 3;
		pList->vertexCount = m_verts.Count();
		pList->surfacePropsIndex = 0;
		pList->pHull = NULL;
		int indexCount = min( m_nIndices, (int)ARRAYSIZE( pList->indices ) );
		memcpy( pList->indices, m_pIndices, sizeof( unsigned short ) * indexCount );
	}

	virtual void GetWorldspaceBounds( void * /*userData*/, Vector *pMins, Vector *pMaxs )
	{
		ClearBounds( *pMins, *pMaxs );
		for ( int i = 0; i < m_verts.Count(); i++ )
		{
			AddPointToBounds( m_verts[i], *pMins, *pMaxs );
		}
	}

	virtual void GetTrianglesInSphere( void * /*userData*/, const Vector & /*center*/, float /*radius*/, virtualmeshtrianglelist_t *pList )
	{
		pList->triangleCount = m_nIndices / 3;
		int indexCount = min( m_nIndices, (int)ARRAYSIZE( pList->triangleIndices ) );
		memcpy( pList->triangleIndices, m_pIndices, sizeof( unsigned short ) * indexCount );
	}

private:
	CUtlVector<Vector> m_verts;
	unsigned short *m_pIndices;
	int m_nIndices;
};

void Disp_AddCollisionModels( CUtlVector<CPhysCollisionEntry *> & /*collisionList*/, dmodel_t * /*pModel*/, int /*contentsMask*/ )
{
}

void Disp_BuildVirtualMesh( int contentsMask )
{
	CUtlVector<CPhysCollide *> virtualMeshes;
	virtualMeshes.EnsureCount( g_CoreDispInfos.Count() );

	for ( int i = 0; i < g_CoreDispInfos.Count(); i++ )
	{
		mapdispinfo_t *pMapDisp = &mapdispinfo[i];
		CCoreDispInfo *pDisp = g_CoreDispInfos[i];
		virtualMeshes[i] = NULL;
		if ( !( pMapDisp->contents & contentsMask ) )
			continue;

		CUtlVector<unsigned short> indices;
		CVBSPTesselateHelper helper;
		helper.m_pIndices = &indices;
		helper.m_pActiveVerts = pDisp->GetAllowedVerts().Base();
		helper.m_pPowerInfo = pDisp->GetPowerInfo();
		::TesselateDisplacement( &helper );

		int triCount = indices.Count() / 3;
		for ( int j = 0; j < triCount; j++ )
		{
			Vector v0 = pDisp->GetVert( indices[j * 3 + 0] );
			Vector v1 = pDisp->GetVert( indices[j * 3 + 1] );
			Vector v2 = pDisp->GetVert( indices[j * 3 + 2] );
			if ( v0 == v1 || v1 == v2 || v2 == v0 )
			{
				Warning( "Displacement %d has bad geometry near %.2f %.2f %.2f\n", i, v0.x, v0.y, v0.z );
				texinfo_t *pTexInfo = &texinfo[pMapDisp->face.texinfo];
				dtexdata_t *pTexData = GetTexData( pTexInfo->texdata );
				const char *pMatName = TexDataStringTable_GetString( pTexData->nameStringTableID );
				Error( "Can't compile displacement physics, exiting.  Texture is %s\n", pMatName );
			}
		}

		CVirtualTerrain virtualTerrain( indices.Base(), indices.Count(), pDisp );
		virtualmeshparams_t params;
		params.buildOuterHull = true;
		params.pMeshEventHandler = &virtualTerrain;
		params.userData = &virtualTerrain;
		virtualMeshes[i] = physcollision->CreateVirtualMesh( params );
	}

	CUtlBuffer buf;
	dphysdisp_t header;
	header.numDisplacements = g_CoreDispInfos.Count();
	buf.PutObjects( &header );

	CUtlVector<char> dispBuf;
	for ( int i = 0; i < header.numDisplacements; i++ )
	{
		if ( virtualMeshes[i] )
		{
			int size = physcollision->CollideSize( virtualMeshes[i] );
			buf.PutShort( size );
		}
		else
		{
			buf.PutShort( -1 );
		}
	}

	for ( int i = 0; i < header.numDisplacements; i++ )
	{
		if ( virtualMeshes[i] )
		{
			int size = physcollision->CollideSize( virtualMeshes[i] );
			dispBuf.RemoveAll();
			dispBuf.EnsureCount( size );
			int outSize = physcollision->CollideWrite( dispBuf.Base(), virtualMeshes[i] );
			buf.Put( dispBuf.Base(), outSize );
		}
	}

	g_PhysDispSize = buf.TellMaxPut();
	g_pPhysDisp = new byte[g_PhysDispSize];
	memcpy( g_pPhysDisp, buf.Base(), g_PhysDispSize );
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
