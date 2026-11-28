//========= Copyright Valve Corporation, All rights reserved. ============//
//
// mtlshaders.mm: D3D9 shaders on Metal, and the pipeline / depth-stencil / sampler state caches.
//
// Each D3D9 shader goes through ToGL's own translator (togl/linuxwin/dx9asmtogl2.cpp) with the options
// ToGL uses on this Mac, so every per-shader D3D9 rule ToGL applies is applied here too; the GLSL it
// produces is then rewritten into MSL (glsltomsl.cpp) and compiled asynchronously into its own library.
// Pipelines are built on first use from (shaders, vertex layout, blend, targets, samples, alpha test).
//
//==================================================================================================

#include "mtlinternal.h"
#include "glsltomsl.h"
#include "../togl/linuxwin/dx9asmtogl2.h"
#include "tier0/icommandline.h"
#include "tier1/utlbuffer.h"
#include "tier1/strtools.h"
#include "tier1/fmtstr.h"
#include "filesystem.h"

#include "tier0/memdbgon.h"

MTLBlendFactor MtlBlendFactor( uint8 f );
MTLBlendOperation MtlBlendOp( uint8 op );

static ConVar mtl_dump_shaders( "mtl_dump_shaders", "0", FCVAR_NONE, "tometal: write each shader's GLSL and MSL to <stage>/mtlshaders/" );
static ConVar mtl_pipeline_log_ms( "mtl_pipeline_log_ms", "20", FCVAR_NONE, "tometal: log pipeline builds slower than this many milliseconds" );

static D3DToGL s_translator;
static std::mutex s_translatorMutex;

// ToGL's name-based shader knowledge (dxabstract.cpp), unchanged.
static uint32 CentroidMaskFromName( const char *pName )
{
	if ( !pName )
		return 0;
	if ( V_stristr( pName, "gbbrush_gbuffer_vs" ) || V_stristr( pName, "gbbrush_gbuffer_ps" ) )
		return (0x01 << 3);
	else if ( V_stristr( pName, "gbbrush_linux_vs" ) || V_stristr( pName, "gbbrush_linux_ps" ) ||
		V_stristr( pName, "gbbrush_vs" ) || V_stristr( pName, "gbbrush_ps" ) ||
		V_stristr( pName, "lightmappedcleaned_vs" ) || V_stristr( pName, "lightmappedcleaned_ps" ) ||
		V_stristr( pName, "lightmappedgeneric_vs" ) || V_stristr( pName, "lightmappedgeneric_ps" ) )
		return (0x01 << 2) | (0x01 << 3);
	else if ( V_stristr( pName, "lightmappedreflective_vs" ) || V_stristr( pName, "lightmappedreflective_ps" ) )
		return (0x01 << 6) | (0x01 << 7);
	else if ( V_stristr( pName, "shadow_vs" ) || V_stristr( pName, "shadow_ps" ) )
		return 0x1F;
	else if ( V_stristr( pName, "shatteredglass_vs" ) || V_stristr( pName, "shatteredglass_ps" ) )
		return (0x01 << 2);
	else if ( V_stristr( pName, "water_vs" ) || V_stristr( pName, "water_ps" ) )
		return 0xC0;
	else if ( V_stristr( pName, "worldvertexalpha_vs" ) || V_stristr( pName, "worldvertexalpha_ps" ) ||
		V_stristr( pName, "worldvertextransition_vs" ) || V_stristr( pName, "worldvertextransition_ps" ) )
		return (0x01 << 1);
	return 0;
}

static int ShadowDepthSamplerMaskFromName( const char *pName )
{
	if ( !pName )
		return 0;
	if ( V_stristr( pName, "csmshadowbuffer_ps" ) )
		return (1<<1);
	else if ( V_stristr( pName, "gblight_ps" ) )
		return (1<<3);
	return 0;
}

static uint64 HashString( const std::string &s )
{
	uint64 h = 1469598103934665603ull;
	for ( unsigned char c : s )
		h = ( h ^ c ) * 1099511628211ull;
	return h;
}

