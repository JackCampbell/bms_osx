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

// The writable maps have a different order from the names. The reader
// switches the three active lighting pointers together in SetHDRMode.
#define BSP_READER_DATA( MAP, POINTER ) \
	MAP( dleafwaterdata_t ) \
	MAP( swapcollideheader_t ) \
	MAP( CFaceMacroTextureInfo ) \
	MAP( swapcompactsurfaceheader_t ) \
	POINTER( CUtlVector<byte>, lightData, &dlightdataLDR ) \
	MAP( dworldlight_version0_t ) \
	MAP( swapmoppsurfaceheader_t ) \
	MAP( dworldlight_t ) \
	MAP( dcubemapsample_t ) \
	MAP( doverlay_t ) \
	MAP( doverlayfade_t ) \
	MAP( dwateroverlay_t ) \
	MAP( lump_t ) \
	MAP( dheader_t ) \
	MAP( dflagslump_t ) \
	MAP( dgamelumpheader_t ) \
	MAP( dgamelump_t ) \
	MAP( dmodel_t ) \
	MAP( dphysmodel_t ) \
	MAP( dphysdisp_t ) \
	MAP( dvertex_t ) \
	MAP( dplane_t ) \
	MAP( dnode_t ) \
	MAP( texinfo_t ) \
	MAP( dtexdata_t ) \
	MAP( doccluderdata_t ) \
	MAP( doccluderpolydata_t ) \
	MAP( CDispSubNeighbor ) \
	MAP( CDispNeighbor ) \
	MAP( CDispCornerNeighbors ) \
	MAP( CDispVert ) \
	MAP( CDispTri ) \
	MAP( CDispMultiBlend ) \
	MAP( ddispinfo_t ) \
	MAP( DetailObjectDictLump_t ) \
	MAP( dedge_t ) \
	MAP( DetailSpriteDictLump_t ) \
	MAP( dprimitive_t ) \
	MAP( DetailObjectLump_t ) \
	MAP( dprimvert_t ) \
	MAP( dface_t ) \
	MAP( DetailPropLightstylesLump_t ) \
	MAP( StaticPropDictLump_t ) \
	MAP( StaticPropLumpV4_t ) \
	MAP( dfaceid_t ) \
	MAP( dleaf_version_0_t ) \
	MAP( StaticPropLumpV5_t ) \
	MAP( StaticPropLumpV6_t ) \
	MAP( dleaf_t ) \
	MAP( StaticPropLumpV7_t ) \
	MAP( dleafambientlighting_t ) \
	MAP( StaticPropLump_t ) \
	MAP( dleafambientindex_t ) \
	MAP( MeshHeader_t ) \
	MAP( dbrushside_t ) \
	POINTER( int, lightCount, &numworldlightsLDR ) \
	POINTER( dworldlight_t, lights, dworldlightsLDR ) \
	MAP( FileHeader_t ) \
	MAP( dbrush_t ) \
	MAP( StaticPropLeafLump_t ) \
	MAP( dareaportal_t ) \
	MAP( CompressedLightCube ) \
	MAP( darea_t )

struct BSPReaderData
{
#define DECLARE_MAP( type ) datamap_t map_##type;
#define DECLARE_POINTER( type, name, initial ) type *name;
	BSP_READER_DATA( DECLARE_MAP, DECLARE_POINTER )
#undef DECLARE_POINTER
#undef DECLARE_MAP
};

extern dworldlight_t dworldlightsLDR[MAX_MAP_WORLDLIGHTS];
static BSPReaderData s_BSPReader =
{
#define INIT_MAP( type ) { 0, 0, s_BSPName_##type, NULL },
#define INIT_POINTER( type, name, initial ) initial,
	BSP_READER_DATA( INIT_MAP, INIT_POINTER )
#undef INIT_POINTER
#undef INIT_MAP
};
#undef BSP_READER_DATA

// Use the records directly when initializing fields and swapping lumps.
// MSVC otherwise emits an extra pointer and load for each class reference.
#undef BEGIN_BYTESWAP_DATADESC
#undef BEGIN_BYTESWAP_DATADESC_
#undef END_BYTESWAP_DATADESC
#define BEGIN_BSP_MAP( type ) \
	inline datamap_t *GetByteswapMap( type * ) { return &s_BSPReader.map_##type; } \
	datamap_t &type::m_DataMap = s_BSPReader.map_##type; \
	BEGIN_DATADESC_GUTS_NAMED( type, ( s_BSPName_##type ) ) \
		datamap_t &dataMap = s_BSPReader.map_##type; \
		BEGIN_DATADESC_FIELDS( type, dataMap )
#define BEGIN_BYTESWAP_DATADESC( type ) \
	datamap_t *type::GetBaseMap() { return NULL; } \
	BEGIN_BSP_MAP( type )
#define BEGIN_BYTESWAP_DATADESC_( type, base ) \
	datamap_t *type::GetBaseMap() { return &s_BSPReader.map_##base; } \
	BEGIN_BSP_MAP( type )
#define END_BYTESWAP_DATADESC() END_DATADESC_FIELDS( dataMap )
#define DEFINE_BSP_EMBEDDED( name, type ) DEFINE_EMBEDDED_MAP( name, #name, s_BSPReader.map_##type )
#define DEFINE_BSP_ARRAY( name, type, count ) DEFINE_EMBEDDED_ARRAY_MAP( name, #name, count, s_BSPReader.map_##type )
