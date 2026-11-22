//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//

#include <stdio.h>
#include "vbsp.h"
#include "disp_ivp.h"
#include "ivp.h"
#include "vphysics_interface.h"
#include "phyfile.h"
#include "physdll.h"
#include "tier0/platform.h"
#include "materialpatch.h"
#include "utlrbtree.h"
#include "utlsymbol.h"

extern node_t *dfacenodes[MAX_MAP_FACES];

#define CUBIC_METERS_PER_CUBIC_INCH		(0.0254f * 0.0254f * 0.0254f)
#define MAX_SOLID_MASS					50000.0f

IPhysicsCollision *physcollision = NULL;

struct waterplane_t
{
	Vector		normal;
	float		dist;
	float		minZ;
	bool		hasSurface;
	int			leafIndex;
	int			unk1;
	int			surfaceTexInfo;
	int			otherLeafIndex;
	node_t		*pLeaf;
};

struct watercontrol_t
{
	int			modelIndex;
	int			contents;
	Vector		surfaceNormal;
	float		surfaceDist;
	float		minZ;
	bool		hasSurface;
	int			leafIndex;
	int			unk1;
	int			surfaceTexInfo;
	int			otherLeafIndex;
	node_t		*pLeaf;
	int			depthTexInfo;
	int			firstLeafIndex;
	int			leafCount;
	int			leafWaterDataID;
};

static CUtlVector<watercontrol_t>	g_WaterControlList;
static CUtlVector<int>				g_WaterLeafList;
static CUtlVector<int>				g_SurfacePropTable;

//-----------------------------------------------------------------------------
// CTextBuffer
//-----------------------------------------------------------------------------
void CTextBuffer::CopyData( const char *pData, int len )
{
	int offset = m_buffer.AddMultipleToTail( len );
	memcpy( &m_buffer[offset], pData, len );
}

void CTextBuffer::CopyStringQuotes( const char *pString )
{
	CopyData( "\"", 1 );
	CopyData( pString, strlen( pString ) );
	CopyData( "\"", 1 );
}

void CTextBuffer::WriteText( const char *pText )
{
	CopyData( pText, strlen( pText ) );
}

void CTextBuffer::Terminate( void )
{
	CopyData( "\0", 1 );
}

void CTextBuffer::ForceTerminate( void )
{
	if ( m_buffer[m_buffer.Count() - 1] != 0 )
	{
		CopyData( "\0", 1 );
	}
}

void CTextBuffer::WriteIntKey( const char *pKeyName, int outputData )
{
	char tmp[1024];

	if ( strlen( pKeyName ) > 1000 )
	{
		Msg( "Error writing collision data %s\n", pKeyName );
		return;
	}
	sprintf( tmp, "\"%s\" \"%d\"\n", pKeyName, outputData );
	CopyData( tmp, strlen( tmp ) );
}

void CTextBuffer::WriteStringKey( const char *pKeyName, const char *outputData )
{
	CopyStringQuotes( pKeyName );
	CopyData( " ", 1 );
	CopyStringQuotes( outputData );
	CopyData( "\n", 1 );
}

void CTextBuffer::WriteFloatKey( const char *pKeyName, float outputData )
{
	char tmp[1024];

	if ( strlen( pKeyName ) > 1000 )
	{
		Msg( "Error writing collision data %s\n", pKeyName );
		return;
	}
	sprintf( tmp, "\"%s\" \"%f\"\n", pKeyName, outputData );
	CopyData( tmp, strlen( tmp ) );
}

void CTextBuffer::WriteFloatArrayKey( const char *pKeyName, const float *outputData, int count )
{
	char tmp[1024];

	if ( strlen( pKeyName ) > 1000 )
	{
		Msg( "Error writing collision data %s\n", pKeyName );
		return;
	}
	sprintf( tmp, "\"%s\" \"", pKeyName );
	for ( int i = 0; i < count; i++ )
	{
		char buf[80];
		sprintf( buf, "%f ", outputData[i] );
		strcat( tmp, buf );
	}
	strcat( tmp, "\"\n" );
	CopyData( tmp, strlen( tmp ) );
}

//-----------------------------------------------------------------------------
// Debug collide dump helpers
//-----------------------------------------------------------------------------
void DumpCollideToGlView( CPhysCollide *pCollide, const char *pFilename )
{
	if ( !pCollide )
		return;

	Msg( "Writing %s...\n", pFilename );
	Vector *outVerts;
	int vertCount = physcollision->CreateDebugMesh( pCollide, &outVerts );
	FILE *fp = fopen( pFilename, "w" );
	int triCount = vertCount / 3;
	int vert = 0;
	for ( int i = 0; i < triCount; i++ )
	{
		fprintf( fp, "3\n" );
		fprintf( fp, "%6.3f %6.3f %6.3f 1 0 0\n", outVerts[vert].x, outVerts[vert].y, outVerts[vert].z );
		vert++;
		fprintf( fp, "%6.3f %6.3f %6.3f 0 1 0\n", outVerts[vert].x, outVerts[vert].y, outVerts[vert].z );
		vert++;
		fprintf( fp, "%6.3f %6.3f %6.3f 0 0 1\n", outVerts[vert].x, outVerts[vert].y, outVerts[vert].z );
		vert++;
	}
	fclose( fp );
	physcollision->DestroyDebugMesh( vertCount, outVerts );
}

