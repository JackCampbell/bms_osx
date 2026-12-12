// MSVC x86 pools the class names before the BSP field names. Both the map
// and its name holder use the same array. The final name and the empty
// string share a word in vbspinfo, so let the compiler align each array.
#define BSP_NAME( type ) static const char s_BSPName_##type[] = #type;
BSP_NAME( DetailObjectDictLump_t )
BSP_NAME( texinfo_t )
BSP_NAME( DetailObjectLump_t )
BSP_NAME( dtexdata_t )
BSP_NAME( swapcollideheader_t )
BSP_NAME( dworldlight_t )
BSP_NAME( swapcompactsurfaceheader_t )
BSP_NAME( DetailSpriteDictLump_t )
BSP_NAME( ddispinfo_t )
BSP_NAME( swapmoppsurfaceheader_t )
BSP_NAME( dleafwaterdata_t )
BSP_NAME( DetailPropLightstylesLump_t )
BSP_NAME( MeshHeader_t )
BSP_NAME( CDispNeighbor )
BSP_NAME( doccluderdata_t )
BSP_NAME( CDispCornerNeighbors )
BSP_NAME( FileHeader_t )
BSP_NAME( doccluderpolydata_t )
BSP_NAME( CDispSubNeighbor )
BSP_NAME( dcubemapsample_t )
BSP_NAME( CDispVert )
BSP_NAME( doverlay_t )
BSP_NAME( CDispTri )
BSP_NAME( CDispMultiBlend )
BSP_NAME( dwateroverlay_t )
BSP_NAME( CFaceMacroTextureInfo )
BSP_NAME( doverlayfade_t )
BSP_NAME( dprimitive_t )
BSP_NAME( dgamelumpheader_t )
BSP_NAME( dprimvert_t )
BSP_NAME( dheader_t )
BSP_NAME( dgamelump_t )
BSP_NAME( dface_t )
BSP_NAME( lump_t )
BSP_NAME( StaticPropDictLump_t )
BSP_NAME( StaticPropLump_t )
BSP_NAME( dflagslump_t )
BSP_NAME( dfaceid_t )
BSP_NAME( dplane_t )
BSP_NAME( dbrush_t )
BSP_NAME( dleaf_version_0_t )
BSP_NAME( StaticPropLumpV4_t )
BSP_NAME( dbrushside_t )
BSP_NAME( dedge_t )
BSP_NAME( dleaf_t )
BSP_NAME( StaticPropLumpV5_t )
BSP_NAME( dmodel_t )
BSP_NAME( CompressedLightCube )
BSP_NAME( StaticPropLumpV6_t )
BSP_NAME( dphysmodel_t )
BSP_NAME( dleafambientindex_t )
BSP_NAME( dphysdisp_t )
BSP_NAME( dleafambientlighting_t )
BSP_NAME( StaticPropLumpV7_t )
BSP_NAME( darea_t )
BSP_NAME( dvertex_t )
BSP_NAME( dareaportal_t )
BSP_NAME( dnode_t )
BSP_NAME( StaticPropLeafLump_t )
BSP_NAME( dworldlight_version0_t )
#undef BSP_NAME

#undef BEGIN_BYTESWAP_DATADESC
#undef BEGIN_BYTESWAP_DATADESC_
#define BEGIN_BSP_MAP( type ) \
	BEGIN_DATADESC_GUTS_NAMED( type, ( s_BSPName_##type ) ) \
	BEGIN_DATADESC_FIELDS( type, type::m_DataMap )
#define BEGIN_BYTESWAP_DATADESC( type ) \
	datamap_t type::m_DataMap = { 0, 0, s_BSPName_##type, NULL }; \
	datamap_t *type::GetBaseMap() { return NULL; } \
	BEGIN_BSP_MAP( type )
#define BEGIN_BYTESWAP_DATADESC_( type, base ) \
	datamap_t type::m_DataMap = { 0, 0, s_BSPName_##type, NULL }; \
	datamap_t *type::GetBaseMap() { return &base::m_DataMap; } \
	BEGIN_BSP_MAP( type )
