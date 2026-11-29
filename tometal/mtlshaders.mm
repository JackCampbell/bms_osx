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
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/stat.h>

#include "tier0/memdbgon.h"

MTLBlendFactor MtlBlendFactor( uint8 f, bool rgbOnlyTarget );
MTLBlendOperation MtlBlendOp( uint8 op );

static ConVar mtl_dump_shaders( "mtl_dump_shaders", "0", FCVAR_NONE, "tometal: write each shader's GLSL and MSL to <stage>/mtlshaders/" );
static ConVar mtl_pipeline_log_ms( "mtl_pipeline_log_ms", "20", FCVAR_NONE, "tometal: log pipeline builds slower than this many milliseconds" );
static ConVar mtl_async_pipelines( "mtl_async_pipelines", "1", FCVAR_NONE, "tometal: a pipeline the render thread does not have yet: 1 = built in the background, the draws that need it skipped until it is ready (no frame waits for the compiler); 0 = built on the render thread, the frame waiting for it" );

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
static CMtlShader *MtlCreateShaderImpl( CMtlDevice *dev, const DWORD *pFunction, bool vertex, const char *pShaderName, const char *pDebugLabel );

// Where shader creation time goes (render thread), logged every 1000 shaders.
static uint64 s_phaseUs[4];		// ToGL translation, MSL rewrite, dump, library lookup / compile submit
static uint s_phaseShaders;
static inline uint64 PhaseNowUs() { return (uint64)( Plat_FloatTime() * 1e6 ); }

std::atomic<int64> g_mtlShaderTextBytes{ 0 };	// shader source text freed after creation (mtl_stats)

static CMtlShader *MtlCreateShader( CMtlDevice *dev, const DWORD *pFunction, bool vertex, const char *pShaderName, const char *pDebugLabel )
{
	const double t0 = Plat_FloatTime();
	CMtlShader *sh;
	@autoreleasepool		// shaderapi's preload worker makes shaders on a thread with no pool of its own
	{
		sh = MtlCreateShaderImpl( dev, pFunction, vertex, pShaderName, pDebugLabel );
	}
	if ( sh )
	{
		// The GLSL and MSL text (about 25 KB a shader, thousands of shaders) is only needed to make the shader:
		// the metadata is parsed, the hash taken, the compile has its own copy, dumps are written.
		g_mtlShaderTextBytes += (int64)( sh->m_glsl.capacity() + sh->m_msl.capacity() );
		std::string().swap( sh->m_glsl );
		std::string().swap( sh->m_msl );
	}
	dev->m_shaderCreateUs += (uint64)( ( Plat_FloatTime() - t0 ) * 1e6 );
	dev->m_shaderCreates++;
	if ( ++s_phaseShaders % 1000 == 0 )
		MtlLog( "%u shaders created (%u from the shipped library, %u compiled): translate %.0f ms, rewrite %.0f ms, dump %.0f ms, library %.0f ms\n",
			s_phaseShaders, dev->m_shadersShipped, dev->m_shadersCompiled,
			s_phaseUs[0] / 1000.0, s_phaseUs[1] / 1000.0, s_phaseUs[2] / 1000.0, s_phaseUs[3] / 1000.0 );
	return sh;
}

static CMtlShader *MtlCreateShaderImpl( CMtlDevice *dev, const DWORD *pFunction, bool vertex, const char *pShaderName, const char *pDebugLabel )
{
	static std::atomic<uint64> s_shaderSerial{ 0 };
	CMtlShader *sh = new CMtlShader;
	sh->m_serial = ++s_shaderSerial;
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

	uint64 tPhase = PhaseNowUs();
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
	{ const uint64 t = PhaseNowUs(); s_phaseUs[0] += t - tPhase; tPhase = t; }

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
	{ const uint64 t = PhaseNowUs(); s_phaseUs[1] += t - tPhase; tPhase = t; }

	// -mtl_dump_shaders records from the first shader on (startup preload runs before cfgs execute).
	static const bool s_bDumpFromStart = CommandLine()->FindParm( "-mtl_dump_shaders" ) != 0;
	if ( s_bDumpFromStart || mtl_dump_shaders.GetBool() )
		DumpShader( sh );
	{ const uint64 t = PhaseNowUs(); s_phaseUs[2] += t - tPhase; tPhase = t; }
	struct PhaseEnd { uint64 t0; ~PhaseEnd() { s_phaseUs[3] += PhaseNowUs() - t0; } } phaseEnd{ tPhase };

	// Built ahead of time? The build step links recorded shaders into bin/tometal_shaders.metallib, each
	// entry point named after the hash of its MSL (the same text this produces).
	if ( id<MTLLibrary> shipped = dev->ShippedLibrary( sh->m_hash ) )
	{
		NSString *entry = [NSString stringWithFormat:@"togl_%016llx", sh->m_hash];
		id<MTLFunction> fn = vertex ? [shipped newFunctionWithName:entry] : nil;
		if ( !vertex || fn )
		{
			sh->m_library = shipped;
			sh->m_entry = entry;
			sh->m_bShipped = true;
			sh->m_fn = fn;		// pixel shaders are specialised (alpha test) when a pipeline needs them
			dev->m_shadersShipped++;
			return sh;
		}
	}
	dev->m_shadersCompiled++;
	// -mtl_dump_new_shaders records only what the shipped libraries lack (to grow the corpus cheaply).
	static const bool s_bDumpNew = CommandLine()->FindParm( "-mtl_dump_new_shaders" ) != 0;
	if ( s_bDumpNew && !s_bDumpFromStart && !mtl_dump_shaders.GetBool() )
		DumpShader( sh );

	// Otherwise compile on the Metal compiler service (Metal keeps its own on-disk cache of these);
	// pipelines wait for it if they need the function first.
	MTLCompileOptions *opts = [MTLCompileOptions new];
	opts.preserveInvariance = YES;
	// -mtl_safe_math: IEEE math instead of Metal's default fast math (for parity experiments; the shipped
	// libraries are skipped then, as they are built with the default).
	static const bool s_bSafeMath = CommandLine()->FindParm( "-mtl_safe_math" ) != 0;
	if ( s_bSafeMath )
		opts.fastMathEnabled = NO;
	sh->m_compileGroup = dispatch_group_create();
	dispatch_group_enter( sh->m_compileGroup );
	NSString *src = [NSString stringWithUTF8String:sh->m_msl.c_str()];
	CMtlShader *shp = sh;
	dispatch_group_t group = sh->m_compileGroup;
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
		dispatch_group_leave( group );
	}];
	return sh;
}

static std::atomic<uint64> s_shaderWaitUs{ 0 };

bool MtlCompileShader( CMtlDevice *dev, CMtlShader *shader )
{
	// Wait for the asynchronous compile started at creation (no wait for shipped functions).
	if ( shader->m_compileGroup && dispatch_group_wait( shader->m_compileGroup, DISPATCH_TIME_NOW ) != 0 )
	{
		const double t0 = Plat_FloatTime();
		dispatch_group_wait( shader->m_compileGroup, DISPATCH_TIME_FOREVER );
		s_shaderWaitUs += (uint64)( ( Plat_FloatTime() - t0 ) * 1e6 );
	}
	return shader->m_library != nil;
}

bool MtlShaderCompileDone( CMtlShader *shader )
{
	return !shader->m_compileGroup || dispatch_group_wait( shader->m_compileGroup, DISPATCH_TIME_NOW ) == 0;
}