static void DumpCollideToPhy( CPhysCollide *pCollide, CTextBuffer *pText, const char *pFilename )
{
	Msg( "Writing %s...\n", pFilename );
	FILE *fp = fopen( pFilename, "wb" );
	phyheader_t header;
	header.size = sizeof( header );
	header.id = 0;
	header.checkSum = 0;
	header.solidCount = 1;
	fwrite( &header, sizeof( header ), 1, fp );
	int size = physcollision->CollideSize( pCollide );
	fwrite( &size, sizeof( int ), 1, fp );
	char *buf = new char[size];
	physcollision->CollideWrite( buf, pCollide );
	fwrite( buf, size, 1, fp );
	fwrite( pText->GetData(), pText->GetSize(), 1, fp );
	fclose( fp );
	delete[] buf;
}

//-----------------------------------------------------------------------------
// CPhysCollisionEntry hierarchy
//-----------------------------------------------------------------------------
CPhysCollisionEntry::CPhysCollisionEntry( CPhysCollide *pCollide )
{
	m_pCollide = pCollide;
}

unsigned int CPhysCollisionEntry::GetCollisionBinarySize()
{
	return physcollision->CollideSize( m_pCollide );
}

unsigned int CPhysCollisionEntry::WriteCollisionBinary( char *pDest )
{
	return physcollision->CollideWrite( pDest, m_pCollide );
}

void CPhysCollisionEntry::DumpCollideFileName( const char *pName, int modelIndex, CTextBuffer *pTextBuffer )
{
	char tmp[128];
	sprintf( tmp, "%s%03d.phy", pName, modelIndex );
	DumpCollideToPhy( m_pCollide, pTextBuffer, tmp );
	sprintf( tmp, "%s%03d.txt", pName, modelIndex );
	DumpCollideToGlView( m_pCollide, tmp );
}

CPhysCollisionEntryStaticMesh::CPhysCollisionEntryStaticMesh( CPhysCollide *pCollide, const char *pParentName )
	: CPhysCollisionEntry( pCollide )
{
	m_pParentName = pParentName;
}

void CPhysCollisionEntryStaticMesh::WriteToTextBuffer( CTextBuffer *pTextBuffer, int modelIndex, int collideIndex )
{
	pTextBuffer->WriteText( "staticsolid {\n" );
	pTextBuffer->WriteIntKey( "index", collideIndex );
	pTextBuffer->WriteText( "}\n" );
}

void CPhysCollisionEntryStaticMesh::DumpCollide( CTextBuffer *pTextBuffer, int modelIndex, int collideIndex )
{
	char tmp[128];
	sprintf( tmp, "mesh%02d", modelIndex );
	DumpCollideFileName( tmp, collideIndex, pTextBuffer );
}

CPhysCollisionEntryStaticSolid::CPhysCollisionEntryStaticSolid( CPhysCollide *pCollide, int contentsMask )
	: CPhysCollisionEntry( pCollide ), m_contentsMask( contentsMask )
{
}

void CPhysCollisionEntryStaticSolid::WriteToTextBuffer( CTextBuffer *pTextBuffer, int modelIndex, int collideIndex )
{
	pTextBuffer->WriteText( "staticsolid {\n" );
	pTextBuffer->WriteIntKey( "index", collideIndex );
	pTextBuffer->WriteIntKey( "contents", m_contentsMask );
	pTextBuffer->WriteText( "}\n" );
}

void CPhysCollisionEntryStaticSolid::DumpCollide( CTextBuffer *pTextBuffer, int modelIndex, int collideIndex )
{
	char tmp[128];
	sprintf( tmp, "static%02d", modelIndex );
	DumpCollideFileName( tmp, collideIndex, pTextBuffer );
}

CPhysCollisionEntrySolid::CPhysCollisionEntrySolid( CPhysCollide *pCollide, const char *pMaterialName, float mass )
	: CPhysCollisionEntry( pCollide )
{
	m_volume = physcollision->CollideVolume( m_pCollide );
	m_mass = mass;
	m_pMaterialName = pMaterialName;
}

void CPhysCollisionEntrySolid::WriteToTextBuffer( CTextBuffer *pTextBuffer, int modelIndex, int collideIndex )
{
	pTextBuffer->WriteText( "solid {\n" );
	pTextBuffer->WriteIntKey( "index", collideIndex );
	pTextBuffer->WriteFloatKey( "mass", m_mass );
	if ( m_pMaterialName )
	{
		pTextBuffer->WriteStringKey( "surfaceprop", m_pMaterialName );
	}
	if ( m_volume != 0.0f )
	{
		pTextBuffer->WriteFloatKey( "volume", m_volume );
	}
	pTextBuffer->WriteText( "}\n" );
}

void CPhysCollisionEntrySolid::DumpCollide( CTextBuffer *pTextBuffer, int modelIndex, int collideIndex )
{
	DumpCollideFileName( "collide", modelIndex, pTextBuffer );
}

void CPhysCollisionEntryFluid::WriteToTextBuffer( CTextBuffer *pTextBuffer, int modelIndex, int collideIndex )
{
	pTextBuffer->WriteText( "fluid {\n" );
	pTextBuffer->WriteIntKey( "index", collideIndex );
	pTextBuffer->WriteStringKey( "surfaceprop", m_pSurfaceProp );
	pTextBuffer->WriteFloatKey( "damping", m_damping );
	pTextBuffer->WriteIntKey( "contents", m_contentsMask );
	float array[4];
	array[0] = m_surfaceNormal[0];
	array[1] = m_surfaceNormal[1];
	array[2] = m_surfaceNormal[2];
	array[3] = m_surfaceDist;
	pTextBuffer->WriteFloatArrayKey( "surfaceplane", array, 4 );
	pTextBuffer->WriteFloatArrayKey( "currentvelocity", vec3_origin.Base(), 3 );
	pTextBuffer->WriteText( "}\n" );
}

