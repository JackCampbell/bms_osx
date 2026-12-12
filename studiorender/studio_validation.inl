#if defined( __linux__ ) && defined( __i386__ ) && __GNUC__ == 4 && __GNUC_MINOR__ == 8
// Scout gives the validation variables external linkage within the library.
#define STUDIO_VALIDATION_LINKAGE
#else
#define STUDIO_VALIDATION_LINKAGE static
#endif

STUDIO_VALIDATION_LINKAGE ConVar r_studio_validate_vertices( "r_studio_validate_vertices", "1", FCVAR_INTERNAL_USE );
#if defined( _MSC_VER ) && defined( _M_IX86 )
STUDIO_VALIDATION_LINKAGE ConVar r_studio_validate_triangles( "r_studio_validate_triangles", "0", FCVAR_INTERNAL_USE );
#else
STUDIO_VALIDATION_LINKAGE ConVar r_studio_validate_triangles( "r_studio_validate_triangles", "1", FCVAR_INTERNAL_USE );
#endif
STUDIO_VALIDATION_LINKAGE ConVar r_studio_validate_triangles_skip_updated( "r_studio_validate_triangles_skip_updated", "1", FCVAR_INTERNAL_USE );
STUDIO_VALIDATION_LINKAGE ConVar r_studio_validate_triangles_skip_valid_normals( "r_studio_validate_triangles_skip_valid_normals", "1", FCVAR_INTERNAL_USE );
STUDIO_VALIDATION_LINKAGE ConVar r_studio_validate_triangles_skip_valid_tangents( "r_studio_validate_triangles_skip_valid_tangents", "1", FCVAR_INTERNAL_USE );

#undef STUDIO_VALIDATION_LINKAGE
