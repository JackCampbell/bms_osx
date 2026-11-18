#include "cbase.h"
#include "bm_nav_mesh.h"
static_assert( sizeof( CBlackMesaNavArea ) - sizeof( CNavArea ) == 392 - 352, "area tail" );
static_assert( sizeof( CBlackMesaNavMesh ) - sizeof( CNavMesh ) == 4, "mesh tail" );