void CPhysCollisionEntryFluid::DumpCollide( CTextBuffer *pTextBuffer, int modelIndex, int collideIndex )
{
	char tmp[128];
	sprintf( tmp, "water%02d", modelIndex );
	DumpCollideFileName( tmp, collideIndex, pTextBuffer );
}

//-----------------------------------------------------------------------------
// CPhysConvexList: converts a set of BSP brushes into VPhysics convexes
//-----------------------------------------------------------------------------
class CPhysConvexList
{
public:
	CPhysConvexList( float shrinkSize, float mergeTolerance );
	~CPhysConvexList();

	int BuildConvex();
	CPhysConvex *ConvexFromBrush( int brushIndex, float shrinkSize, CPhysCollide *pCollide, float minThickness );
	int FirstBrushSide();

	CUtlVector<CPhysConvex *>	m_convexList;
	CUtlVector<int>				m_leafList;
	int							m_contentsMask;
	float						m_shrinkSize;
	float						m_mergeTolerance;
	bool						*m_pBrushVisited;
	float						m_totalVolume;
};

CPhysConvexList::CPhysConvexList( float shrinkSize, float mergeTolerance )
{
	m_shrinkSize = shrinkSize;
	m_mergeTolerance = mergeTolerance;
	m_contentsMask = MASK_SOLID;
	m_pBrushVisited = new bool[numbrushes];
	memset( m_pBrushVisited, 0, numbrushes );
	m_totalVolume = 0;
	m_leafList.Purge();
}

CPhysConvexList::~CPhysConvexList()
{
	delete[] m_pBrushVisited;
}

struct physplane_t
{
	Vector normal;
	float dist;
};

CPhysConvex *CPhysConvexList::ConvexFromBrush( int brushIndex, float shrinkSize, CPhysCollide *pCollide, float minThickness )
{
	CUtlVector<physplane_t> planes( 0, 32 );
	for ( int i = 0; i < dbrushes[brushIndex].numsides; i++ )
	{
		dbrushside_t *pSide = &dbrushsides[dbrushes[brushIndex].firstside + i];
		if ( pSide->bevel )
			continue;

		dplane_t *pPlane = &dplanes[pSide->planenum];
		float shrink = shrinkSize;

		if ( i < g_MainMap->mapbrushes[brushIndex].numsides && !g_MainMap->mapbrushes[brushIndex].original_sides[i].visible )
		{
			shrink = 0.0f;
		}

		if ( pCollide && shrink != 0.0f )
		{
			Vector ext1 = physcollision->CollideGetExtent( pCollide, vec3_origin, vec3_angle, pPlane->normal );
			Vector ext2 = physcollision->CollideGetExtent( pCollide, vec3_origin, vec3_angle, -pPlane->normal );
			Vector delta;
			VectorSubtract( ext2, ext1, delta );
			float thickness = fabsf( DotProduct( delta, pPlane->normal ) );
			if ( thickness < minThickness )
			{
				shrink = 0.0f;
			}
		}

		physplane_t planeEq;
		planeEq.normal = pPlane->normal;
		planeEq.dist = pPlane->dist - shrink;
		planes.AddToTail( planeEq );
	}

	return physcollision->ConvexFromPlanes( (float *)planes.Base(), planes.Count(), m_mergeTolerance );
}

int CPhysConvexList::BuildConvex()
{
	int count = 0;
	for ( int i = 0; i < numbrushes; i++ )
	{
		if ( !m_pBrushVisited[i] )
			continue;

		CPhysConvex *pConvex;
		if ( m_shrinkSize != 0.0f )
		{
			CPhysConvex *pTemp = ConvexFromBrush( i, 0.0f, NULL, 0.0f );
			CPhysCollide *pCollide = physcollision->ConvertConvexToCollide( &pTemp, 1 );
			pConvex = ConvexFromBrush( i, m_shrinkSize, pCollide, m_shrinkSize * 3.0f );
			physcollision->DestroyCollide( pCollide );
		}
		else
		{
			pConvex = ConvexFromBrush( i, m_shrinkSize, NULL, 1.0f );
		}

		if ( pConvex )
		{
			count++;
			physcollision->SetConvexGameData( pConvex, i );
			m_totalVolume += physcollision->ConvexVolume( pConvex );
			m_convexList.AddToTail( pConvex );
		}
	}
	return count;
}

int CPhysConvexList::FirstBrushSide()
{
	for ( int i = 0; i < numbrushes; i++ )
	{
		if ( !m_pBrushVisited[i] )
			continue;

		for ( int j = 0; j < dbrushes[i].numsides; j++ )
		{
			int sideIndex = dbrushes[i].firstside + j;
			if ( !dbrushsides[sideIndex].bevel )
				return sideIndex;
		}
	}
	return 0;
}