uint64 MtlTakeShaderWaitUs()
{
	return s_shaderWaitUs.exchange( 0 );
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
		fn = [ps->m_library newFunctionWithName:ps->m_entry constantValues:cv error:&err];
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

// A pipeline that writes no colour (occlusion-query and depth-only draws: COLORWRITEENABLE 0) is compiled
// without a fragment stage, and MTLBinaryArchive then fails to serialize at all ("expecting 'fragment' stage
// in pipeline no. N"). Such pipelines stay out of the archive (they are few and cheap to compile).
static bool ArchiveSafe( MTLRenderPipelineDescriptor *desc )
{
	// The descriptor's masks, not the D3D ones: outputs the pixel shader does not write are masked off too.
	for ( int i = 0; i < 4; i++ )
		if ( desc.colorAttachments[i].pixelFormat != MTLPixelFormatInvalid && desc.colorAttachments[i].writeMask != MTLColorWriteMaskNone )
			return true;
	return false;
}

// ------------------------------------------------------------------------------------------------
// Pipeline archive files are checked before Metal reads them. A damaged MTLBinaryArchive can crash inside
// newBinaryArchiveWithDescriptor or a lookup (some byte flips do), which is a crash before the first frame
// at every start, and the launcher's start marker then moves the player to OpenGL. So every shard is written
// with a record beside it (<shard>.sum: size and a 64-bit checksum, made from the bytes Metal serialized), and a
// shard is handed to Metal only if it matches; otherwise it is deleted, logged, and rebuilt. Temporary files are
// per process, and the shard and its record are renamed into place under a lock on the directory, so two games
// on one install cannot interleave them.
// ------------------------------------------------------------------------------------------------
struct MtlArchiveSum
{
	uint64 magic;		// kArchiveSumMagic
	uint64 size;
	uint64 sum;
};
static const uint64 kArchiveSumMagic = 0x31534854434D544Dull;	// "MTMCTHS1"

static bool MtlFileChecksum( const char *path, uint64 *pSize, uint64 *pSum )
{
	FILE *f = fopen( path, "rb" );
	if ( !f )
		return false;
	uint64 h = 0x9E3779B97F4A7C15ull, size = 0;
	uint8 buf[1 << 16];
	size_t n;
	while ( ( n = fread( buf, 1, sizeof( buf ), f ) ) > 0 )
	{
		size_t i = 0;
		for ( ; i + 8 <= n; i += 8 )
		{
			uint64 w;
			memcpy( &w, buf + i, 8 );
			h = ( h ^ w ) * 0x100000001B3ull;
			h ^= h >> 29;
		}
		for ( ; i < n; i++ )
			h = ( h ^ buf[i] ) * 0x100000001B3ull;
		size += n;
	}
	const bool ok = !ferror( f );
	fclose( f );
	*pSize = size;
	*pSum = h ^ size;
	return ok;
}

// Why the shard at path must not be read, or NULL. A missing shard is fine (a new one is started).
static const char *MtlArchiveCheck( const char *path, bool *pNoRecord )
{
	*pNoRecord = false;
	char sumPath[MAX_PATH];
	V_snprintf( sumPath, sizeof( sumPath ), "%s.sum", path );
	MtlArchiveSum rec;
	FILE *f = fopen( sumPath, "rb" );
	const bool haveRec = f && fread( &rec, sizeof( rec ), 1, f ) == 1 && rec.magic == kArchiveSumMagic;
	if ( f )
		fclose( f );
	if ( !haveRec )
	{
		*pNoRecord = true;
		return "no checksum record";
	}
	uint64 size, sum;
	if ( !MtlFileChecksum( path, &size, &sum ) )
		return "unreadable";
	if ( size != rec.size )
		return "size differs from its record";
	if ( sum != rec.sum )
		return "checksum differs from its record";
	return NULL;
}

// The shard's URL for MTLBinaryArchiveDescriptor if the file exists and passes its check, else nil (deleted).
static NSURL *MtlCheckedArchiveURL( const char *path )
{
	if ( access( path, R_OK ) != 0 )
		return nil;
	bool bNoRecord;
	if ( const char *why = MtlArchiveCheck( path, &bNoRecord ) )
	{
		char sumPath[MAX_PATH];
		V_snprintf( sumPath, sizeof( sumPath ), "%s.sum", path );
		if ( bNoRecord )		// written by a build before these records: rebuilt once, quietly
			MtlLog( "pipeline archive %s has no checksum record; not read, rebuilt\n", path );
		else
			Warning( "tometal: pipeline archive %s failed its check (%s): not read; it is deleted and rebuilt from the pipelines built from now on\n", path, why );
		unlink( path );
		unlink( sumPath );
		return nil;
	}
	return [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
}

// Puts a freshly serialized shard (tmpPath) in place at path, with its record.
static bool MtlInstallArchive( const char *dir, const char *tmpPath, const char *path )
{
	uint64 size, sum;
	if ( !MtlFileChecksum( tmpPath, &size, &sum ) )
		return false;
	char sumPath[MAX_PATH], sumTmp[MAX_PATH], lockPath[MAX_PATH];
	V_snprintf( sumPath, sizeof( sumPath ), "%s.sum", path );
	V_snprintf( sumTmp, sizeof( sumTmp ), "%s.sum.%d.tmp", path, (int)getpid() );
	V_snprintf( lockPath, sizeof( lockPath ), "%s/.lock", dir );
	const MtlArchiveSum rec = { kArchiveSumMagic, size, sum };
	FILE *f = fopen( sumTmp, "wb" );
	bool ok = f && fwrite( &rec, sizeof( rec ), 1, f ) == 1;
	if ( f && fclose( f ) != 0 )
		ok = false;
	if ( !ok )
	{
		unlink( sumTmp );
		return false;
	}
	const int lockFd = open( lockPath, O_RDWR | O_CREAT, 0644 );
	if ( lockFd >= 0 )
		flock( lockFd, LOCK_EX );
	ok = rename( tmpPath, path ) == 0 && rename( sumTmp, sumPath ) == 0;
	if ( lockFd >= 0 )
	{
		flock( lockFd, LOCK_UN );
		close( lockFd );
	}
	if ( !ok )
		unlink( sumTmp );
	return ok;
}

// Adds a pipeline to its archive shard and rewrites the shard file, keeping the result only if it can be
// written (runs on the archive queue). Some small sets of pipelines make serializeToURL fail ("expecting
// 'fragment' stage in pipeline no. N", though each one alone serializes): adding one at a time to the last
// good file means such a pipeline is left out (and compiled at runtime each session) and nothing already
// saved is lost. Returns the updated archive (also used for lookups from then on), or nil.
static id<MTLBinaryArchive> ArchiveAdd( CMtlDevice *dev, const MtlPipelineRecipe &r, MTLRenderPipelineDescriptor *desc, const char *what )
{
	if ( dev->m_archiveDir.empty() )
		return nil;
	const uint index = (uint)( MtlKeyHash()( r ) & 255 );
	char path[MAX_PATH];
	V_snprintf( path, sizeof( path ), "%s/%02x.metalarchive", dev->m_archiveDir.c_str(), index );
	NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
	MTLBinaryArchiveDescriptor *ad = [MTLBinaryArchiveDescriptor new];
	ad.url = MtlCheckedArchiveURL( path );
	NSError *e = nil;
	id<MTLBinaryArchive> archive = [dev->m_device newBinaryArchiveWithDescriptor:ad error:&e];
	if ( !archive )
		archive = [dev->m_device newBinaryArchiveWithDescriptor:[MTLBinaryArchiveDescriptor new] error:&e];
	MTLRenderPipelineDescriptor *d = [desc copy];
	d.binaryArchives = nil;
	if ( !archive || ![archive addRenderPipelineFunctionsWithDescriptor:d error:&e] )
		return nil;
	NSURL *tmp = [url URLByAppendingPathExtension:[NSString stringWithFormat:@"%d.tmp", (int)getpid()]];
	if ( ![archive serializeToURL:tmp error:&e] )
	{
		unlink( [[tmp path] UTF8String] );
		MtlLog( "pipeline left out of archive %02x (%s): %s\n", index, what, [[e localizedDescription] UTF8String] );
		return nil;
	}
	if ( !MtlInstallArchive( dev->m_archiveDir.c_str(), [[tmp path] UTF8String], path ) )
	{
		unlink( [[tmp path] UTF8String] );
		MtlLog( "pipeline archive %02x could not be written\n", index );
		return nil;
	}
	// -mtl_archive_log: list what each shard holds.
	static const bool s_bLog = CommandLine()->FindParm( "-mtl_archive_log" ) != 0;
	if ( s_bLog )
		MtlLog( "archive %02x add: %s; formats %u/%u/%u/%u depth %u, masks %u/%u/%u/%u, blend %d, samples %u, vertex %s fragment %s\n",
			index, what,
			(uint)d.colorAttachments[0].pixelFormat, (uint)d.colorAttachments[1].pixelFormat, (uint)d.colorAttachments[2].pixelFormat, (uint)d.colorAttachments[3].pixelFormat,
			(uint)d.depthAttachmentPixelFormat,
			(uint)d.colorAttachments[0].writeMask, (uint)d.colorAttachments[1].writeMask, (uint)d.colorAttachments[2].writeMask, (uint)d.colorAttachments[3].writeMask,
			(int)d.colorAttachments[0].blendingEnabled, (uint)d.rasterSampleCount,
			[d.vertexFunction.name UTF8String], [d.fragmentFunction.name UTF8String] );
	CMtlDevice::ArchiveShard &sh = dev->m_shards[index];
	std::lock_guard<std::mutex> lock( dev->m_shardMutex );
	sh.opened = true;
	sh.url = url;
	sh.archive = archive;
	return archive;
}

// Adds several pipelines to one shard with a single rewrite of its file (the archive queue drains a shard's
// pending additions at once: a first session adds hundreds right after its pre-build, and a rewrite per
// pipeline wrote the same shard again and again to the game's disk while the player walked). A set that will
// not serialize is added one at a time instead (ArchiveAdd keeps what it can).
static void ArchiveAddBatch( CMtlDevice *dev, uint index, const std::vector<CMtlDevice::ArchivePending> &items )
{
	if ( items.empty() || dev->m_archiveDir.empty() )
		return;
	if ( items.size() > 1 )
	{
		char path[MAX_PATH];
		V_snprintf( path, sizeof( path ), "%s/%02x.metalarchive", dev->m_archiveDir.c_str(), index );
		NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
		MTLBinaryArchiveDescriptor *ad = [MTLBinaryArchiveDescriptor new];
		ad.url = MtlCheckedArchiveURL( path );
		NSError *e = nil;
		id<MTLBinaryArchive> archive = [dev->m_device newBinaryArchiveWithDescriptor:ad error:&e];
		if ( !archive )
			archive = [dev->m_device newBinaryArchiveWithDescriptor:[MTLBinaryArchiveDescriptor new] error:&e];
		bool ok = archive != nil;
		for ( const CMtlDevice::ArchivePending &it : items )
			ok = ok && [archive addRenderPipelineFunctionsWithDescriptor:it.desc error:&e];
		NSURL *tmp = [url URLByAppendingPathExtension:[NSString stringWithFormat:@"%d.tmp", (int)getpid()]];
		if ( ok && [archive serializeToURL:tmp error:&e] && MtlInstallArchive( dev->m_archiveDir.c_str(), [[tmp path] UTF8String], path ) )
		{
			CMtlDevice::ArchiveShard &sh = dev->m_shards[index];
			std::lock_guard<std::mutex> lock( dev->m_shardMutex );
			sh.opened = true;
			sh.url = url;
			sh.archive = archive;
			return;
		}
		unlink( [[tmp path] UTF8String] );
	}
	for ( const CMtlDevice::ArchivePending &it : items )
		ArchiveAdd( dev, it.recipe, it.desc, it.what.c_str() );
}

// The recipe of a draw's pipeline: shaders by MSL hash, the vertex layout ToGL would set up, blend and targets.
static void BuildRecipe( const MtlPipelineKey &key, CMtlShader *vs, CMtlShader *ps, IDirect3DVertexDeclaration9 *decl, MtlPipelineRecipe *r )
{
	memset( r, 0, sizeof( *r ) );
	r->vsHash = vs->m_hash;
	r->psHash = ps->m_hash;
	for ( int a = 0; a < 16; a++ )
	{
		if ( !( vs->m_attribMask & ( 1u << a ) ) )
			continue;
		const uint8 usage = vs->m_attribMap[a];
		const uint8 idx = ( decl && usage != 0xBB ) ? decl->m_VertexAttribDescToStreamIndex[usage] : 0xFF;
		const D3DVERTEXELEMENT9 *e = ( idx != 0xFF ) ? &decl->m_elements[idx] : nullptr;
		const MTLVertexFormat fmt = e ? DeclTypeToMtl( e->Type ) : MTLVertexFormatInvalid;
		if ( e && fmt != MTLVertexFormatInvalid && key.strides[e->Stream] > 0 )
		{
			r->attrFormat[a] = (uint32)fmt;
			r->attrOffset[a] = e->Offset;
			r->attrBuffer[a] = (uint8)( kMtlBufStream0 + e->Stream );
			r->layoutStride[kMtlBufStream0 + e->Stream] = key.strides[e->Stream];
			r->layoutStep[kMtlBufStream0 + e->Stream] = 1;
		}
		else
		{
			// -mtl_log_default_attribs: which shaders read an attribute the declaration does not supply.
			static const bool s_bLogDefaults = CommandLine()->FindParm( "-mtl_log_default_attribs" ) != 0;
			if ( s_bLogDefaults )
				MtlLog( "default attribute: %s %s reads attribute %d (usage %d index %d), not in the declaration\n",
					vs->m_name.c_str(), vs->m_label.c_str(), a, usage >> 4, usage & 15 );
			// ToGL disables the GL attribute array: the shader reads GL's current value (0,0,0,1).
			r->attrFormat[a] = (uint32)MTLVertexFormatFloat4;
			r->attrOffset[a] = 0;
			r->attrBuffer[a] = kMtlBufZeroAttrib;
			r->layoutStride[kMtlBufZeroAttrib] = 16;
			r->layoutStep[kMtlBufZeroAttrib] = 2;
		}
	}
	for ( int i = 0; i < 4; i++ )
	{
		r->colorFormats[i] = key.colorFormats[i];
		if ( !key.colorFormats[i] )
			continue;
		// glDrawBuffers lists only the outputs the pixel shader writes: the others keep their contents.
		const bool written = ( ps->m_fragDataMask & ( 1u << i ) ) || ( !ps->m_fragDataMask && i == 0 );
		r->writeMask[i] = written ? key.writeMask[i] : 0;
	}
	r->depthFormat = key.depthFormat;
	r->stencilFormat = key.stencilFormat;
	r->samples = key.samples;
	r->alphaToCoverage = key.alphaToCoverage;
	r->alphaTest = key.alphaTest;
	r->blendEnable = key.blendEnable;
	r->srcRGB = key.srcRGB; r->dstRGB = key.dstRGB; r->opRGB = key.opRGB;
	r->srcA = key.srcA; r->dstA = key.dstA; r->opA = key.opA;
	r->rgbOnly = key.rgbOnly;
}

static uint32 MtlVertexFormatSize( MTLVertexFormat f )
{
	switch ( f )
	{
		case MTLVertexFormatFloat:				return 4;
		case MTLVertexFormatFloat2:				return 8;
		case MTLVertexFormatFloat3:				return 12;
		case MTLVertexFormatFloat4:				return 16;
		case MTLVertexFormatUChar4:
		case MTLVertexFormatUChar4Normalized:
		case MTLVertexFormatShort2:				return 4;
		default:								return 16;
	}
}

static MTLRenderPipelineDescriptor *DescriptorFromRecipe( const MtlPipelineRecipe &r, id<MTLFunction> vfn, id<MTLFunction> ffn )
{
	MTLRenderPipelineDescriptor *desc = [MTLRenderPipelineDescriptor new];
	desc.vertexFunction = vfn;
	desc.fragmentFunction = ffn;
	MTLVertexDescriptor *vd = [MTLVertexDescriptor vertexDescriptor];
	for ( int a = 0; a < 16; a++ )
	{
		if ( !r.attrFormat[a] )
			continue;
		vd.attributes[a].format = (MTLVertexFormat)r.attrFormat[a];
		vd.attributes[a].offset = r.attrOffset[a];
		vd.attributes[a].bufferIndex = r.attrBuffer[a];
	}
	// A stream whose declared attributes do not fit in its stride holds no per-vertex data: shaderapi binds a
	// 4 KB all-zero buffer at stride 4 to the flex/wrinkle stream (meshdx8.cpp) so the shader reads zeros, but
	// a per-vertex fetch at that stride runs past the buffer after about a thousand vertices. Such a stream is
	// read as a constant instead (always the zeros at its start); it is also the only form Xcode's offline
	// pipeline compiler accepts (pipeline_archive.py writes the same).
	uint32 attrEnd[8] = {};
	for ( int a = 0; a < 16; a++ )
		if ( r.attrFormat[a] && r.attrBuffer[a] < 8 )
			attrEnd[r.attrBuffer[a]] = MAX( attrEnd[r.attrBuffer[a]], (uint32)r.attrOffset[a] + MtlVertexFormatSize( (MTLVertexFormat)r.attrFormat[a] ) );
	for ( int b = 0; b < 8; b++ )
	{
		if ( !r.layoutStep[b] )
			continue;
		const bool constant = r.layoutStep[b] == 2 || ( r.layoutStride[b] && attrEnd[b] > r.layoutStride[b] );
		vd.layouts[b].stride = constant && r.layoutStep[b] != 2 ? ( ( attrEnd[b] + 3 ) & ~3u ) : r.layoutStride[b];
		vd.layouts[b].stepFunction = constant ? MTLVertexStepFunctionConstant : MTLVertexStepFunctionPerVertex;
		vd.layouts[b].stepRate = constant ? 0 : 1;
	}
	desc.vertexDescriptor = vd;
	for ( int i = 0; i < 4; i++ )
	{
		if ( !r.colorFormats[i] )
			continue;
		MTLRenderPipelineColorAttachmentDescriptor *ca = desc.colorAttachments[i];
		ca.pixelFormat = (MTLPixelFormat)r.colorFormats[i];
		const uint8 m = r.writeMask[i];
		ca.writeMask = ( ( m & D3DCOLORWRITEENABLE_RED ) ? MTLColorWriteMaskRed : 0 ) | ( ( m & D3DCOLORWRITEENABLE_GREEN ) ? MTLColorWriteMaskGreen : 0 ) |
			( ( m & D3DCOLORWRITEENABLE_BLUE ) ? MTLColorWriteMaskBlue : 0 ) | ( ( m & D3DCOLORWRITEENABLE_ALPHA ) ? MTLColorWriteMaskAlpha : 0 );
		if ( r.blendEnable )
		{
			// A target without alpha in GL (GL_RGB8 for X8R8G8B8 and R8G8B8) blends with a destination alpha of 1,
			// as D3D9 does for its X8 formats; the Metal texture behind it is BGRA8 and keeps whatever was written.
			const bool rgbOnly = ( r.rgbOnly >> i ) & 1;
			ca.blendingEnabled = YES;
			ca.sourceRGBBlendFactor = MtlBlendFactor( r.srcRGB, rgbOnly );
			ca.destinationRGBBlendFactor = MtlBlendFactor( r.dstRGB, rgbOnly );
			ca.rgbBlendOperation = MtlBlendOp( r.opRGB );
			ca.sourceAlphaBlendFactor = MtlBlendFactor( r.srcA, rgbOnly );
			ca.destinationAlphaBlendFactor = MtlBlendFactor( r.dstA, rgbOnly );
			ca.alphaBlendOperation = MtlBlendOp( r.opA );
		}
	}
	desc.depthAttachmentPixelFormat = (MTLPixelFormat)r.depthFormat;
	desc.stencilAttachmentPixelFormat = (MTLPixelFormat)r.stencilFormat;
	desc.rasterSampleCount = r.samples;
	desc.alphaToCoverageEnabled = r.alphaToCoverage ? YES : NO;
	return desc;
}

static std::atomic<uint64> s_pipelineBuildUs{ 0 };
static std::atomic<uint> s_pipelineBuilds{ 0 };

uint64 MtlTakePipelineBuildUs( uint *pCount )
{
	*pCount = s_pipelineBuilds.exchange( 0 );
	return s_pipelineBuildUs.exchange( 0 );
}

// A destroyed shader's pipelines can never be looked up again (keys hold serials): drop them at the next
// command buffer, as ToGL drops a destroyed program's linked pairs.
void CMtlDevice::ForgetShader( const CMtlShader *sh )
{
	std::lock_guard<std::mutex> lock( m_pipelineMutex );
	m_deadShaders.push_back( sh->m_serial );
}

void CMtlDevice::PurgeDeadShaderPipelines()
{
	std::lock_guard<std::mutex> lock( m_pipelineMutex );
	if ( m_deadShaders.empty() )
		return;
	std::sort( m_deadShaders.begin(), m_deadShaders.end() );
	for ( auto it = m_pipelines.begin(); it != m_pipelines.end(); )
	{
		if ( std::binary_search( m_deadShaders.begin(), m_deadShaders.end(), it->first.vs ) ||
			std::binary_search( m_deadShaders.begin(), m_deadShaders.end(), it->first.ps ) )
			it = m_pipelines.erase( it );
		else
			++it;
	}
	m_deadShaders.clear();
}

// The pipeline from the shipped (offline-built) archive or the local one, with no compiler work; nil on a miss.
id<MTLRenderPipelineState> CMtlDevice::NewPipelineFromArchives( MTLRenderPipelineDescriptor *desc, id<MTLBinaryArchive> local, bool *pShipped )
{
	*pShipped = false;
	if ( !desc.fragmentFunction || !ArchiveSafe( desc ) )
		return nil;
	id<MTLRenderPipelineState> pso = nil;
	if ( m_shippedArchive )
	{
		desc.binaryArchives = @[ m_shippedArchive ];
		pso = [m_device newRenderPipelineStateWithDescriptor:desc options:MTLPipelineOptionFailOnBinaryArchiveMiss reflection:nil error:nil];
		( pso ? m_statShippedHits : m_statShippedMisses )++;
		*pShipped = pso != nil;
	}
	if ( !pso && local )
	{
		desc.binaryArchives = @[ local ];
		pso = [m_device newRenderPipelineStateWithDescriptor:desc options:MTLPipelineOptionFailOnBinaryArchiveMiss reflection:nil error:nil];
	}
	desc.binaryArchives = nil;
	return pso;
}

// Keeps a pipeline built for a recipe (render thread, background build or pre-build), with the recipe for
// next time when its shaders can be built at startup. Called with m_pipelineMutex held.
static void KeepRecipePipeline( CMtlDevice *dev, const MtlPipelineRecipe &recipe, id<MTLRenderPipelineState> pso, bool shipped )
{
	if ( !pso || dev->m_recipePipelines.count( recipe ) )
		return;
	dev->m_recipePipelines[recipe] = pso;
	if ( shipped && dev->m_recipeSet.insert( recipe ).second )
	{
		dev->m_recipes.push_back( recipe );
		dev->m_recipesDirty = true;
	}
}

// Adding to the local archive compiles the pipeline again (tens of ms): it runs on the archive queue.
static void QueueArchiveAdd( CMtlDevice *dev, const MtlPipelineRecipe &recipe, MTLRenderPipelineDescriptor *desc, std::string what )
{
	if ( !dev->m_archiveQueue || !ArchiveSafe( desc ) || !dev->ArchiveFor( recipe ) )
		return;
	const uint index = (uint)( MtlKeyHash()( recipe ) & 255 );
	MTLRenderPipelineDescriptor *d = [desc copy];
	d.binaryArchives = nil;
	dev->m_archiveAdds++;
	dev->m_archiveTotalAdds++;
	bool schedule;
	{
		std::lock_guard<std::mutex> lock( dev->m_shardMutex );
		dev->m_archivePending[index].push_back( { recipe, d, std::move( what ) } );
		schedule = !dev->m_archiveScheduled[index];
		dev->m_archiveScheduled[index] = true;
	}
	if ( !schedule )
		return;		// joins the drain already queued for its shard
	dispatch_async( dev->m_archiveQueue, ^{
		std::vector<CMtlDevice::ArchivePending> items;
		{
			std::lock_guard<std::mutex> lock( dev->m_shardMutex );
			items.swap( dev->m_archivePending[index] );
			dev->m_archiveScheduled[index] = false;
		}
		ArchiveAddBatch( dev, index, items );
		dev->m_archiveAdds -= (int)items.size();
	} );
}

id<MTLRenderPipelineState> CMtlDevice::GetPipeline( const MtlPipelineKey &key, CMtlShader *vs, CMtlShader *ps, IDirect3DVertexDeclaration9 *decl )
{
	{
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		auto it = m_pipelines.find( key );
		if ( it != m_pipelines.end() )
			return it->second;
	}
	const bool async = mtl_async_pipelines.GetBool() && m_asyncGroup;
	// A shader still compiling on the Metal compiler service (not in the shipped libraries): skip the draw
	// until it is done rather than wait for it.
	if ( async && ( !MtlShaderCompileDone( vs ) || !MtlShaderCompileDone( ps ) ) )
	{
		m_drawPipelinePending = true;
		m_statPendingSkips++;
		return nil;
	}
	const double t0 = Plat_FloatTime();
	if ( !MtlCompileShader( this, vs ) || !MtlCompileShader( this, ps ) )
	{
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		m_pipelines[key] = nil;
		return nil;
	}

	MtlPipelineRecipe recipe;
	BuildRecipe( key, vs, ps, decl, &recipe );
	{
		// Built at startup from the persisted list, in the background, or for another draw with the same recipe.
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		// (nil: a background build of it failed; its draws stay skipped, as a failed build here would.)
		auto it = m_recipePipelines.find( recipe );
		if ( it != m_recipePipelines.end() )
		{
			m_pipelines[key] = it->second;
			return it->second;
		}
		if ( async && m_pendingRecipes.count( recipe ) )
		{
			m_drawPipelinePending = true;
			m_statPendingSkips++;
			return nil;
		}
	}

	MTLRenderPipelineDescriptor *desc = DescriptorFromRecipe( recipe, vs->m_fn, FragmentFunction( ps, key.alphaTest != 0 ) );
	const bool shippedShaders = vs->m_bShipped && ps->m_bShipped;
	const std::string what = vs->m_name + " " + vs->m_label + " + " + ps->m_name + " " + ps->m_label;
	NSError *err = nil;
	bool fromShipped = false;
	id<MTLBinaryArchive> keyArchive = ArchiveSafe( desc ) ? ArchiveFor( recipe ) : nil;
	// Compiled offline or on an earlier run: an archive has it (no compiler work, well under a millisecond).
	id<MTLRenderPipelineState> pso = NewPipelineFromArchives( desc, keyArchive, &fromShipped );
	const bool fromArchive = pso != nil;
	if ( !pso && desc.fragmentFunction && async )
	{
		// Build it in the background; the draws that need it are skipped until then.
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		m_pendingRecipes.insert( recipe );
		m_drawPipelinePending = true;
		m_statPendingSkips++;
		m_statAsyncBuilds++;
		m_statAsyncBuildsTotal++;
		m_urgentBuilds++;
		dispatch_group_enter( m_asyncGroup );
		CMtlDevice *dev = this;
		dispatch_group_t group = m_asyncGroup;
		MtlPipelineRecipe rc = recipe;
		[m_device newRenderPipelineStateWithDescriptor:desc completionHandler:^( id<MTLRenderPipelineState> built, NSError *e )
		{
			const double ms = ( Plat_FloatTime() - t0 ) * 1000.0;
			if ( !built )
				Warning( "tometal: pipeline %s failed: %s\n", what.c_str(), e ? [[e localizedDescription] UTF8String] : "?" );
			{
				std::lock_guard<std::mutex> lock2( dev->m_pipelineMutex );
				dev->m_pendingRecipes.erase( rc );
				// A failed build stays failed (nil), as on the render thread: its draws are skipped.
				if ( built )
					KeepRecipePipeline( dev, rc, built, shippedShaders );
				else
					dev->m_recipePipelines[rc] = nil;
			}
			if ( ms > mtl_pipeline_log_ms.GetFloat() || mtl_debug.GetInt() )
				MtlLog( "pipeline (background) %s, %.1f ms until ready\n", what.c_str(), ms );
			if ( built )
				QueueArchiveAdd( dev, rc, desc, what );
			dev->m_urgentBuilds--;
			dispatch_group_leave( group );
		}];
		return nil;
	}
	if ( !pso && desc.fragmentFunction )
		pso = [m_device newRenderPipelineStateWithDescriptor:desc error:&err];
	const double ms = ( Plat_FloatTime() - t0 ) * 1000.0;
	if ( !pso )
		Warning( "tometal: pipeline %s + %s failed: %s\n", vs->m_name.c_str(), ps->m_name.c_str(), err ? [[err localizedDescription] UTF8String] : "no function" );
	m_statPipelinesBuilt++;
	m_statPipelineMs += ms;
	m_statWorstPipelineMs = MAX( m_statWorstPipelineMs, ms );
	s_pipelineBuildUs += (uint64)( ms * 1000.0 );
	s_pipelineBuilds++;
	if ( ms > mtl_pipeline_log_ms.GetFloat() || mtl_debug.GetInt() )
		MtlLog( "pipeline %u%s: %s, %.1f ms\n", m_statPipelinesBuilt, fromShipped ? " (shipped archive)" : fromArchive ? " (archive)" : "", what.c_str(), ms );
	if ( pso && !fromArchive )
		QueueArchiveAdd( this, recipe, desc, what );

	std::lock_guard<std::mutex> lock( m_pipelineMutex );
	m_pipelines[key] = pso;
	KeepRecipePipeline( this, recipe, pso, shippedShaders );
	return pso;
}

// ------------------------------------------------------------------------------------------------
// Persistence: the shipped shader library, the pipeline archive and the recipe list
// ------------------------------------------------------------------------------------------------

static const uint32 kRecipeMagic = 0x504c544d;	// 'MTLP'
static const uint32 kRecipeVersion = 1;

// <game write directory>/<file> (where config.cfg and screenshots go).
static bool ModWritePath( const char *file, char *out, int len )
{
	char paths[MAX_PATH * 8];
	if ( !g_pFullFileSystem || !g_pFullFileSystem->GetSearchPath( "DEFAULT_WRITE_PATH", false, paths, sizeof( paths ) ) )
		return false;
	for ( char *p = paths; *p; )
	{
		char *semi = strchr( p, ';' );
		if ( semi )
			*semi = 0;
		const size_t n = strlen( p );
		if ( n && ( p[n - 1] == '/' || p[n - 1] == '\\' ) )		// a directory, not a VPK
		{
			V_snprintf( out, len, "%s%s", p, file );
			return true;
		}
		if ( !semi )
			break;
		p = semi + 1;
	}
	return false;
}

// The launcher marks a Metal start with cfg/renderer_mac.pending and falls back to OpenGL if the mark is
// still there at the next start (launcher.cpp, MacRendererModule). Its path is the value of the launcher's
// -macrenderer_metal. Once the device is up the mark says so (a normal quit before the first frame then
// clears it: MacRendererCleanExit); it is removed once a frame has been presented.
static const char *MtlRendererMark()
{
	const char *path = CommandLine()->ParmValue( "-macrenderer_metal", "" );
	return path[0] == '/' ? path : nullptr;
}

void MtlRendererDeviceReady()
{
	if ( const char *path = MtlRendererMark() )
	{
		if ( FILE *f = fopen( path, "a" ) )
		{
			fputs( "device\n", f );
			fclose( f );
		}
	}
}

void MtlRendererStarted()
{
	// -mtl_test_keepstartmark: tests only, leaves the mark as a start that has not presented yet would.
	if ( CommandLine()->FindParm( "-mtl_test_keepstartmark" ) )
		return;
	if ( const char *path = MtlRendererMark() )
		unlink( path );
}

extern std::atomic<uint64> s_prebuildLookupUs, s_prebuildSlotWaitUs;

void CMtlDevice::InitPipelineCache()
{
	// The shader libraries built from recorded shaders, next to libtometal.
	Dl_info info;
	if ( dladdr( (const void *)&MtlTakeShaderWaitUs, &info ) && info.dli_fname && !CommandLine()->FindParm( "-mtl_noshippedshaders" ) &&
		!CommandLine()->FindParm( "-mtl_safe_math" ) )
	{
		NSString *dir = [[NSString stringWithUTF8String:info.dli_fname] stringByDeletingLastPathComponent];
		NSArray<NSString *> *files = [[[NSFileManager defaultManager] contentsOfDirectoryAtPath:dir error:nil] sortedArrayUsingSelector:@selector( compare: )];
		const double t0 = Plat_FloatTime();
		for ( NSString *file in files )
		{
			if ( ![file hasPrefix:@"tometal_shaders."] || ![file hasSuffix:@".metallib"] )
				continue;
			NSError *err = nil;
			id<MTLLibrary> lib = [m_device newLibraryWithURL:[NSURL fileURLWithPath:[dir stringByAppendingPathComponent:file]] error:&err];
			if ( !lib )
			{
				Warning( "tometal: shader library %s unusable: %s\n", [file UTF8String], [[err localizedDescription] UTF8String] );
				continue;
			}
			const uint16 index = (uint16)m_shippedLibraries.size();
			m_shippedLibraries.push_back( lib );
			for ( NSString *name in [lib functionNames] )
			{
				const char *n = [name UTF8String];
				if ( !strncmp( n, "togl_", 5 ) )
					m_shippedIndex[strtoull( n + 5, nullptr, 16 )] = index;
			}
		}
		if ( !m_shippedLibraries.empty() )
			MtlLog( "shipped shader libraries: %u with %u functions (%.0f ms)\n", (uint)m_shippedLibraries.size(), (uint)m_shippedIndex.size(),
				( Plat_FloatTime() - t0 ) * 1000.0 );
	}

	m_asyncGroup = dispatch_group_create();

	// The recorded pipelines compiled offline (shipped.py / pipeline_archive.py, Xcode's metal-tt), one archive per
	// Apple GPU architecture: bin/tometal_pipelines/<arch>.metalarchive. Only this GPU's is opened (Metal reads an
	// archive whole when it opens it). Needs MTLDevice.architecture (macOS 14); on older systems, and on GPUs
	// without an archive, pipelines are compiled on the Mac as before.
	if ( !m_shippedLibraries.empty() && !CommandLine()->FindParm( "-mtl_noshippedarchive" ) && dladdr( (const void *)&MtlTakeShaderWaitUs, &info ) && info.dli_fname )
	{
		NSString *archName = nil;
		if ( @available( macOS 14.0, * ) )
			archName = m_device.architecture.name;
		char apath[MAX_PATH];
		V_strncpy( apath, info.dli_fname, sizeof( apath ) );
		V_StripFilename( apath );
		V_strncat( apath, CFmtStr( "/tometal_pipelines/%s.metalarchive", archName ? [archName UTF8String] : "-" ), sizeof( apath ) );
		struct stat st;
		if ( archName && stat( apath, &st ) == 0 )
		{
			const double t0 = Plat_FloatTime();
			MTLBinaryArchiveDescriptor *ad = [MTLBinaryArchiveDescriptor new];
			ad.url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:apath]];
			NSError *err = nil;
			m_shippedArchive = [m_device newBinaryArchiveWithDescriptor:ad error:&err];
			if ( m_shippedArchive )
				MtlLog( "shipped pipeline archive: %s, %.1f MB (%.0f ms)\n", apath, st.st_size / 1048576.0, ( Plat_FloatTime() - t0 ) * 1000.0 );
			else
				MtlLog( "shipped pipeline archive %s unusable here (%s): pipelines are compiled on this Mac\n", apath, [[err localizedDescription] UTF8String] );
		}
		else
			MtlLog( "no shipped pipeline archive for this GPU (%s): pipelines are compiled on this Mac\n", archName ? [archName UTF8String] : "architecture unknown before macOS 14" );
	}

	char dir[MAX_PATH];
	if ( CommandLine()->FindParm( "-mtl_nopipelinecache" ) || !ModWritePath( "mtlpipelines", dir, sizeof( dir ) ) )
		return;
	mkdir( dir, 0755 );
	m_archiveDir = dir;
	// Background QoS: the additions only matter to the next session; they yield CPU and disk to the game.
	m_archiveQueue = dispatch_queue_create( "tometal.archive", dispatch_queue_attr_make_with_qos_class(
		dispatch_queue_attr_make_with_autorelease_frequency( DISPATCH_QUEUE_SERIAL, DISPATCH_AUTORELEASE_FREQUENCY_WORK_ITEM ), QOS_CLASS_BACKGROUND, 0 ) );

	// The recipes of pipelines used before (this install's list, and the list shipped next to the shader
	// libraries, recorded from test runs): build them now, in the background, from the shipped libraries.
	if ( m_shippedLibraries.empty() )
		return;
	std::vector<MtlPipelineRecipe> prebuild;
	auto readList = [&]( const char *path, bool own )
	{
		FILE *f = fopen( path, "rb" );
		if ( !f )
			return;
		uint32 hdr[3] = { 0, 0, 0 };
		uint n = 0;
		if ( fread( hdr, sizeof( hdr ), 1, f ) == 1 && hdr[0] == kRecipeMagic && hdr[1] == kRecipeVersion && hdr[2] == sizeof( MtlPipelineRecipe ) )
		{
			MtlPipelineRecipe r;
			while ( fread( &r, sizeof( r ), 1, f ) == 1 )
			{
				if ( !m_recipeSet.insert( r ).second )
					continue;
				if ( own )
					m_recipes.push_back( r );
				prebuild.push_back( r );
				n++;
			}
		}
		fclose( f );
		MtlLog( "pipeline recipes: %u from %s\n", n, path );
	};
	char rpath[MAX_PATH];
	if ( ModWritePath( "mtlpipelines.bin", rpath, sizeof( rpath ) ) )
		readList( rpath, true );
	if ( dladdr( (const void *)&MtlTakeShaderWaitUs, &info ) && info.dli_fname )
	{
		char spath[MAX_PATH];
		V_strncpy( spath, info.dli_fname, sizeof( spath ) );
		V_StripFilename( spath );
		V_strncat( spath, "/tometal_pipelines.bin", sizeof( spath ) );
		readList( spath, false );
	}

	// On a low-priority queue, at most 16 compiles in flight: a first launch without the shipped archive (or on
	// a GPU or OS it was not built for) compiles hundreds, in parallel on the Metal compiler service. Each one
	// is in m_pendingRecipes while it builds, so a draw that needs it waits for it (skipped) instead of
	// building it again; a pipeline the render thread is waiting for goes first (m_urgentBuilds). The local
	// archive gets each compiled pipeline afterwards, on its own serial queue (the next session loads it).
	if ( prebuild.empty() )
		return;
	const double t0 = Plat_FloatTime();
	CMtlDevice *dev = this;
	m_prebuildPending = (int)prebuild.size();
	m_prebuildGroup = dispatch_group_create();
	dispatch_group_t group = m_prebuildGroup;
	dispatch_group_async( group, dispatch_get_global_queue( QOS_CLASS_UTILITY, 0 ), ^{
		dispatch_semaphore_t slots = dispatch_semaphore_create( 16 );
		auto finished = [dev, t0]( bool ok, bool compiled )
		{
			std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
			( ok ? dev->m_prebuildDone : dev->m_prebuildFailed )++;
			dev->m_prebuildCompiled += compiled;
			if ( --dev->m_prebuildPending == 0 )
				MtlLog( "pre-built %u pipelines from the recipe lists (%u failed; %u compiled, %u from the shipped archive) in %.0f ms "
					"(archive lookups %.0f ms, waiting for a free compile slot %.0f ms)\n",
					dev->m_prebuildDone, dev->m_prebuildFailed, dev->m_prebuildCompiled, dev->m_statShippedHits.load(),
					( Plat_FloatTime() - t0 ) * 1000.0, s_prebuildLookupUs / 1000.0, s_prebuildSlotWaitUs / 1000.0 );
		};
		for ( const MtlPipelineRecipe &r : prebuild )
		@autoreleasepool		// this block runs for thousands of recipes on one GCD thread
		{
			if ( dev->m_stopPrebuild )
				break;
			auto haveIt = [dev]( const MtlPipelineRecipe &x )		// already built, or being built for a draw
			{
				std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
				return dev->m_recipePipelines.count( x ) || dev->m_pendingRecipes.count( x );
			};
			if ( haveIt( r ) )
			{
				finished( true, false );
				continue;
			}
			id<MTLLibrary> vlib = dev->ShippedLibrary( r.vsHash ), flib = dev->ShippedLibrary( r.psHash );
			MTLFunctionConstantValues *cv = [MTLFunctionConstantValues new];
			bool at = r.alphaTest != 0;
			[cv setConstantValue:&at type:MTLDataTypeBool atIndex:0];
			id<MTLFunction> vfn = vlib ? [vlib newFunctionWithName:[NSString stringWithFormat:@"togl_%016llx", r.vsHash]] : nil;
			id<MTLFunction> ffn = flib ? [flib newFunctionWithName:[NSString stringWithFormat:@"togl_%016llx", r.psHash] constantValues:cv error:nil] : nil;
			if ( !vfn || !ffn )
			{
				finished( false, false );
				continue;
			}
			MTLRenderPipelineDescriptor *desc = DescriptorFromRecipe( r, vfn, ffn );
			MtlPipelineRecipe rc = r;
			auto store = [dev, rc]( id<MTLRenderPipelineState> pso )
			{
				std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
				dev->m_pendingRecipes.erase( rc );
				if ( pso && !dev->m_recipePipelines.count( rc ) )
					dev->m_recipePipelines[rc] = pso;
			};
			// In the shipped or the local archive: no compiler work.
			bool shipped = false;
			const bool archiveSafe = ArchiveSafe( desc );
			const double tl = Plat_FloatTime();
			id<MTLBinaryArchive> recipeArchive = archiveSafe ? dev->ArchiveFor( r ) : nil;
			id<MTLRenderPipelineState> pso = dev->NewPipelineFromArchives( desc, recipeArchive, &shipped );
			s_prebuildLookupUs += (uint64)( ( Plat_FloatTime() - tl ) * 1e6 );
			if ( pso )
			{
				store( pso );
				finished( true, false );
				continue;
			}
			const double tw = Plat_FloatTime();
			dispatch_semaphore_wait( slots, DISPATCH_TIME_FOREVER );
			s_prebuildSlotWaitUs += (uint64)( ( Plat_FloatTime() - tw ) * 1e6 );
			// A draw waits for a pipeline of its own: let the compiler service take that one first.
			for ( int i = 0; i < 500 && dev->m_urgentBuilds > 0 && !dev->m_stopPrebuild; i++ )
				usleep( 2000 );
			if ( dev->m_stopPrebuild )
			{
				dispatch_semaphore_signal( slots );
				break;
			}
			bool taken;
			{
				std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
				taken = dev->m_recipePipelines.count( r ) || !dev->m_pendingRecipes.insert( r ).second;
			}
			if ( taken )
			{
				dispatch_semaphore_signal( slots );
				finished( true, false );
				continue;
			}
			dispatch_group_enter( group );
			[dev->m_device newRenderPipelineStateWithDescriptor:desc completionHandler:^( id<MTLRenderPipelineState> built, NSError * )
			{
				store( built );
				finished( built != nil, true );
				if ( built && recipeArchive )
					QueueArchiveAdd( dev, rc, desc, CFmtStr( "recipe %016llx + %016llx", rc.vsHash, rc.psHash ).Get() );
				dispatch_semaphore_signal( slots );
				dispatch_group_leave( group );
			}];
		}
	} );
}