static void ParseMetadata( const char *text, CMtlShader *sh )
{
	const char *p;
	int value = 0;
	if ( ( p = strstr( text, "//HIGHWATER-" ) ) && sscanf( p + 12, "%d", &value ) == 1 )
		sh->m_highWater = value;
	if ( ( p = strstr( text, "//HIGHWATERBONE-" ) ) && sscanf( p + 16, "%d", &value ) == 1 )
		sh->m_highWaterBone = value;
	unsigned u = 0;
	if ( ( p = strstr( text, "//SAMPLERMASK-" ) ) && sscanf( p + 14, "%x", &u ) == 1 )
		sh->m_samplerMask = u;
	if ( ( p = strstr( text, "//SAMPLERTYPES-" ) ) && sscanf( p + 15, "%x", &u ) == 1 )
		sh->m_samplerTypes = u;
	if ( ( p = strstr( text, "//FRAGDATAMASK-" ) ) && sscanf( p + 15, "%x", &u ) == 1 )
		sh->m_fragDataMask = u;
	memset( sh->m_attribMap, 0xBB, sizeof( sh->m_attribMap ) );
	if ( ( p = strstr( text, "//ATTRIBMAP-" ) ) )
	{
		p += 12;
		for ( int i = 0; i < 16; i++ )
		{
			const char *item = p + i * 3;
			int v = -1;
			if ( sscanf( item, "%02x", &v ) == 1 && v >= 0 )
				sh->m_attribMap[i] = (uint8)v;
		}
	}
}

static void DumpShader( CMtlShader *sh )
{
	char dir[MAX_PATH];
	V_snprintf( dir, sizeof( dir ), "mtlshaders" );
	g_pFullFileSystem->CreateDirHierarchy( dir, "DEFAULT_WRITE_PATH" );
	char name[MAX_PATH];
	V_snprintf( name, sizeof( name ), "%s/%016llx_%s", dir, sh->m_hash, sh->m_bVertex ? "vs" : "ps" );
	FileHandle_t f = g_pFullFileSystem->Open( CFmtStr( "%s.glsl", name ), "wb", "DEFAULT_WRITE_PATH" );
	if ( f )
	{
		g_pFullFileSystem->Write( sh->m_glsl.c_str(), sh->m_glsl.size(), f );
		g_pFullFileSystem->Close( f );
	}
	f = g_pFullFileSystem->Open( CFmtStr( "%s.metal", name ), "wb", "DEFAULT_WRITE_PATH" );
	if ( f )
	{
		CFmtStr hdr( "// %s %s\n", sh->m_name.c_str(), sh->m_label.c_str() );
		g_pFullFileSystem->Write( hdr.Access(), hdr.Length(), f );
		g_pFullFileSystem->Write( sh->m_msl.c_str(), sh->m_msl.size(), f );
		g_pFullFileSystem->Close( f );
	}
}