static void VisitLeaves_r( CPhysConvexList *pSolid, int node )
{
	if ( node >= 0 )
	{
		dnode_t *pNode = dnodes + node;
		VisitLeaves_r( pSolid, pNode->children[0] );
		VisitLeaves_r( pSolid, pNode->children[1] );
		return;
	}

	int leaf = -1 - node;
	if ( pSolid->m_leafList.Count() )
	{
		bool bFound = false;
		for ( int i = 0; i < pSolid->m_leafList.Count(); i++ )
		{
			if ( pSolid->m_leafList[i] == leaf )
			{
				bFound = true;
				break;
			}
		}
		if ( !bFound )
			return;
	}

	for ( int i = 0; i < dleafs[leaf].numleafbrushes; i++ )
	{
		int brushIndex = dleafbrushes[dleafs[leaf].firstleafbrush + i];
		if ( dbrushes[brushIndex].contents & pSolid->m_contentsMask )
		{
			pSolid->m_pBrushVisited[brushIndex] = true;
		}
	}
}

static void CreatePhysCollisionModel( CUtlVector<CPhysCollisionEntry *> &collisionList, float shrinkSize, float mergeTolerance, int contentsMask )
{
	CPhysConvexList solid( shrinkSize, mergeTolerance );
	solid.m_contentsMask = contentsMask;
	VisitLeaves_r( &solid, dmodels[0].headnode );
	solid.BuildConvex();

	if ( !solid.m_convexList.Count() )
		return;

	CPhysCollide *pCollide = physcollision->ConvertConvexToCollide( solid.m_convexList.Base(), solid.m_convexList.Count() );
	ICollisionQuery *pQuery = physcollision->CreateQueryModel( pCollide );
	int convexCount = pQuery->ConvexCount();
	for ( int i = 0; i < convexCount; i++ )
	{
		int triCount = pQuery->TriangleCount( i );
		int brushIndex = pQuery->GetGameData( i );
		dbrush_t *pBrush = &dbrushes[brushIndex];

		for ( int j = 0; j < triCount; j++ )
		{
			Vector verts[3];
			pQuery->GetTriangleVerts( i, j, verts );
			Vector e1 = verts[1] - verts[0];
			Vector e2 = verts[2] - verts[0];
			Vector normal = CrossProduct( e2, e1 );
			VectorNormalizeFast( normal );

			float bestDot = -1.0f;
			dbrushside_t *pBestSide = NULL;
			for ( int k = 0; k < pBrush->numsides; k++ )
			{
				dbrushside_t *pSide = &dbrushsides[pBrush->firstside + k];
				float dot = DotProduct( dplanes[pSide->planenum].normal, normal );
				if ( dot > bestDot )
				{
					bestDot = dot;
					pBestSide = pSide;
				}
			}

			if ( pBestSide->texinfo != TEXINFO_NODE )
			{
				int texdata = texinfo[pBestSide->texinfo].texdata;
				int propIndex = RemapSurfaceProp( g_SurfacePropTable, g_SurfaceProperties[texdata] );
				pQuery->SetTriangleMaterialIndex( i, j, propIndex );
			}
		}
	}
	physcollision->DestroyQueryModel( pQuery );

	collisionList.AddToTail( new CPhysCollisionEntryStaticSolid( pCollide, contentsMask ) );
}

static void CreateWaterCollisionModel( CUtlVector<CPhysCollisionEntry *> &collisionList, int modelIndex, float shrinkSize, float mergeTolerance )
{
	dmodel_t *pModel = &dmodels[modelIndex];
	for ( int i = 0; i < g_WaterControlList.Count(); i++ )
	{
		watercontrol_t &water = g_WaterControlList[i];
		if ( water.modelIndex != modelIndex )
			continue;

		CPhysConvexList solid( shrinkSize, mergeTolerance );
		solid.m_contentsMask = water.contents;
		for ( int j = 0; j < water.leafCount; j++ )
		{
			int leafIndex = g_WaterLeafList[water.firstLeafIndex + j];
			dleafs[leafIndex].leafWaterDataID = water.leafWaterDataID;
			solid.m_leafList.AddToTail( leafIndex );
		}

		VisitLeaves_r( &solid, pModel->headnode );
		solid.BuildConvex();
		if ( !solid.m_convexList.Count() )
			continue;

		CPhysCollide *pCollide = physcollision->ConvertConvexToCollide( solid.m_convexList.Base(), solid.m_convexList.Count() );
		if ( !pCollide )
			continue;

		if ( !water.hasSurface )
		{
			water.surfaceNormal.Init( 0, 0, 1 );
			Vector ext = physcollision->CollideGetExtent( pCollide, vec3_origin, vec3_angle, water.surfaceNormal );
			water.surfaceDist = ext.z;
		}

		collisionList.AddToTail( new CPhysCollisionEntryFluid( pCollide, "water", 0.01f, water.surfaceNormal, water.surfaceDist, water.contents ) );
	}
}

struct surfaceproparea_t
{
	int		surfaceProp;
	float	area;
};