std::atomic<uint64> s_prebuildLookupUs{ 0 }, s_prebuildSlotWaitUs{ 0 };	// the pre-build's own time (its log line)

void CMtlDevice::SaveRecipeList()
{
	if ( !m_recipesDirty )
		return;
	m_recipesDirty = false;
	char rpath[MAX_PATH], tmp[MAX_PATH];
	if ( !ModWritePath( "mtlpipelines.bin", rpath, sizeof( rpath ) ) )
		return;
	V_snprintf( tmp, sizeof( tmp ), "%s.%d.tmp", rpath, (int)getpid() );
	FILE *f = fopen( tmp, "wb" );
	if ( !f )
		return;
	const uint32 hdr[3] = { kRecipeMagic, kRecipeVersion, (uint32)sizeof( MtlPipelineRecipe ) };
	bool ok = fwrite( hdr, sizeof( hdr ), 1, f ) == 1;
	{
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		ok = ok && fwrite( m_recipes.data(), sizeof( MtlPipelineRecipe ), m_recipes.size(), f ) == m_recipes.size();
	}
	ok = ( fclose( f ) == 0 ) && ok;
	// A short write (a full disk) must not replace the good list.
	if ( !ok || rename( tmp, rpath ) != 0 )
	{
		unlink( tmp );
		Warning( "tometal: could not write the pipeline list %s\n", rpath );
	}
}

