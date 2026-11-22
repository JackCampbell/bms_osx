//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include "vbsp.h"
#include "disp_vbsp.h"
#include "disp_ivp.h"
#include "ivp.h"
#include "materialpatch.h"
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

struct dispCollisionGroup_t
{
	int					hash;
	CUtlVector<int>		dispIndices;
};

static CUtlVector<dispCollisionGroup_t> g_DispCollisionGroups;

void Disp_AddCollisionModels( CUtlVector<CPhysCollisionEntry *> &collisionList, dmodel_t *pModel, int contentsMask )
{
	for ( int i = 0; i < g_CoreDispInfos.Count(); i++ )
	{
		mapdispinfo_t *pMapDisp = &mapdispinfo[i];
		if ( !( pMapDisp->contents & contentsMask ) )
			continue;

		CCoreDispInfo *pDisp = g_CoreDispInfos[i];
		Vector mins, maxs;
		pDisp->GetNode( 0 )->GetBoundingBox( mins, maxs );
		Vector center = ( mins + maxs ) * 0.5f;
		int gx = (int)( ( center.x + 16384.0f ) / 4096.0f ) & 0xff;
		int gy = (int)( ( center.y + 16384.0f ) / 4096.0f ) & 0xff;
		int gz = (int)( ( center.z + 16384.0f ) / 8192.0f ) & 0xff;
		int hash = ( gz << 16 ) | ( gy << 8 ) | gx;

		int groupIndex;
		for ( groupIndex = g_DispCollisionGroups.Count() - 1; groupIndex >= 0; groupIndex-- )
		{
			if ( g_DispCollisionGroups[groupIndex].hash == hash )
				break;
		}
		dispCollisionGroup_t *pGroup;
		if ( groupIndex >= 0 )
		{
			pGroup = &g_DispCollisionGroups[groupIndex];
		}
		else
		{
			groupIndex = g_DispCollisionGroups.AddToTail();
			pGroup = &g_DispCollisionGroups[groupIndex];
			pGroup->hash = hash;
		}
		pGroup->dispIndices.AddToTail( i );
	}

	for ( int g = 0; g < g_DispCollisionGroups.Count(); g++ )
	{
		CPhysPolysoup *pSoup = physcollision->PolysoupCreate();
		int totalTris = 0;

		for ( int k = 0; k < g_DispCollisionGroups[g].dispIndices.Count(); k++ )
		{
			int dispIndex = g_DispCollisionGroups[g].dispIndices[k];
			CCoreDispInfo *pDisp = g_CoreDispInfos[dispIndex];
			mapdispinfo_t *pMapDisp = &mapdispinfo[dispIndex];

			MaterialSystemMaterial_t matID = FindOriginalMaterial(
				TexDataStringTable_GetString( GetTexData( texinfo[pMapDisp->face.texinfo].texdata )->nameStringTableID ),
				NULL, true );

			CUtlVector<unsigned short> indices;
			CVBSPTesselateHelper helper;
			helper.m_pIndices = &indices;
			helper.m_pActiveVerts = pDisp->GetAllowedVerts().Base();
			helper.m_pPowerInfo = pDisp->GetPowerInfo();
			::TesselateDisplacement( &helper );

			int triCount = indices.Count() / 3;
			totalTris += triCount;
			if ( totalTris >= 65536 )
			{
				CPhysCollide *pCollide = physcollision->ConvertPolysoupToCollide( pSoup, false );
				if ( pCollide )
				{
					collisionList.AddToTail( new CPhysCollisionEntryStaticMesh( pCollide, NULL ) );
				}
				physcollision->PolysoupDestroy( pSoup );
				pSoup = physcollision->PolysoupCreate();
				totalTris = triCount;
			}

			for ( int t = 0; t < triCount; t++ )
			{
				Vector v0, v1, v2;
				float flBlend1 = 0.0f, flBlend2 = 0.0f, flBlend3 = 0.0f;

				pDisp->GetVert( indices[t * 3 + 0], v0 );
				if ( pDisp->GetFlags() & DISP_INFO_FLAG_HAS_MULTIBLEND )
				{
					Vector4D mb;
					pDisp->GetMultiBlend( indices[t * 3 + 0], mb );
					flBlend1 = mb.y;
					flBlend2 = mb.z;
					flBlend3 = mb.w;
				}
				else
				{
					flBlend1 = pDisp->GetAlpha( indices[t * 3 + 0] );
				}

				pDisp->GetVert( indices[t * 3 + 1], v1 );
				if ( pDisp->GetFlags() & DISP_INFO_FLAG_HAS_MULTIBLEND )
				{
					Vector4D mb;
					pDisp->GetMultiBlend( indices[t * 3 + 1], mb );
					flBlend1 += mb.y;
					flBlend2 += mb.z;
					flBlend3 += mb.w;
				}
				else
				{
					flBlend1 += pDisp->GetAlpha( indices[t * 3 + 1] );
				}

				pDisp->GetVert( indices[t * 3 + 2], v2 );
				int hasMultiBlend = pDisp->GetFlags() & DISP_INFO_FLAG_HAS_MULTIBLEND;
				if ( hasMultiBlend )
				{
					Vector4D mb;
					pDisp->GetMultiBlend( indices[t * 3 + 2], mb );
					flBlend1 += mb.y;
					flBlend2 += mb.z;
					flBlend3 += mb.w;
				}
				else
				{
					flBlend1 += pDisp->GetAlpha( indices[t * 3 + 2] );
				}

				int texdata = texinfo[pMapDisp->face.texinfo].texdata;
				int mat = g_SurfaceProperties[texdata];
				if ( hasMultiBlend )
				{
					if ( flBlend3 > DISP_MULTIBLEND_PROP_THRESHOLD && flBlend3 >= flBlend2 && flBlend3 >= flBlend1 )
					{
						const char *pMaterialName = TexDataStringTable_GetString( GetTexData( texdata )->nameStringTableID );
						int prop = GetSurfaceProperties2( matID, pMaterialName, "surfaceprop4" );
						if ( prop != -1 )
							mat = prop;
						Msg( "Picked prop4\n" );
					}
					else if ( flBlend2 > DISP_MULTIBLEND_PROP_THRESHOLD && flBlend2 >= flBlend1 )
					{
						const char *pMaterialName = TexDataStringTable_GetString( GetTexData( texdata )->nameStringTableID );
						int prop = GetSurfaceProperties2( matID, pMaterialName, "surfaceprop3" );
						if ( prop != -1 )
							mat = prop;
						Msg( "Picked prop3\n" );
					}
					else if ( flBlend1 > DISP_MULTIBLEND_PROP_THRESHOLD )
					{
						const char *pMaterialName = TexDataStringTable_GetString( GetTexData( texdata )->nameStringTableID );
						int prop = GetSurfaceProperties2( matID, pMaterialName, "surfaceprop2" );
						if ( prop != -1 )
							mat = prop;
						Msg( "Picked prop2\n" );
					}
				}
				else if ( flBlend1 > 382.5f )
				{
					const char *pMaterialName = TexDataStringTable_GetString( GetTexData( texdata )->nameStringTableID );
					int prop = GetSurfaceProperties2( matID, pMaterialName, "surfaceprop2" );
					if ( prop != -1 )
						mat = prop;
				}

				int propIndex = RemapWorldMaterial( mat );
				physcollision->PolysoupAddTriangle( pSoup, v0, v1, v2, propIndex );
			}
		}

		CPhysCollide *pCollide = physcollision->ConvertPolysoupToCollide( pSoup, false );
		if ( pCollide )
		{
			collisionList.AddToTail( new CPhysCollisionEntryStaticMesh( pCollide, NULL ) );
		}
		physcollision->PolysoupDestroy( pSoup );
	}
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