static void CreateModelCollision( CUtlVector<CPhysCollisionEntry *> &collisionList, int modelIndex, int contentsMask, float shrinkSize, float mergeTolerance )
{
	CPhysConvexList solid( shrinkSize, mergeTolerance );
	solid.m_contentsMask = contentsMask;
	VisitLeaves_r( &solid, dmodels[modelIndex].headnode );
	solid.BuildConvex();

	convertconvexparams_t params;
	params.Defaults();
	params.buildOuterConvexHull = ( solid.m_convexList.Count() > 1 );
	params.buildDragAxisAreas = true;

	Vector size = dmodels[modelIndex].maxs - dmodels[modelIndex].mins;
	float minArea = -1.0f;
	for ( int i = 0; i < 3; i++ )
	{
		int j = ( i + 1 ) % 3;
		int k = ( i + 2 ) % 3;
		float area = size[k] * size[j];
		if ( minArea < 0.0f || area < minArea )
			minArea = area;
	}

	params.dragAreaEpsilon = clamp<float>( minArea * 0.01f, 1.0f, 1024.0f );

	CPhysCollide *pCollide = physcollision->ConvertConvexToCollideParams( solid.m_convexList.Base(), solid.m_convexList.Count(), params );
	if ( !pCollide )
		return;

	surfaceproparea_t propAreas[256];
	int propCount = 1;
	propAreas[0].surfaceProp = -1;
	propAreas[0].area = 1.0f;

	if ( dmodels[modelIndex].numfaces == 0 )
	{
		int sideIndex = solid.FirstBrushSide();
		int texdata = texinfo[dbrushsides[sideIndex].texinfo].texdata;
		propAreas[1].surfaceProp = g_SurfaceProperties[texdata];
		propAreas[1].area = 2.0f;
		propCount = 2;
	}

	for ( int i = 0; i < dmodels[modelIndex].numfaces; i++ )
	{
		dface_t *pFace = &dfaces[dmodels[modelIndex].firstface + i];
		int texdata = texinfo[pFace->texinfo].texdata;
		int prop = g_SurfaceProperties[texdata];
		int j;
		for ( j = 0; j < propCount; j++ )
		{
			if ( propAreas[j].surfaceProp == prop )
			{
				propAreas[j].area += pFace->area;
				break;
			}
		}
		if ( ( propCount == 0 || j >= propCount ) && propCount < ARRAYSIZE( propAreas ) )
		{
			propAreas[propCount].surfaceProp = prop;
			propAreas[propCount].area = pFace->area;
			propCount++;
		}
	}

	float bestArea = 0.0f;
	float totalArea = 0.0f;
	int bestProp = -1;
	for ( int i = 0; i < propCount; i++ )
	{
		if ( propAreas[i].area > bestArea )
		{
			bestProp = i;
			bestArea = propAreas[i].area;
		}
		totalArea += propAreas[i].area;
	}

	const char *pMaterialName = "default";
	float mass = 1.0f;
	if ( bestProp >= 0 )
	{
		int surfaceProp = propAreas[bestProp].surfaceProp;
		if ( surfaceProp < 0 )
			surfaceProp = 0;
		pMaterialName = physprops->GetPropName( surfaceProp );

		float density, thickness;
		physprops->GetPhysicsProperties( surfaceProp, &density, &thickness, NULL, NULL );
		if ( thickness != 0.0f )
		{
			mass = thickness * totalArea * density * CUBIC_METERS_PER_CUBIC_INCH;
		}
		else
		{
			mass = solid.m_totalVolume * density * CUBIC_METERS_PER_CUBIC_INCH;
		}
		if ( mass > MAX_SOLID_MASS )
			mass = MAX_SOLID_MASS;
	}

	collisionList.AddToTail( new CPhysCollisionEntrySolid( pCollide, pMaterialName, mass ) );
}

static void BuildWorldCollisionModel( CUtlVector<CPhysCollisionEntry *> &collisionList, float shrinkSize, float mergeTolerance )
{
	CreatePhysCollisionModel( collisionList, shrinkSize, mergeTolerance, MASK_SOLID );
	CreatePhysCollisionModel( collisionList, shrinkSize, mergeTolerance, CONTENTS_PLAYERCLIP );
	CreatePhysCollisionModel( collisionList, shrinkSize, mergeTolerance, CONTENTS_MONSTERCLIP );

	if ( !g_bNoVirtualMesh && Disp_HasPower4Displacements() )
	{
		Warning( "WARNING: Map using power 4 displacements, terrain physics cannot be compressed, map will need additional memory and CPU.\n" );
		g_bNoVirtualMesh = true;
	}

	if ( !g_bNoVirtualMesh && physcollision->SupportsVirtualMesh() )
	{
		Disp_BuildVirtualMesh( MASK_SOLID );
	}
	else
	{
		Disp_AddCollisionModels( collisionList, &dmodels[0], MASK_SOLID );
	}

	CreateWaterCollisionModel( collisionList, 0, shrinkSize, mergeTolerance );
}