id<MTLBinaryArchive> CMtlDevice::ArchiveFor( const MtlPipelineRecipe &r )
{
	if ( m_archiveDir.empty() )
		return nil;
	const uint index = (uint)( MtlKeyHash()( r ) & 255 );
	ArchiveShard &sh = m_shards[index];
	{
		std::lock_guard<std::mutex> lock( m_shardMutex );
		if ( sh.opened )
			return sh.archive;
	}
	// Opened outside the lock (it reads the file), published under it; a racing opener's copy is dropped.
	char path[MAX_PATH];
	V_snprintf( path, sizeof( path ), "%s/%02x.metalarchive", m_archiveDir.c_str(), index );
	NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
	MTLBinaryArchiveDescriptor *ad = [MTLBinaryArchiveDescriptor new];
	ad.url = MtlCheckedArchiveURL( path );
	NSError *err = nil;
	id<MTLBinaryArchive> archive = [m_device newBinaryArchiveWithDescriptor:ad error:&err];
	if ( !archive && ad.url )
	{
		MtlLog( "pipeline archive %s unusable (%s); starting a new one\n", path, [[err localizedDescription] UTF8String] );
		archive = [m_device newBinaryArchiveWithDescriptor:[MTLBinaryArchiveDescriptor new] error:&err];
	}
	std::lock_guard<std::mutex> lock( m_shardMutex );
	if ( !sh.opened )
	{
		sh.opened = true;
		sh.url = url;
		sh.archive = archive;
	}
	return sh.archive;
}

