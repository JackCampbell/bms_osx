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

IPhysicsCollision *physcollision = NULL;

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
	header.solidCount = 1;
	header.checkSum = 0;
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

static void DumpCollideFileName( const char *pName, int modelIndex, CTextBuffer *pText, CPhysCollide *pCollide )
{
	char tmp[128];
	sprintf( tmp, "%s%03d.phy", pName, modelIndex );
	DumpCollideToPhy( pCollide, pText, tmp );
	sprintf( tmp, "%s%03d.txt", pName, modelIndex );
	DumpCollideToGlView( pCollide, tmp );
}

class CPhysCollisionEntry
{
public:
	CPhysCollisionEntry( CPhysCollide *pCollide ) : m_pCollide( pCollide ) {}
	virtual void WriteToTextBuffer( CTextBuffer *pText, int modelIndex, int collideIndex ) = 0;
	virtual void DumpCollide( CTextBuffer *pText, int modelIndex, int dataNumber ) = 0;

	CPhysCollide *m_pCollide;
};

class CPhysCollisionEntryFluid : public CPhysCollisionEntry
{
public:
	CPhysCollisionEntryFluid( CPhysCollide *pCollide ) : CPhysCollisionEntry( pCollide ) {}
	virtual void WriteToTextBuffer( CTextBuffer * /*pText*/, int /*modelIndex*/, int /*collideIndex*/ ) {}
	virtual void DumpCollide( CTextBuffer *pText, int modelIndex, int dataNumber )
	{
		char tmp[128];
		sprintf( tmp, "water%02d", dataNumber );
		DumpCollideFileName( tmp, modelIndex, pText, m_pCollide );
	}
};

class CPhysCollisionEntrySolid : public CPhysCollisionEntry
{
public:
	CPhysCollisionEntrySolid( CPhysCollide *pCollide ) : CPhysCollisionEntry( pCollide ) {}
	virtual void WriteToTextBuffer( CTextBuffer * /*pText*/, int /*modelIndex*/, int /*collideIndex*/ ) {}
	virtual void DumpCollide( CTextBuffer *pText, int modelIndex, int /*dataNumber*/ )
	{
		DumpCollideFileName( "collide", modelIndex, pText, m_pCollide );
	}
};

class CPhysCollisionEntryStaticMesh : public CPhysCollisionEntry
{
public:
	CPhysCollisionEntryStaticMesh( CPhysCollide *pCollide ) : CPhysCollisionEntry( pCollide ) {}
	virtual void WriteToTextBuffer( CTextBuffer * /*pText*/, int /*modelIndex*/, int /*collideIndex*/ ) {}
	virtual void DumpCollide( CTextBuffer *pText, int modelIndex, int dataNumber )
	{
		char tmp[128];
		sprintf( tmp, "mesh%02d", dataNumber );
		DumpCollideFileName( tmp, modelIndex, pText, m_pCollide );
	}
};

class CPhysCollisionEntryStaticSolid : public CPhysCollisionEntry
{
public:
	CPhysCollisionEntryStaticSolid( CPhysCollide *pCollide ) : CPhysCollisionEntry( pCollide ) {}
	virtual void WriteToTextBuffer( CTextBuffer * /*pText*/, int /*modelIndex*/, int /*collideIndex*/ ) {}
	virtual void DumpCollide( CTextBuffer *pText, int modelIndex, int dataNumber )
	{
		char tmp[128];
		sprintf( tmp, "static%02d", dataNumber );
		DumpCollideFileName( tmp, modelIndex, pText, m_pCollide );
	}
};

void EmitPhysCollision()
{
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

	if ( !g_bNoVirtualMesh && Disp_HasPower4Displacements() )
	{
		Warning( "WARNING: Map using power 4 displacements, terrain physics cannot be compressed, map will need additional memory and CPU.\n" );
		g_bNoVirtualMesh = true;
	}

	if ( !g_bNoVirtualMesh && physcollision->SupportsVirtualMesh() )
	{
		Disp_BuildVirtualMesh( MASK_SOLID );
	}
}

void EmitWaterVolumesForBSP( dmodel_t * /*pModel*/, node_t * /*headnode*/ )
{
}