void EmitPhysCollision()
{
	for ( int i = 0; i < numleafs; i++ )
	{
		dleafs[i].contents &= ~CONTENTS_TESTFOGVOLUME;
		dleafs[i].leafWaterDataID = -1;
	}

	CreateInterfaceFn physicsFactory = GetPhysicsFactory();
	if ( physicsFactory )
	{
		physcollision = (IPhysicsCollision *)physicsFactory( VPHYSICS_COLLISION_INTERFACE_VERSION, NULL );
	}
	if ( !physcollision )
	{
		Warning( "!!! WARNING: Can't build collision data!\n" );
		return;
	}

	CUtlVector<CPhysCollisionEntry *> collisionList[MAX_MAP_MODELS];
	CTextBuffer *pTextBuffer[MAX_MAP_MODELS];
	int physModelCount = 0;
	int totalSize = 0;

	int startTime = (int)Plat_FloatTime();
	Msg( "Building Physics collision data...\n" );

	for ( int i = 0; i < nummodels; i++ )
	{
		if ( i == 0 )
		{
			BuildWorldCollisionModel( collisionList[0], 0.0f, 0.01f );
		}
		else
		{
			CreateModelCollision( collisionList[i], i, MASK_SOLID | MASK_WATER | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP, 0.5f, 0.01f );
		}

		pTextBuffer[i] = NULL;
		if ( !collisionList[i].Count() )
			continue;

		pTextBuffer[i] = new CTextBuffer;
		for ( int j = 0; j < collisionList[i].Count(); j++ )
		{
			if ( dumpcollide )
			{
				collisionList[i][j]->DumpCollide( pTextBuffer[i], i, j );
			}
			collisionList[i][j]->WriteToTextBuffer( pTextBuffer[i], i, j );
			totalSize += collisionList[i][j]->GetCollisionBinarySize() + sizeof( int );
		}

		if ( i == 0 )
		{
			if ( !g_bNoVirtualMesh && physcollision->SupportsVirtualMesh() )
			{
				pTextBuffer[0]->WriteText( "virtualterrain {}\n" );
			}
			if ( g_SurfacePropTable.Count() )
			{
				pTextBuffer[0]->WriteText( "materialtable {\n" );
				for ( int j = 0; j < g_SurfacePropTable.Count(); j++ )
				{
					int prop = g_SurfacePropTable[j];
					if ( prop < 0 )
					{
						pTextBuffer[0]->WriteIntKey( "default", j + 1 );
					}
					else
					{
						pTextBuffer[0]->WriteIntKey( physprops->GetPropName( prop ), j + 1 );
					}
				}
				pTextBuffer[0]->WriteText( "}\n" );
			}
		}

		pTextBuffer[i]->Terminate();
		totalSize += pTextBuffer[i]->GetSize();
		physModelCount++;
	}

	g_PhysCollideSize = totalSize + ( physModelCount + 1 ) * sizeof( dphysmodel_t );
	g_pPhysCollide = (byte *)malloc( ( g_PhysCollideSize + 3 ) & ~3 );
	memset( g_pPhysCollide, 0, g_PhysCollideSize );

	byte *pOut = g_pPhysCollide;
	for ( int i = 0; i < nummodels; i++ )
	{
		if ( !pTextBuffer[i] )
			continue;

		dphysmodel_t *pPhysModel = (dphysmodel_t *)pOut;
		int dataSize = collisionList[i].Count() * sizeof( int );
		for ( int j = 0; j < collisionList[i].Count(); j++ )
		{
			dataSize += collisionList[i][j]->GetCollisionBinarySize();
		}

		pPhysModel->modelIndex = i;
		pPhysModel->dataSize = dataSize;
		pPhysModel->keydataSize = pTextBuffer[i]->GetSize();
		pPhysModel->solidCount = collisionList[i].Count();
		pOut += sizeof( dphysmodel_t );

		for ( int j = 0; j < collisionList[i].Count(); j++ )
		{
			int collideSize = collisionList[i][j]->GetCollisionBinarySize();
			*(int *)pOut = collideSize;
			pOut += sizeof( int );
			collisionList[i][j]->WriteCollisionBinary( (char *)pOut );
			pOut += collideSize;
		}

		memcpy( pOut, pTextBuffer[i]->GetData(), pTextBuffer[i]->GetSize() );
		pOut += pTextBuffer[i]->GetSize();
		delete pTextBuffer[i];
	}

	dphysmodel_t *pEnd = (dphysmodel_t *)pOut;
	pEnd->modelIndex = -1;
	pEnd->dataSize = -1;
	pEnd->keydataSize = 0;
	pEnd->solidCount = 0;

	Msg( "done (%d) (%d bytes)\n", (int)( Plat_FloatTime() - startTime ), g_PhysCollideSize );
}

struct WaterDepthMaterial_t
{
	CUtlSymbol	m_NewMaterialName;
	CUtlSymbol	m_OrigMaterialName;
	int			m_nDepth;
	int			m_nTexInfo;
};

static bool WaterDepthMaterialLessFunc( const WaterDepthMaterial_t &a, const WaterDepthMaterial_t &b )
{
	return a.m_NewMaterialName < b.m_NewMaterialName;
}

static CUtlRBTree<WaterDepthMaterial_t, int> g_WaterDepthMaterials( 0, 0, WaterDepthMaterialLessFunc );

static void GetWaterDepthMaterialName( const char *pMapName, const char *pOrigMatName, int nDepth, char *pOutName )
{
	char tmp[512];
	sprintf( tmp, "maps/%s/%s_depth_%i", pMapName, pOrigMatName, nDepth );
	strlwr( tmp );
	strcpy( pOutName, tmp );
}

static void EmitWaterDepthMaterial( WaterDepthMaterial_t *pMat )
{
	if ( !pMat )
		return;

	char newMatName[512];
	GetWaterDepthMaterialName( mapbase, pMat->m_OrigMaterialName.String(), pMat->m_nDepth, newMatName );
	char depthVal[32];
	sprintf( depthVal, "%i", pMat->m_nDepth );
	CreateMaterialPatch( pMat->m_OrigMaterialName.String(), newMatName, "$waterdepth", depthVal, PATCH_INSERT );
}