// Translate D3D9 bytecode -> GLSL (ToGL) -> MSL, and start the Metal compile.
static CMtlShader *MtlCreateShader( CMtlDevice *dev, const DWORD *pFunction, bool vertex, const char *pShaderName, const char *pDebugLabel )
{
	CMtlShader *sh = new CMtlShader;
	sh->m_bVertex = vertex;
	sh->m_name = pShaderName ? pShaderName : "?";
	sh->m_label = pDebugLabel ? pDebugLabel : "";
	sh->m_centroidMask = CentroidMaskFromName( pShaderName );
	sh->m_shadowSamplerMask = vertex ? 0 : ShadowDepthSamplerMaskFromName( pShaderName );
	if ( pDebugLabel )
		sscanf( pDebugLabel, "%*s %*s %*s %d %*s %d", &sh->m_staticIndex, &sh->m_dynamicIndex );

	// ToGL's options on this Mac: env params; for vertex shaders the z/y fixups (whose lines the MSL
	// rewriter removes: they only emit the gl_Position plumbing) and gl_ClipVertex (native clip vertex
	// mode); GL_ARB_shader_texture_lod. No bone UBO (legacy profile) and no sRGB suffix (gamma writes).
	uint options = D3DToGL_OptionUseEnvParams | D3DToGL_OptionLegacyTextureLOD;
	if ( vertex )
		options |= D3DToGL_OptionDoFixupZ | D3DToGL_OptionDoFixupY | D3DToGL_OptionDoUserClipPlanes;

	CUtlBuffer tempbuf( 3000, vertex ? 500000 : 50000, CUtlBuffer::TEXT_BUFFER );
	tempbuf.EnsureCapacity( vertex ? 500000 : 50000 );
	bool bVertexShader = false;
	int result;
	{
		std::lock_guard<std::mutex> lock( s_translatorMutex );
		result = s_translator.TranslateShader( (uint32 *)pFunction, &tempbuf, &bVertexShader, options,
			vertex ? -1 : sh->m_shadowSamplerMask, sh->m_centroidMask, (char *)pDebugLabel );
	}
	if ( result != DISASM_OK || bVertexShader != vertex )
	{
		Warning( "tometal: translation failed for %s %s\n", sh->m_name.c_str(), sh->m_label.c_str() );
		delete sh;
		return nullptr;
	}
	sh->m_glsl = (const char *)tempbuf.Base();
	ParseMetadata( sh->m_glsl.c_str(), sh );

	std::string error;
	MSLShaderInfo info;
	if ( !GLSLToMSL( sh->m_glsl, vertex, &sh->m_msl, &error, &info ) )
	{
		Warning( "tometal: MSL rewrite failed for %s %s: %s\n", sh->m_name.c_str(), sh->m_label.c_str(), error.c_str() );
		delete sh;
		return nullptr;
	}
	sh->m_attribMask = info.attribMask;
	sh->m_bWritesDepth = info.writesDepth;
	sh->m_bUsesClip = info.usesClip;
	if ( !vertex )
		sh->m_fragDataMask = info.fragDataMask;
	sh->m_hash = HashString( sh->m_msl );

	if ( mtl_dump_shaders.GetBool() )
		DumpShader( sh );

	// Compile on the Metal compiler service; pipelines wait for it if they need the function first.
	MTLCompileOptions *opts = [MTLCompileOptions new];
	opts.preserveInvariance = YES;
	sh->m_compileMutex.lock();
	NSString *src = [NSString stringWithUTF8String:sh->m_msl.c_str()];
	CMtlShader *shp = sh;
	[dev->m_device newLibraryWithSource:src options:opts completionHandler:^( id<MTLLibrary> lib, NSError *err )
	{
		if ( !lib )
		{
			shp->m_bCompileFailed = true;
			Warning( "tometal: MSL compile failed for %s %s:\n%s\n", shp->m_name.c_str(), shp->m_label.c_str(), [[err localizedDescription] UTF8String] );
		}
		else
		{
			shp->m_library = lib;
			if ( shp->m_bVertex )
				shp->m_fn = [lib newFunctionWithName:@"togl_main"];
		}
		shp->m_compileMutex.unlock();
	}];
	return sh;
}

bool MtlCompileShader( CMtlDevice *dev, CMtlShader *shader )
{
	// Wait for the asynchronous compile started at creation.
	shader->m_compileMutex.lock();
	shader->m_compileMutex.unlock();
	return shader->m_library != nil;
}

static id<MTLFunction> FragmentFunction( CMtlShader *ps, bool alphaTest )
{
	id<MTLFunction> __strong &fn = alphaTest ? ps->m_fnAlphaTest : ps->m_fn;
	if ( !fn && ps->m_library )
	{
		MTLFunctionConstantValues *cv = [MTLFunctionConstantValues new];
		bool v = alphaTest;
		[cv setConstantValue:&v type:MTLDataTypeBool atIndex:0];
		NSError *err = nil;
		fn = [ps->m_library newFunctionWithName:@"togl_main" constantValues:cv error:&err];
		if ( !fn )
			Warning( "tometal: fragment function %s: %s\n", ps->m_name.c_str(), [[err localizedDescription] UTF8String] );
	}
	return fn;
}