// From Present: the recipe list (small). Archive shards are written as pipelines are added (ArchiveAdd).
void CMtlDevice::SavePipelineCacheAsync()
{
	SaveRecipeList();
}

void CMtlDevice::SavePipelineCache()
{
	SaveRecipeList();
	if ( m_archiveQueue )
		dispatch_sync( m_archiveQueue, ^{} );		// let the queued additions reach their files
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
	d.maxAnisotropy = ( d.minFilter == MTLSamplerMinMagFilterLinear ) ? MAX( 1, (int)k.aniso ) : 1;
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
			m_device->Mtl()->ForgetShader( m_shader );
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
			m_device->Mtl()->ForgetShader( m_shader );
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
	if ( !background )
		return LinkShaderPair( vs, ps );
	// The compiles started when the shaders were created; the "worker" is the Metal compiler service.
	if ( !vs || !ps || !vs->m_shader || !ps->m_shader || !ShaderPreloadWorkerHasCapacity() )
		return D3DERR_INVALIDCALL;
	vs->AddRef();
	ps->AddRef();
	m_mtl->m_preloadPending.push_back( { vs, ps } );
	return S_FALSE;
}

// ToGL's worker contract: shaderapi translates only the combos the cache rows name (instead of every
// combo of each static set) while a worker exists, and stops queuing when it has no capacity.
bool IDirect3DDevice9::CanStartShaderPreloadWorker() const { return !CommandLine()->FindParm( "-mtl_nobgcompile" ); }
bool IDirect3DDevice9::StartShaderPreloadWorker()
{
	if ( !CanStartShaderPreloadWorker() )
		return false;
	m_mtl->m_bPreloadWorker = true;
	return true;
}
bool IDirect3DDevice9::ShaderPreloadWorkerHasCapacity() { return m_mtl->m_bPreloadWorker && m_mtl->m_preloadPending.size() < 16; }
bool IDirect3DDevice9::ShaderPreloadWorkerHasWork() const { return !m_mtl->m_preloadPending.empty(); }