static int FindOrCreateWaterDepthMaterial( texinfo_t *pTexInfo, float waterDepth )
{
	const char *pOrigMatName = TexDataStringTable_GetString( GetTexData( pTexInfo->texdata )->nameStringTableID );
	int nDepth = (int)waterDepth;

	char lowerNew[512];
	GetWaterDepthMaterialName( mapbase, pOrigMatName, nDepth, lowerNew );

	WaterDepthMaterial_t search;
	search.m_NewMaterialName = lowerNew;
	int idx = g_WaterDepthMaterials.Find( search );
	if ( idx != g_WaterDepthMaterials.InvalidIndex() )
	{
		return g_WaterDepthMaterials[idx].m_nTexInfo;
	}

	search.m_nDepth = nDepth;
	char lowerOrig[512];
	sprintf( lowerOrig, "%s", pOrigMatName );
	strlwr( lowerOrig );
	search.m_OrigMaterialName = lowerOrig;

	texinfo_t newTexInfo = *pTexInfo;
	newTexInfo.texdata = FindAliasedTexData( lowerNew, GetTexData( pTexInfo->texdata ) );
	search.m_nTexInfo = FindOrCreateTexInfo( newTexInfo );

	int newIdx = g_WaterDepthMaterials.Insert( search );
	EmitWaterDepthMaterial( &g_WaterDepthMaterials[newIdx] );
	return g_WaterDepthMaterials[newIdx].m_nTexInfo;
}

static void FindWaterLeaves_r( CUtlVector<node_t *> &list, node_t *node, int contentsMask );

static int FindOrCreateLeafWaterData( float surfaceZ, float minZ, int surfaceTexInfo )
{
	for ( int i = 0; i < numleafwaterdata; i++ )
	{
		if ( dleafwaterdata[i].surfaceZ == surfaceZ &&
			 dleafwaterdata[i].minZ == minZ &&
			 dleafwaterdata[i].surfaceTexInfoID == surfaceTexInfo )
		{
			return i;
		}
	}
	dleafwaterdata[numleafwaterdata].surfaceZ = surfaceZ;
	dleafwaterdata[numleafwaterdata].minZ = minZ;
	dleafwaterdata[numleafwaterdata].surfaceTexInfoID = (short)surfaceTexInfo;
	numleafwaterdata++;
	return numleafwaterdata - 1;
}

static void WaterFaceFromLeaf( node_t *pLeaf, waterplane_t *pPlane )
{
	pPlane->pLeaf = pLeaf;
	pPlane->leafIndex = pLeaf->diskId;
	pPlane->otherLeafIndex = -1;
	pPlane->hasSurface = false;
	pPlane->dist = 16384.0f;
	pPlane->normal.Init( 0.0f, 0.0f, 1.0f );
	pPlane->unk1 = -1;
	pPlane->surfaceTexInfo = -1;
	pPlane->minZ = 16384.0f;

	for ( portal_t *p = pLeaf->portals; p; )
	{
		int s = ( p->nodes[0] == pLeaf ) ? 1 : 0;
		if ( p->side )
		{
			if ( !( p->nodes[s]->contents & ( MASK_SOLID | MASK_WATER ) ) )
			{
				plane_t &pl = g_MainMap->mapplanes[p->side->planenum];
				if ( pPlane->hasSurface )
				{
					if ( pPlane->normal.z > pl.normal.z )
						goto next_portal;
					if ( pPlane->normal.z == pl.normal.z && pPlane->dist >= pl.dist )
						goto next_portal;
				}
				if ( pl.normal.z <= 0.0f )
					goto next_portal;
				pPlane->dist = pl.dist;
				pPlane->normal = pl.normal;
				pPlane->hasSurface = true;
				pPlane->otherLeafIndex = p->nodes[s]->diskId;
				pPlane->surfaceTexInfo = p->side->texinfo;
			}
		}
	next_portal:
		p = p->next[!s];
	}
}

static void AddWaterPlaneToList( CUtlVector<waterplane_t> &list, const waterplane_t &plane )
{
	int count = list.Count();
	const waterplane_t *pList = list.Base();
	for ( int i = 0; i < count; i++ )
	{
		if ( plane.hasSurface )
		{
			if ( pList[i].hasSurface && pList[i].normal.z > plane.normal.z )
				continue;
			list.InsertBefore( i, plane );
			return;
		}
	}
	list.AddToTail( plane );
}

static int FindWaterMaterial( bspbrush_t *pBrushList, int contents )
{
	for ( bspbrush_t *b = pBrushList; b; b = b->next )
	{
		if ( !( b->original->contents & contents ) )
			continue;

		for ( int i = 0; i < b->original->numsides; i++ )
		{
			if ( b->original->original_sides[i].contents & contents )
			{
				return b->original->original_sides[i].texinfo;
			}
		}
	}
	return 0;
}

static void FloodWaterLeaves_r( CUtlVector<node_t *> &outLeaves, node_t *pLeaf, waterplane_t &plane, unsigned int *pVisited )
{
	if ( pLeaf->diskId < 0 )
		return;
	if ( pVisited[(unsigned int)pLeaf->diskId >> 5] & ( 1u << ( pLeaf->diskId & 31 ) ) )
		return;

	if ( !( ( plane.pLeaf->contents & pLeaf->contents ) & MASK_WATER ) )
		return;

	for ( portal_t *p = pLeaf->portals; p; )
	{
		int s = ( p->nodes[0] == pLeaf ) ? 1 : 0;
		if ( plane.hasSurface )
		{
			int side = WindingOnPlaneSide( p->winding, plane.normal, plane.dist );
			if ( side == SIDE_CROSS || side == SIDE_FRONT )
				return;
		}
		p = p->next[!s];
	}

	pVisited[pLeaf->diskId >> 5] |= ( 1u << ( pLeaf->diskId & 31 ) );
	outLeaves.AddToTail( pLeaf );

	plane.minZ = min( pLeaf->mins.z, plane.minZ );

	for ( portal_t *p = pLeaf->portals; p; )
	{
		int s = ( p->nodes[0] == pLeaf ) ? 1 : 0;
		FloodWaterLeaves_r( outLeaves, p->nodes[s], plane, pVisited );
		p = p->next[!s];
	}
}