// ToGL's vertex element types (CreateVertexDeclaration): D3DCOLOR is four unsigned bytes in memory
// order, normalized (not swizzled to RGBA); UBYTE4 unnormalized; SHORT2 unnormalized.
static MTLVertexFormat DeclTypeToMtl( BYTE type )
{
	switch ( type )
	{
		case D3DDECLTYPE_FLOAT1:	return MTLVertexFormatFloat;
		case D3DDECLTYPE_FLOAT2:	return MTLVertexFormatFloat2;
		case D3DDECLTYPE_FLOAT3:	return MTLVertexFormatFloat3;
		case D3DDECLTYPE_FLOAT4:	return MTLVertexFormatFloat4;
		case D3DDECLTYPE_D3DCOLOR:	return MTLVertexFormatUChar4Normalized;
		case D3DDECLTYPE_UBYTE4N:	return MTLVertexFormatUChar4Normalized;
		case D3DDECLTYPE_UBYTE4:	return MTLVertexFormatUChar4;
		case D3DDECLTYPE_SHORT2:	return MTLVertexFormatShort2;
		default:					return MTLVertexFormatInvalid;
	}
}

id<MTLRenderPipelineState> CMtlDevice::GetPipeline( const MtlPipelineKey &key, CMtlShader *vs, CMtlShader *ps, IDirect3DVertexDeclaration9 *decl )
{
	{
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		auto it = m_pipelines.find( key );
		if ( it != m_pipelines.end() )
			return it->second;
	}
	const double t0 = Plat_FloatTime();
	if ( !MtlCompileShader( this, vs ) || !MtlCompileShader( this, ps ) )
	{
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		m_pipelines[key] = nil;
		return nil;
	}

	MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
	desc.vertexFunction = vs->m_fn;
	desc.fragmentFunction = FragmentFunction( ps, key.alphaTest != 0 );

	MTLVertexDescriptor *vd = [MTLVertexDescriptor vertexDescriptor];
	bool needZero = false;
	for ( int a = 0; a < 16; a++ )
	{
		if ( !( vs->m_attribMask & ( 1u << a ) ) )
			continue;
		const uint8 usage = vs->m_attribMap[a];
		const uint8 idx = ( decl && usage != 0xBB ) ? decl->m_VertexAttribDescToStreamIndex[usage] : 0xFF;
		MTLVertexFormat fmt = MTLVertexFormatInvalid;
		const D3DVERTEXELEMENT9 *e = ( idx != 0xFF ) ? &decl->m_elements[idx] : nullptr;
		if ( e )
			fmt = DeclTypeToMtl( e->Type );
		if ( e && fmt != MTLVertexFormatInvalid && key.strides[e->Stream] > 0 )
		{
			vd.attributes[a].format = fmt;
			vd.attributes[a].offset = e->Offset;
			vd.attributes[a].bufferIndex = kMtlBufStream0 + e->Stream;
			vd.layouts[kMtlBufStream0 + e->Stream].stride = key.strides[e->Stream];
			vd.layouts[kMtlBufStream0 + e->Stream].stepFunction = MTLVertexStepFunctionPerVertex;
		}
		else
		{
			// ToGL disables the GL attribute array: the shader reads GL's current value (0,0,0,1).
			vd.attributes[a].format = MTLVertexFormatFloat4;
			vd.attributes[a].offset = 0;
			vd.attributes[a].bufferIndex = kMtlBufZeroAttrib;
			needZero = true;
		}
	}
	if ( needZero )
	{
		vd.layouts[kMtlBufZeroAttrib].stride = 16;
		vd.layouts[kMtlBufZeroAttrib].stepFunction = MTLVertexStepFunctionConstant;
		vd.layouts[kMtlBufZeroAttrib].stepRate = 0;
	}
	desc.vertexDescriptor = vd;

	for ( int i = 0; i < 4; i++ )
	{
		if ( !key.colorFormats[i] )
			continue;
		MTLRenderPipelineColorAttachmentDescriptor *ca = desc.colorAttachments[i];
		ca.pixelFormat = (MTLPixelFormat)key.colorFormats[i];
		// glDrawBuffers lists only the outputs the pixel shader writes: the others keep their contents.
		const bool written = ( ps->m_fragDataMask & ( 1u << i ) ) || ( !ps->m_fragDataMask && i == 0 );
		const uint8 m = written ? key.writeMask[i] : 0;
		ca.writeMask = ( ( m & D3DCOLORWRITEENABLE_RED ) ? MTLColorWriteMaskRed : 0 ) | ( ( m & D3DCOLORWRITEENABLE_GREEN ) ? MTLColorWriteMaskGreen : 0 ) |
			( ( m & D3DCOLORWRITEENABLE_BLUE ) ? MTLColorWriteMaskBlue : 0 ) | ( ( m & D3DCOLORWRITEENABLE_ALPHA ) ? MTLColorWriteMaskAlpha : 0 );
		if ( key.blendEnable )
		{
			ca.blendingEnabled = YES;
			ca.sourceRGBBlendFactor = MtlBlendFactor( key.srcRGB );
			ca.destinationRGBBlendFactor = MtlBlendFactor( key.dstRGB );
			ca.rgbBlendOperation = MtlBlendOp( key.opRGB );
			ca.sourceAlphaBlendFactor = MtlBlendFactor( key.srcA );
			ca.destinationAlphaBlendFactor = MtlBlendFactor( key.dstA );
			ca.alphaBlendOperation = MtlBlendOp( key.opA );
		}
	}
	desc.depthAttachmentPixelFormat = (MTLPixelFormat)key.depthFormat;
	desc.stencilAttachmentPixelFormat = (MTLPixelFormat)key.stencilFormat;
	desc.rasterSampleCount = key.samples;
	desc.alphaToCoverageEnabled = key.alphaToCoverage ? YES : NO;

	NSError *err = nil;
	id<MTLRenderPipelineState> pso = desc.fragmentFunction ? [m_device newRenderPipelineStateWithDescriptor:desc error:&err] : nil;
	const double ms = ( Plat_FloatTime() - t0 ) * 1000.0;
	if ( !pso )
		Warning( "tometal: pipeline %s + %s failed: %s\n", vs->m_name.c_str(), ps->m_name.c_str(), err ? [[err localizedDescription] UTF8String] : "no function" );
	m_statPipelinesBuilt++;
	m_statPipelineMs += ms;
	m_statWorstPipelineMs = MAX( m_statWorstPipelineMs, ms );
	if ( ms > mtl_pipeline_log_ms.GetFloat() || mtl_debug.GetInt() )
		MtlLog( "pipeline %u: %s %s + %s %s, %.1f ms\n", m_statPipelinesBuilt, vs->m_name.c_str(), vs->m_label.c_str(), ps->m_name.c_str(), ps->m_label.c_str(), ms );

	std::lock_guard<std::mutex> lock( m_pipelineMutex );
	m_pipelines[key] = pso;
	return pso;
}