static bool CompileDone( CMtlShader *sh )
{
	return !sh->m_compileGroup || dispatch_group_wait( sh->m_compileGroup, DISPATCH_TIME_NOW ) == 0;
}

int IDirect3DDevice9::CollectShaderPreloadWorker()
{
	// As ToGL (m_shaderPreloadWorkerLinked): pairs counted when the worker stopped are reported here.
	int warmed = m_mtl->m_preloadLinked;
	m_mtl->m_preloadLinked = 0;
	auto &pending = m_mtl->m_preloadPending;
	for ( size_t i = 0; i < pending.size(); )
	{
		CMtlDevice::PreloadPair &p = pending[i];
		if ( !CompileDone( p.vs->m_shader ) || !CompileDone( p.ps->m_shader ) )
		{
			i++;
			continue;
		}
		if ( p.vs->m_shader->m_library && p.ps->m_shader->m_library )
			warmed++;
		p.vs->Release();
		p.ps->Release();
		pending[i] = pending.back();
		pending.pop_back();
	}
	return warmed;
}

void IDirect3DDevice9::StopShaderPreloadWorker()
{
	// Nothing to stop (the compiles finish on their own); let go of the pairs.
	m_mtl->m_preloadLinked += CollectShaderPreloadWorker();
	for ( CMtlDevice::PreloadPair &p : m_mtl->m_preloadPending )
	{
		p.vs->Release();
		p.ps->Release();
	}
	m_mtl->m_preloadPending.clear();
	m_mtl->m_bPreloadWorker = false;
}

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