static void FixupWaterFaceMaterials( dmodel_t *pModel )
{
	for ( int i = pModel->firstface; i < pModel->firstface + pModel->numfaces; i++ )
	{
		dface_t *pFace = &dfaces[i];
		pFace->surfaceFogVolumeID = -1;
		node_t *pNode = dfacenodes[i];
		if ( !pNode )
			continue;

		if ( !( texinfo[pFace->texinfo].flags & SURF_WARP ) )
			continue;

		if ( pNode->planenum != PLANENUM_LEAF )
			continue;

		if ( pNode->diskId < 0 )
			continue;

		short waterID = dleafs[pNode->diskId].leafWaterDataID;
		pFace->surfaceFogVolumeID = waterID;
		if ( dplanes[pFace->planenum].normal.z > 0.0f )
		{
			pFace->texinfo = dleafwaterdata[waterID].surfaceTexInfoID;
		}
	}
}

void EmitWaterVolumesForBSP( dmodel_t *pModel, node_t *headnode )
{
	CUtlVector<node_t *> waterLeaves;
	FindWaterLeaves_r( waterLeaves, headnode, MASK_WATER );

	CUtlVector<waterplane_t> waterPlanes;
	for ( int i = 0; i < waterLeaves.Count(); i++ )
	{
		waterplane_t plane;
		WaterFaceFromLeaf( waterLeaves[i], &plane );
		AddWaterPlaneToList( waterPlanes, plane );
	}

	unsigned int visited[2048];
	memset( visited, 0, sizeof( visited ) );

	CUtlVector<node_t *> groupLeaves;
	for ( int i = 0; i < waterPlanes.Count(); i++ )
	{
		waterplane_t &plane = waterPlanes[i];
		FloodWaterLeaves_r( groupLeaves, plane.pLeaf, plane, visited );
		if ( groupLeaves.Count() == 0 )
			continue;

		int contents = plane.pLeaf->contents;
		watercontrol_t water;
		water.modelIndex = nummodels;
		water.contents = contents;
		water.surfaceNormal = plane.normal;
		water.surfaceDist = plane.dist;
		water.minZ = plane.minZ;
		water.hasSurface = plane.hasSurface;
		water.leafIndex = plane.leafIndex;
		water.unk1 = plane.unk1;
		water.surfaceTexInfo = plane.surfaceTexInfo;
		water.otherLeafIndex = plane.otherLeafIndex;
		water.pLeaf = plane.pLeaf;
		water.firstLeafIndex = g_WaterLeafList.Count();
		water.leafCount = groupLeaves.Count();

		float waterDepth = plane.dist - plane.minZ;
		if ( water.surfaceTexInfo < 0 )
		{
			water.surfaceTexInfo = FindWaterMaterial( plane.pLeaf->brushlist, contents );
		}
		water.depthTexInfo = FindOrCreateWaterDepthMaterial( &texinfo[water.surfaceTexInfo], waterDepth );
		water.leafWaterDataID = FindOrCreateLeafWaterData( water.surfaceDist, water.minZ, water.surfaceTexInfo );

		for ( int j = 0; j < groupLeaves.Count(); j++ )
		{
			g_WaterLeafList.AddToTail( groupLeaves[j]->diskId );
		}
		groupLeaves.RemoveAll();

		g_WaterControlList.AddToTail( water );
	}

	FixupWaterFaceMaterials( pModel );
}

static void FindWaterLeaves_r( CUtlVector<node_t *> &list, node_t *node, int contentsMask )
{
	if ( node->planenum != PLANENUM_LEAF )
	{
		FindWaterLeaves_r( list, node->children[0], contentsMask );
		FindWaterLeaves_r( list, node->children[1], contentsMask );
		return;
	}
	if ( node->contents & contentsMask )
	{
		list.AddToTail( node );
	}
}

CPhysCollisionEntryFluid::CPhysCollisionEntryFluid( CPhysCollide *pCollide, const char *pSurfaceProp, float damping, const Vector &normal, float dist, int nContents )
	: CPhysCollisionEntry( pCollide )
{
	m_surfaceNormal = normal;
	m_surfaceDist = dist;
	m_pSurfaceProp = new char[strlen( pSurfaceProp ) + 1];
	strcpy( m_pSurfaceProp, pSurfaceProp );
	m_contentsMask = nContents;
	m_damping = damping;
}

int RemapSurfaceProp( CUtlVector<int> &table, int surfaceProp )
{
	for ( int i = 0; i < table.Count(); i++ )
	{
		if ( table[i] == surfaceProp )
			return i + 1;
	}
	if ( table.Count() < 126 )
	{
		return table.AddToTail( surfaceProp ) + 1;
	}

	return 0;
}

int RemapWorldMaterial( int materialIndexIn )
{
	return RemapSurfaceProp( g_SurfacePropTable, materialIndexIn );
}