id<MTLDepthStencilState> CMtlDevice::GetDepthStencil( const MtlDepthStencilKey &k )
{
	auto it = m_depthStencils.find( k );
	if ( it != m_depthStencils.end() )
		return it->second;
	MTLDepthStencilDescriptor *d = [MTLDepthStencilDescriptor new];
	d.depthCompareFunction = k.depthEnable ? ( (MTLCompareFunction[]){ MTLCompareFunctionAlways, MTLCompareFunctionNever, MTLCompareFunctionLess,
		MTLCompareFunctionEqual, MTLCompareFunctionLessEqual, MTLCompareFunctionGreater, MTLCompareFunctionNotEqual, MTLCompareFunctionGreaterEqual,
		MTLCompareFunctionAlways } )[MIN( (int)k.depthFunc, 8 )] : MTLCompareFunctionAlways;
	// GL: depth writes happen only with the depth test enabled.
	d.depthWriteEnabled = ( k.depthEnable && k.depthWrite ) ? YES : NO;
	if ( k.stencilEnable )
	{
		MTLStencilDescriptor *s = [MTLStencilDescriptor new];
		static const MTLStencilOperation ops[] = { MTLStencilOperationKeep, MTLStencilOperationKeep, MTLStencilOperationZero, MTLStencilOperationReplace,
			MTLStencilOperationIncrementClamp, MTLStencilOperationDecrementClamp, MTLStencilOperationInvert, MTLStencilOperationIncrementWrap, MTLStencilOperationDecrementWrap };
		static const MTLCompareFunction cmps[] = { MTLCompareFunctionAlways, MTLCompareFunctionNever, MTLCompareFunctionLess, MTLCompareFunctionEqual,
			MTLCompareFunctionLessEqual, MTLCompareFunctionGreater, MTLCompareFunctionNotEqual, MTLCompareFunctionGreaterEqual, MTLCompareFunctionAlways };
		s.stencilFailureOperation = ops[MIN( (int)k.sfail, 8 )];
		s.depthFailureOperation = ops[MIN( (int)k.zfail, 8 )];
		s.depthStencilPassOperation = ops[MIN( (int)k.pass, 8 )];
		s.stencilCompareFunction = cmps[MIN( (int)k.func, 8 )];
		s.readMask = k.readMask & 0xFF;
		s.writeMask = k.writeMask & 0xFF;
		d.frontFaceStencil = s;
		d.backFaceStencil = s;
	}
	id<MTLDepthStencilState> ds = [m_device newDepthStencilStateWithDescriptor:d];
	m_depthStencils[k] = ds;
	return ds;
}

