static ConVar r_studio_validate_vertices( "r_studio_validate_vertices", "1", FCVAR_INTERNAL_USE );
#if defined( _MSC_VER ) && defined( _M_IX86 )
static ConVar r_studio_validate_triangles( "r_studio_validate_triangles", "0", FCVAR_INTERNAL_USE );
#else
static ConVar r_studio_validate_triangles( "r_studio_validate_triangles", "1", FCVAR_INTERNAL_USE );
#endif
static ConVar r_studio_validate_triangles_skip_updated( "r_studio_validate_triangles_skip_updated", "1", FCVAR_INTERNAL_USE );
static ConVar r_studio_validate_triangles_skip_valid_normals( "r_studio_validate_triangles_skip_valid_normals", "1", FCVAR_INTERNAL_USE );
static ConVar r_studio_validate_triangles_skip_valid_tangents( "r_studio_validate_triangles_skip_valid_tangents", "1", FCVAR_INTERNAL_USE );