// -mtl_test_pipelinekey (tests only): a pixel shader is destroyed and another one made, which the allocator
// usually places at the same address; the pipeline cache must not hand the new shader the old one's pipeline.
void MtlTestPipelineKey( CMtlDevice *dev, IDirect3DDevice9 *d3d )
{
	// vs_2_0: dcl_position v0; mov oPos, v0.   ps_2_0: def c0, r, g, 0, 1; mov oC0, c0.
	static const DWORD vsCode[] = { 0xFFFE0200, 0x0200001F, 0x80000000, 0x900F0000, 0x02000001, 0xC00F0000, 0x90E40000, 0x0000FFFF };
	const float one = 1.0f, zero = 0.0f;
	DWORD psRed[] = { 0xFFFF0200, 0x05000051, 0xA00F0000, 0, 0, 0, 0, 0x02000001, 0x800F0800, 0xA0E40000, 0x0000FFFF };
	DWORD psGreen[ARRAYSIZE( psRed )];
	memcpy( &psRed[3], &one, 4 ); memcpy( &psRed[4], &zero, 4 ); memcpy( &psRed[5], &zero, 4 ); memcpy( &psRed[6], &one, 4 );
	memcpy( psGreen, psRed, sizeof( psRed ) );
	memcpy( &psGreen[3], &zero, 4 ); memcpy( &psGreen[4], &one, 4 );

	IDirect3DVertexShader9 *vs = nullptr;
	IDirect3DPixelShader9 *psA = nullptr, *psB = nullptr;
	char label[] = "pipelinekey test";
	if ( d3d->CreateVertexShader( vsCode, &vs, "mtltest_vs", label ) != S_OK || d3d->CreatePixelShader( psRed, &psA, "mtltest_red_ps", label ) != S_OK )
	{
		Warning( "tometal: pipeline key test: shaders failed\n" );
		return;
	}
	MtlPipelineKey key;
	memset( &key, 0, sizeof( key ) );
	key.colorFormats[0] = (uint32)MTLPixelFormatBGRA8Unorm;
	key.samples = 1;
	key.writeMask[0] = 0xF;
	key.vs = MtlShaderKeyId( vs->m_shader );
	key.ps = MtlShaderKeyId( psA->m_shader );
	id<MTLRenderPipelineState> red = dev->GetPipeline( key, vs->m_shader, psA->m_shader, nullptr );
	const void *addrA = psA->m_shader;
	const uint64 hashA = psA->m_shader->m_hash;
	psA->Release( 0 );
	d3d->CreatePixelShader( psGreen, &psB, "mtltest_green_ps", label );
	size_t before;
	{
		std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
		before = dev->m_pipelines.size();
	}
	dev->BeginCommandBuffer();		// where the cache drops the pipelines of destroyed shaders
	size_t after;
	{
		std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
		after = dev->m_pipelines.size();
	}
	MtlLog( "pipeline key test: pipeline keys %u before the purge, %u after\n", (uint)before, (uint)after );
	key.ps = MtlShaderKeyId( psB->m_shader );
	id<MTLRenderPipelineState> green = dev->GetPipeline( key, vs->m_shader, psB->m_shader, nullptr );
	MtlLog( "pipeline key test: red shader %p (msl %016llx), green shader %p (msl %016llx), same address %s; pipelines %s\n",
		addrA, (unsigned long long)hashA, (void *)psB->m_shader, (unsigned long long)psB->m_shader->m_hash,
		addrA == (const void *)psB->m_shader ? "yes" : "no",
		( red && green && red == green ) ? "SAME: the green shader would draw with the red shader's pipeline" : ( red && green ) ? "different (correct)" : "missing" );
	psB->Release( 0 );
	vs->Release( 0 );
}