id<MTLSamplerState> CMtlDevice::GetSampler( const MtlSamplerKey &k )
{
	auto it = m_samplers.find( k );
	if ( it != m_samplers.end() )
		return it->second;
	MTLSamplerDescriptor *d = [MTLSamplerDescriptor new];
	// ToGL's D3DTEXTUREADDRESS values (dxabstract_types.h): WRAP 0, CLAMP 1, BORDER 2.
	auto addr = []( uint8 a ) -> MTLSamplerAddressMode
	{
		switch ( a )
		{
			case D3DTADDRESS_WRAP:		return MTLSamplerAddressModeRepeat;
			case D3DTADDRESS_CLAMP:		return MTLSamplerAddressModeClampToEdge;
			case D3DTADDRESS_BORDER:	return MTLSamplerAddressModeClampToBorderColor;
			default:					return MTLSamplerAddressModeRepeat;
		}
	};
	d.sAddressMode = addr( k.addrU );
	d.tAddressMode = addr( k.addrV );
	d.rAddressMode = addr( k.addrW );
	// ToGL's dxtogl_minFilter / dxtogl_magFilter tables: NONE and POINT are nearest, LINEAR and ANISOTROPIC linear.
	d.minFilter = ( k.minF >= D3DTEXF_LINEAR ) ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
	d.magFilter = ( k.magF >= D3DTEXF_LINEAR ) ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
	d.mipFilter = ( k.mipF == D3DTEXF_NONE ) ? MTLSamplerMipFilterNotMipmapped : ( k.mipF == D3DTEXF_POINT ? MTLSamplerMipFilterNearest : MTLSamplerMipFilterLinear );
	// GL_TEXTURE_MAX_ANISOTROPY_EXT is set from D3DSAMP_MAXANISOTROPY whatever the filter (Metal needs linear for it).
	d.maxAnisotropy = ( d.minFilter == MTLSamplerMinMagFilterLinear && d.mipFilter != MTLSamplerMipFilterNotMipmapped ) ? MAX( 1, (int)k.aniso ) : 1;
	d.lodMinClamp = k.maxMip;		// D3DSAMP_MAXMIPLEVEL -> GL_TEXTURE_MIN_LOD
	d.borderColor = ( k.border == 2 ) ? MTLSamplerBorderColorOpaqueWhite : ( k.border == 1 ? MTLSamplerBorderColorOpaqueBlack : MTLSamplerBorderColorTransparentBlack );
	if ( k.compare )
		d.compareFunction = MTLCompareFunctionLessEqual;	// ToGL: GL_TEXTURE_COMPARE_FUNC GL_LEQUAL
	id<MTLSamplerState> s = [m_device newSamplerStateWithDescriptor:d];
	m_samplers[k] = s;
	return s;
}

// ================================================================================================
// IDirect3DDevice9 shader methods
// ================================================================================================

HRESULT IDirect3DDevice9::CreatePixelShader( CONST DWORD* pFunction, IDirect3DPixelShader9** ppShader, const char *pShaderName, char *pDebugLabel, const uint32 *pCentroidMask )
{
	*ppShader = NULL;
	CMtlShader *sh = MtlCreateShader( m_mtl, (const DWORD *)pFunction, false, pShaderName, pDebugLabel );
	if ( !sh )
		return D3DERR_INVALIDCALL;
	IDirect3DPixelShader9 *ps = new IDirect3DPixelShader9;
	ps->m_restype = (D3DRESOURCETYPE)0;
	ps->m_device = this;
	ps->m_shader = sh;
	ps->m_pixHighWater = sh->m_highWater;
	ps->m_pixSamplerMask = sh->m_samplerMask;
	ps->m_pixSamplerTypes = sh->m_samplerTypes;
	ps->m_pixFragDataMask = sh->m_fragDataMask;
	*ppShader = ps;
	return S_OK;
}

