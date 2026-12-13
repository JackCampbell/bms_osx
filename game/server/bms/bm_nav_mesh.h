//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa navigation mesh
//
//=============================================================================//

#ifndef BM_NAV_MESH_H
#define BM_NAV_MESH_H
#ifdef _WIN32
#pragma once
#endif

#include "nav_mesh.h"
#include "bm_nav_area.h"

class CBlackMesaNavMesh : public CNavMesh
{
public:
	CBlackMesaNavMesh();
	virtual ~CBlackMesaNavMesh() {}

	virtual CNavArea *CreateArea( void ) const;
	virtual void Update( void );
	virtual unsigned int GetSubVersionNumber( void ) const;
	virtual void CommandNavFloodSelect( const CCommand &args );

	void CollectPlayerBaseAreas( CUtlVector< CBlackMesaNavArea * > &areas ) const;

	CBlackMesaNavArea *GetAttributeArea( void ) const { return m_attributeArea; }

private:
	CBlackMesaNavArea *m_attributeArea;		// area under the cursor while showing game attributes
};

inline CBlackMesaNavMesh *BlackMesaNavMesh( void )
{
	return assert_cast< CBlackMesaNavMesh * >( TheNavMesh );
}

#endif // BM_NAV_MESH_H