IDirect3DPixelShader9::~IDirect3DPixelShader9()
{
	if ( m_device )
	{
		m_device->ReleasedPixelShader( this );
		if ( m_shader )
		{
			MtlCompileShader( m_device->Mtl(), m_shader );	// let an in-flight compile finish first
			delete m_shader;
			m_shader = NULL;
		}
	}
}

HRESULT IDirect3DDevice9::CreateVertexShader( CONST DWORD* pFunction, IDirect3DVertexShader9** ppShader, const char *pShaderName, char *pDebugLabel )
{
	*ppShader = NULL;
	CMtlShader *sh = MtlCreateShader( m_mtl, (const DWORD *)pFunction, true, pShaderName, pDebugLabel );
	if ( !sh )
		return D3DERR_INVALIDCALL;
	IDirect3DVertexShader9 *vs = new IDirect3DVertexShader9;
	vs->m_restype = (D3DRESOURCETYPE)0;
	vs->m_device = this;
	vs->m_shader = sh;
	vs->m_vtxHighWater = sh->m_highWater;
	vs->m_vtxHighWaterBone = sh->m_highWaterBone;
	memcpy( vs->m_vtxAttribMap, sh->m_attribMap, sizeof( vs->m_vtxAttribMap ) );
	uint maxAttr = 0;
	for ( int i = 0; i < 16; i++ )
		if ( sh->m_attribMap[i] != 0xBB )
			maxAttr = i;
	vs->m_maxVertexAttrs = maxAttr + 1;
	*ppShader = vs;
	return S_OK;
}

IDirect3DVertexShader9::~IDirect3DVertexShader9()
{
	if ( m_device )
	{
		m_device->ReleasedVertexShader( this );
		if ( m_shader )
		{
			MtlCompileShader( m_device->Mtl(), m_shader );
			delete m_shader;
			m_shader = NULL;
		}
	}
}

HRESULT IDirect3DDevice9::LinkShaderPair( IDirect3DVertexShader9* vs, IDirect3DPixelShader9* ps )
{
	// ToGL links the GLSL pair here. The Metal libraries compile on their own; make sure they did.
	if ( !vs || !ps || !vs->m_shader || !ps->m_shader )
		return D3DERR_INVALIDCALL;
	return ( MtlCompileShader( m_mtl, vs->m_shader ) && MtlCompileShader( m_mtl, ps->m_shader ) ) ? S_OK : D3DERR_INVALIDCALL;
}

HRESULT IDirect3DDevice9::WarmShaderPair( IDirect3DVertexShader9 *vs, IDirect3DPixelShader9 *ps, const char *drawState, bool background )
{
	return LinkShaderPair( vs, ps );
}

bool IDirect3DDevice9::CanStartShaderPreloadWorker() const { return false; }
bool IDirect3DDevice9::StartShaderPreloadWorker() { return false; }
bool IDirect3DDevice9::ShaderPreloadWorkerHasCapacity() { return true; }
bool IDirect3DDevice9::ShaderPreloadWorkerHasWork() const { return false; }
int IDirect3DDevice9::CollectShaderPreloadWorker() { return 0; }
void IDirect3DDevice9::StopShaderPreloadWorker() {}

HRESULT IDirect3DDevice9::ValidateShaderPair( IDirect3DVertexShader9* vs, IDirect3DPixelShader9* ps )
{
	return LinkShaderPair( vs, ps );
}

HRESULT IDirect3DDevice9::QueryShaderPair( int index, GLMShaderPairInfo *infoOut )
{
	// The GL program cache has no Metal equivalent to report; shaderapi's glshaders.cfg autosave is
	// switched off under -metal (mtlinterop.mm) so the GL path's cache file is left as it is.
	memset( infoOut, 0, sizeof( *infoOut ) );
	infoOut->m_status = -1;
	return S_OK;
}
