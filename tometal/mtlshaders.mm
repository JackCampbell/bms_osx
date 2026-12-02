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
#include "mtlxlatcache.h"
#include <functional>
#include "../togl/linuxwin/dx9asmtogl2.h"
#include "tier0/icommandline.h"
#include "tier1/utlbuffer.h"
#include "tier1/strtools.h"
#include "tier1/fmtstr.h"
#include "filesystem.h"
#include <dlfcn.h>
#include <deque>
#include <mach-o/loader.h>
#include <pthread.h>
#include <sys/sysctl.h>
#include <errno.h>
#include <copyfile.h>
#include <dirent.h>
#include <signal.h>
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
static ConVar mtl_prebuild_siblings( "mtl_prebuild_siblings", "1", FCVAR_NONE, "tometal: also pre-build the siblings of the recorded pipelines whose shaders the game made, along the dynamic combos that follow runtime state (fog, cascaded shadows, light buffer quality, depth to dest alpha, fast path): 0 = off (what is queued is dropped; -mtl_noprebuild_siblings: off from the start)" );
static ConVar mtl_prebuild_siblings_max( "mtl_prebuild_siblings_max", "8000", FCVAR_NONE, "tometal: at most this many sibling pipelines pre-built per session" );
static ConVar mtl_prebuild_siblings_inflight( "mtl_prebuild_siblings_inflight", "4", FCVAR_NONE, "tometal: sibling pipelines handed to the Metal compiler at once (the recipe lists use up to 12)" );
#include "mtlsiblingaxes.h"
static ConVar mtl_async_pipelines("mtl_async_pipelines", "1", FCVAR_NONE, "tometal: a pipeline the render thread does not have yet: 1 = built in the background, the draws that need it skipped until it is ready (no frame waits for the compiler); 0 = built on the render thread, the frame waiting for it" );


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

// ================================================================================================
// Shader creation: translation workers and the translation cache
// ================================================================================================
//
// The material system makes every dynamic combo of a static combo set when it loads the set: thousands of
// shaders per map load, on its own thread. Translating each one there (ToGL's translator behind one mutex,
// the MSL rewrite, the shipped-library lookup) was 11-13 s of loading-screen frames at a first save load.
// Now:
// - Creation copies the D3D9 tokens and queues the shader. tometal's workers, one translator each, do the rest
//   in parallel, while the map goes on loading.
// - A draw that binds a shader no worker has reached yet translates it right there (one shader, as before);
//   one a worker is translating waits for it (MtlShaderReady).
// - Each translation is kept on disk (<game write path>/mtlshadercache/<build>.bin), keyed by a hash of the tokens
//   and of the translation's other inputs (stage, shadow and centroid masks, debug label), in a file of the
//   libtometal build (named after and stamped with its LC_UUID: the translator, the rewriter and their options all
//   live in it, so any change to them uses a new file, and games of two builds never write into each other's). A later launch takes the metadata and the MSL hash from it and skips
//   both translation steps. The MSL text is stored only for the shaders the shipped libraries lack: those
//   compile from it (newLibraryWithSource; the compiled form is in Metal's own per-app cache, keyed by the
//   source). A shipped shader's function comes from the shipped library, as before.
//
// -mtl_xlat_threads <n>: workers (default: performance cores - 1, 2..8); 0 translates on the creating thread,
// as before. -mtl_noxlatcache: no translation cache. The shader dumps (-mtl_dump_shaders and
// -mtl_dump_new_shaders, mtl_dump_shaders) bypass the cache: they need the GLSL.

static CMtlShader *MtlCreateShaderImpl( CMtlDevice *dev, const DWORD *pFunction, bool vertex, const char *pShaderName, const char *pDebugLabel );
static bool ModWritePath( const char *file, char *out, int len );
static void MtlTranslateShader( CMtlDevice *dev, CMtlShader *sh, const uint32 *tokens, uint32 count, bool drawPath );
static void FinishShader( CMtlDevice *dev, CMtlShader *sh, bool fromCache, uint64 key, uint64 check, bool cacheable );

// Where translation time goes (summed over every thread that translates), logged every 1000 shaders.
static std::atomic<uint64> s_phaseUs[4];		// ToGL translation, MSL rewrite, dump, library lookup / compile submit
static std::atomic<uint> s_phaseShaders{ 0 };
static inline uint64 PhaseNowUs() { return (uint64)( Plat_FloatTime() * 1e6 ); }

std::atomic<int64> g_mtlShaderTextBytes{ 0 };	// shader source text freed after creation (mtl_stats)

// --- the workers ---

struct MtlXlatPool
{
	std::mutex					mutex;
	std::condition_variable		work;		// workers: a shader was queued, or stop
	std::condition_variable		done;		// MtlShaderWaitReady: a translation finished
	std::deque<CMtlShader *>	queue;		// each holds a reference
	std::vector<std::thread>	threads;
	bool						stop = false;
	CMtlDevice					*dev = nullptr;
};
static MtlXlatPool s_pool;
static std::atomic<uint> s_xlatBackground{ 0 }, s_xlatInline{ 0 }, s_xlatCreator{ 0 };	// translations by workers / draw path / creating thread
static std::atomic<uint64> s_xlatWorkerUs{ 0 };			// worker time spent translating
static std::atomic<uint64> s_drawWaitUs{ 0 };			// draw path: time waiting for or doing translations (this frame)
static std::atomic<uint> s_drawWaits{ 0 }, s_drawInline{ 0 };
static std::atomic<uint64> s_drawWaitUsTotal{ 0 };
static std::atomic<uint> s_drawWaitsTotal{ 0 };
static std::atomic<int> s_queued{ 0 };					// shaders waiting for a worker
static std::atomic<int> s_queuedMax{ 0 };

static void MtlShaderDropRef( CMtlShader *sh )
{
	if ( sh->m_refs.fetch_sub( 1, std::memory_order_acq_rel ) == 1 )
		delete sh;
}

static void MtlFinishXlat( CMtlShader *sh )
{
	{
		std::lock_guard<std::mutex> lock( s_pool.mutex );
		sh->m_xlatState.store( kMtlXlatDone, std::memory_order_release );
	}
	s_pool.done.notify_all();
}

static void MtlXlatWorker( int index )
{
	pthread_set_qos_class_self_np( QOS_CLASS_USER_INITIATED, 0 );
	char name[32];
	V_snprintf( name, sizeof( name ), "tometal.xlat.%d", index );
	pthread_setname_np( name );
	for ( ;; )
	{
		CMtlShader *sh;
		{
			std::unique_lock<std::mutex> lock( s_pool.mutex );
			s_pool.work.wait( lock, [] { return s_pool.stop || !s_pool.queue.empty(); } );
			if ( s_pool.stop )
				return;
			sh = s_pool.queue.front();
			s_pool.queue.pop_front();
		}
		s_queued--;
		int expected = kMtlXlatQueued;
		if ( sh->m_xlatState.compare_exchange_strong( expected, kMtlXlatRunning, std::memory_order_acq_rel ) )
		{
			const uint64 t0 = PhaseNowUs();
			@autoreleasepool
			{
				MtlTranslateShader( s_pool.dev, sh, sh->m_tokens.data(), (uint32)sh->m_tokens.size(), false );
			}
			s_xlatWorkerUs += PhaseNowUs() - t0;
			s_xlatBackground++;
			MtlFinishXlat( sh );
		}
		MtlShaderDropRef( sh );		// the queue's reference
	}
}

static int MtlXlatThreadCount()
{
	int n = CommandLine()->ParmValue( "-mtl_xlat_threads", -1 );
	if ( n < 0 )
	{
		int perf = 0;
		size_t len = sizeof( perf );
		if ( sysctlbyname( "hw.perflevel0.physicalcpu", &perf, &len, nullptr, 0 ) != 0 || perf <= 0 )
			perf = (int)std::thread::hardware_concurrency() / 2;
		n = MIN( 8, MAX( 2, perf - 1 ) );
	}
	return MIN( n, 32 );
}

static void MtlXlatStart( CMtlDevice *dev )
{
	s_pool.dev = dev;
	if ( !s_pool.threads.empty() )
		return;		// still running (no Shutdown since)
	const int n = MtlXlatThreadCount();
	for ( int i = 0; i < n; i++ )
		s_pool.threads.emplace_back( MtlXlatWorker, i );
	MtlLog( "shader translation: %d worker threads\n", n );
}

void MtlShaderWorkersStop()
{
	{
		std::lock_guard<std::mutex> lock( s_pool.mutex );
		s_pool.stop = true;
	}
	s_pool.work.notify_all();
	for ( std::thread &t : s_pool.threads )
		t.join();
	s_pool.threads.clear();
	// Shaders still queued keep their state: a draw would translate one itself, its release cancels it.
	std::deque<CMtlShader *> left;
	{
		std::lock_guard<std::mutex> lock( s_pool.mutex );
		left.swap( s_pool.queue );
	}
	for ( CMtlShader *sh : left )
		MtlShaderDropRef( sh );
	s_queued = 0;
	// A device made later in this process starts new workers (a full mode change can make one: lane bms-metal-rv3, item 7).
	std::lock_guard<std::mutex> lock( s_pool.mutex );
	s_pool.stop = false;
}

void MtlShaderWaitReady( CMtlShader *sh )
{
	const uint64 t0 = PhaseNowUs();
	int expected = kMtlXlatQueued;
	if ( sh->m_xlatState.compare_exchange_strong( expected, kMtlXlatRunning, std::memory_order_acq_rel ) )
	{
		// No worker has started it: translate it here (the queue drops it when it gets to it).
		@autoreleasepool
		{
			MtlTranslateShader( s_pool.dev, sh, sh->m_tokens.data(), (uint32)sh->m_tokens.size(), true );
		}
		s_xlatInline++;
		s_drawInline++;
		MtlFinishXlat( sh );
	}
	else
	{
		std::unique_lock<std::mutex> lock( s_pool.mutex );
		s_pool.done.wait( lock, [sh] { return sh->m_xlatState.load( std::memory_order_acquire ) == kMtlXlatDone; } );
	}
	const uint64 us = PhaseNowUs() - t0;
	s_drawWaitUs += us;
	s_drawWaits++;
	s_drawWaitUsTotal += us;
	s_drawWaitsTotal++;
}

void MtlReleaseShader( CMtlShader *sh )
{
	int expected = kMtlXlatQueued;
	if ( !sh->m_xlatState.compare_exchange_strong( expected, kMtlXlatCancelled, std::memory_order_acq_rel ) &&
		expected == kMtlXlatRunning )
	{
		std::unique_lock<std::mutex> lock( s_pool.mutex );
		s_pool.done.wait( lock, [sh] { return sh->m_xlatState.load( std::memory_order_acquire ) == kMtlXlatDone; } );
	}
	if ( sh->m_compileGroup )
		dispatch_group_wait( sh->m_compileGroup, DISPATCH_TIME_FOREVER );	// let an in-flight compile finish first
	MtlShaderDropRef( sh );
}

void MtlShaderTakeStats( uint64 *waitUs, uint *waits, uint *inline_ )
{
	*waitUs = s_drawWaitUs.exchange( 0 );
	*waits = s_drawWaits.exchange( 0 );
	*inline_ = s_drawInline.exchange( 0 );
}

// --- the translation cache ---

// The file: one per libtometal build in <write path>/mtlshadercache/, under a lock every process takes (mtlxlatcache.cpp).
typedef MtlXlatCache::Record MtlXlatRecord;
typedef MtlXlatCache::Entry MtlXlatEntry;

static std::mutex s_cacheMutex;
static std::unordered_map<uint64, MtlXlatEntry> s_cache;	// by key (guarded by s_cacheMutex)
static std::string s_cacheAppend;							// records not written yet, kept until a save succeeds (s_cacheMutex)
static size_t s_cacheBytes = 0;							// the file's bytes and s_cacheAppend's: the size cap (s_cacheMutex)
static MtlXlatCache::File s_cacheFile;					// used by the load and then only on s_cacheQueue
static bool s_cacheOn = false;
static dispatch_group_t s_cacheLoad = nullptr;			// left when the file has been read
static dispatch_queue_t s_cacheQueue = nullptr;			// writes
static std::atomic<uint> s_cacheHits{ 0 }, s_cacheMisses{ 0 }, s_cacheStored{ 0 }, s_cacheLoaded{ 0 }, s_cacheSaveFailures{ 0 };
// -mtl_test_savefail <n> (tests): the first n saves of the translation cache and of the recipe list fail part-way, as on a
// full disk; what they held must be written by a later save.
static std::atomic<int> s_testCacheSaveFails{ -1 }, s_testRecipeSaveFails{ -1 };
static bool MtlTestSaveFails( std::atomic<int> &left )
{
	int n = left.load();
	if ( n < 0 )
		left = n = CommandLine()->ParmValue( "-mtl_test_savefail", 0 );
	while ( n > 0 && !left.compare_exchange_weak( n, n - 1 ) ) {}
	return n > 0;
}

static bool MtlBuildId( uint8 out[16] )
{
	Dl_info info;
	if ( !dladdr( (const void *)&MtlShaderWaitReady, &info ) || !info.dli_fbase )
		return false;
	const mach_header_64 *mh = (const mach_header_64 *)info.dli_fbase;
	if ( mh->magic != MH_MAGIC_64 )
		return false;
	const load_command *lc = (const load_command *)( mh + 1 );
	for ( uint32 i = 0; i < mh->ncmds; i++ )
	{
		if ( lc->cmd == LC_UUID )
		{
			memcpy( out, ( (const uuid_command *)lc )->uuid, 16 );
			return true;
		}
		lc = (const load_command *)( (const char *)lc + lc->cmdsize );
	}
	return false;
}

static void XlatKey( const CMtlShader *sh, const uint32 *tokens, uint32 count, uint64 *key, uint64 *check )
{
	uint64 a = 1469598103934665603ull, b = 0x9E3779B97F4A7C15ull;
	auto mix = [&]( uint32 w )
	{
		a = ( a ^ w ) * 1099511628211ull;
		b = ( b ^ w ) * 0xBF58476D1CE4E5B9ull;
		b ^= b >> 29;
	};
	for ( uint32 i = 0; i < count; i++ )
		mix( tokens[i] );
	mix( count );
	mix( sh->m_bVertex ? 1 : 0 );
	mix( (uint32)sh->m_shadowSamplerMask );
	mix( sh->m_centroidMask );
	for ( unsigned char c : sh->m_label )
		mix( c );
	mix( (uint32)sh->m_label.size() );
	*key = a;
	*check = b;
}

// Waits for the device before this one's cache work (a second device in the process: lane bms-metal-rv3, item 7) and
// forgets its translations: Shutdown wrote them (MtlShaderCacheSave( true )), and the new device reads the file again.
void MtlShaderCacheShutdown()
{
	if ( s_cacheLoad )
		dispatch_group_wait( s_cacheLoad, DISPATCH_TIME_FOREVER );
	if ( s_cacheQueue )
		dispatch_sync( s_cacheQueue, ^{} );
	std::lock_guard<std::mutex> lock( s_cacheMutex );
	s_cacheOn = false;
	s_cache.clear();
	std::string().swap( s_cacheAppend );
	s_cacheBytes = 0;
}

void MtlShaderCacheInit( CMtlDevice *dev )
{
	MtlShaderCacheShutdown();
	s_pool.dev = dev;
	s_cacheHits = s_cacheMisses = s_cacheStored = s_cacheLoaded = s_cacheSaveFailures = 0;
	char dir[MAX_PATH], legacy[MAX_PATH];
	struct { uint8 b[16]; } build;		// (blocks copy structs, not arrays)
	const bool dumping = CommandLine()->FindParm( "-mtl_dump_shaders" ) || CommandLine()->FindParm( "-mtl_dump_new_shaders" );
	if ( !CommandLine()->FindParm( "-mtl_noxlatcache" ) && !dumping && MtlBuildId( build.b ) &&
		ModWritePath( "mtlshadercache", dir, sizeof( dir ) ) && ModWritePath( "mtlshadercache.bin", legacy, sizeof( legacy ) ) )
	{
		s_cacheOn = true;
		if ( !s_cacheQueue )
			s_cacheQueue = dispatch_queue_create( "tometal.xlatcache", dispatch_queue_attr_make_with_qos_class( DISPATCH_QUEUE_SERIAL, QOS_CLASS_UTILITY, 0 ) );
		// Read in the background: the first workers wait for it, shaderapi's thread never does.
		if ( !s_cacheLoad )
			s_cacheLoad = dispatch_group_create();
		std::string dirPath = dir, legacyPath = legacy;
		dispatch_group_async( s_cacheLoad, dispatch_get_global_queue( QOS_CLASS_USER_INITIATED, 0 ), ^
		{
			const double t0 = Plat_FloatTime();
			std::unordered_map<uint64, MtlXlatEntry> loaded;
			bool torn = false;
			const bool ok = s_cacheFile.Open( dirPath, build.b, 14, legacyPath ) && s_cacheFile.Load( &loaded, &torn );
			{
				std::lock_guard<std::mutex> lock( s_cacheMutex );
				for ( auto &it : loaded )
					s_cache.emplace( it.first, std::move( it.second ) );
				s_cacheBytes = s_cacheFile.Bytes() + s_cacheAppend.size();
				s_cacheLoaded = (uint)loaded.size();
			}
			MtlLog( "shader translation cache: %u translations from %s (%.0f ms)%s\n", s_cacheLoaded.load(), s_cacheFile.Path().c_str(),
				( Plat_FloatTime() - t0 ) * 1000.0, !ok ? ", unreadable" : torn ? ", a damaged or cut-short end is not used (rewritten at the next save)" : "" );
		} );
	}
	if ( MtlXlatThreadCount() > 0 )
		MtlXlatStart( dev );
}

static bool MtlShaderCacheFind( uint64 key, uint64 check, MtlXlatEntry *out )
{
	if ( !s_cacheOn )
		return false;
	dispatch_group_wait( s_cacheLoad, DISPATCH_TIME_FOREVER );
	std::lock_guard<std::mutex> lock( s_cacheMutex );
	auto it = s_cache.find( key );
	if ( it == s_cache.end() || it->second.rec.check != check )
		return false;
	*out = it->second;
	return true;
}

static void MtlShaderCacheStore( const MtlXlatRecord &rec, const std::string &msl )
{
	if ( !s_cacheOn )
		return;
	std::lock_guard<std::mutex> lock( s_cacheMutex );
	if ( s_cacheBytes + sizeof( rec ) + msl.size() > MtlXlatCache::kMaxFile )
		return;
	MtlXlatEntry &e = s_cache[rec.key];
	e.rec = rec;
	e.msl = msl;
	const size_t before = s_cacheAppend.size();
	MtlXlatCache::AppendRecord( &s_cacheAppend, rec, msl );
	s_cacheBytes += s_cacheAppend.size() - before;
	s_cacheStored++;
}

void MtlShaderCacheSave( bool wait )
{
	if ( !s_cacheOn )
		return;
	dispatch_block_t block = ^
	{
		dispatch_group_wait( s_cacheLoad, DISPATCH_TIME_FOREVER );
		std::string batch;
		{
			std::lock_guard<std::mutex> lock( s_cacheMutex );
			if ( s_cacheAppend.empty() )
				return;
			batch = s_cacheAppend;
		}
		// Only a missing or unusable file is written whole: then every translation known goes in.
		auto serializeAll = []( std::string *out )
		{
			std::lock_guard<std::mutex> lock( s_cacheMutex );
			for ( const auto &it : s_cache )
				MtlXlatCache::AppendRecord( out, it.second.rec, it.second.msl );
		};
		std::unordered_map<uint64, MtlXlatEntry> theirs;
		bool rewrote = false;
		if ( MtlTestSaveFails( s_testCacheSaveFails ) )
		{
			s_cacheFile.m_testShortWrite = (long)( batch.size() / 2 );
			MtlLog( "test (-mtl_test_savefail): this translation cache save stops after %ld bytes\n", s_cacheFile.m_testShortWrite );
		}
		const bool ok = s_cacheFile.Save( batch, serializeAll, &theirs, &rewrote );
		std::lock_guard<std::mutex> lock( s_cacheMutex );
		if ( !ok )
		{
			// Kept for the next save (the file is as it was before this one).
			if ( s_cacheSaveFailures++ == 0 )
				Warning( "tometal: the shader translation cache %s could not be written; trying again at the next save\n", s_cacheFile.Path().c_str() );
			return;
		}
		if ( rewrote || s_cacheSaveFailures || theirs.size() || mtl_debug.GetInt() )
			MtlLog( "shader translation cache: %zu bytes saved (%s)%s\n", batch.size(), rewrote ? "the file written whole" : "appended",
				theirs.size() ? CFmtStr( "; %u translations other games added taken in", (uint)theirs.size() ).Get() : "" );
		s_cacheAppend.erase( 0, batch.size() );		// records stored meanwhile stay for the next save
		for ( auto &it : theirs )						// other games of this build added these
			s_cache.emplace( it.first, std::move( it.second ) );
		s_cacheBytes = s_cacheFile.Bytes() + s_cacheAppend.size();
	};
	if ( wait )
		dispatch_sync( s_cacheQueue, block );
	else
		dispatch_async( s_cacheQueue, block );
}

void MtlShaderStatsLine( char *buf, int len )
{
	V_snprintf( buf, len, "shader translation: %u by workers (%.0f ms), %u in draws, %u on the creating thread, %d queued (most %d); "
		"draws waited for %u (%.1f ms in all); cache %u hits, %u misses, %u stored, %u failed saves",
		s_xlatBackground.load(), s_xlatWorkerUs.load() / 1000.0, s_xlatInline.load(), s_xlatCreator.load(), s_queued.load(), s_queuedMax.load(),
		s_drawWaitsTotal.load(), s_drawWaitUsTotal.load() / 1000.0, s_cacheHits.load(), s_cacheMisses.load(), s_cacheStored.load(), s_cacheSaveFailures.load() );
}

// --- creation ---

// The D3D9 token stream's length in DWORDs, through the end token, from the lengths shader model 2.0 and later
// encode in each instruction token (bits 24-27; a comment's in bits 16-30). 0 for an older or malformed stream.
static uint32 MtlShaderTokenCount( const DWORD *p )
{
	if ( ( ( p[0] >> 8 ) & 0xFF ) < 2 )
		return 0;
	const uint32 kMaxTokens = 1u << 22;
	for ( uint32 i = 1; i < kMaxTokens; )
	{
		const uint32 tok = p[i];
		if ( tok == 0x0000FFFF )
			return i + 1;
		if ( ( tok & 0xFFFF ) == 0xFFFE )
			i += 1 + ( ( tok >> 16 ) & 0x7FFF );
		else
			i += 1 + ( ( tok >> 24 ) & 0x0F );
	}
	return 0;
}

static CMtlShader *MtlCreateShader( CMtlDevice *dev, const DWORD *pFunction, bool vertex, const char *pShaderName, const char *pDebugLabel )
{
	const double t0 = Plat_FloatTime();
	CMtlShader *sh = MtlCreateShaderImpl( dev, pFunction, vertex, pShaderName, pDebugLabel );
	dev->m_shaderCreateUs += (uint64)( ( Plat_FloatTime() - t0 ) * 1e6 );
	dev->m_shaderCreates++;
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
	memset( sh->m_attribMap, 0xBB, sizeof( sh->m_attribMap ) );
	if ( pDebugLabel )
		sscanf( pDebugLabel, "%*s %*s %*s %d %*s %d", &sh->m_staticIndex, &sh->m_dynamicIndex );

	// On a worker: the caller's tokens are copied (shaderapi frees them). A stream whose length is not known
	// (before shader model 2.0), or no workers: translated here, as before.
	const uint32 count = MtlShaderTokenCount( pFunction );
	if ( count && !s_pool.threads.empty() )
	{
		sh->m_tokens.assign( (const uint32 *)pFunction, (const uint32 *)pFunction + count );
		sh->m_xlatState.store( kMtlXlatQueued, std::memory_order_relaxed );
		sh->m_refs.fetch_add( 1, std::memory_order_relaxed );		// the queue's
		{
			std::lock_guard<std::mutex> lock( s_pool.mutex );
			s_pool.queue.push_back( sh );
		}
		const int q = ++s_queued;
		if ( q > s_queuedMax.load( std::memory_order_relaxed ) )
			s_queuedMax = q;
		s_pool.work.notify_one();
		return sh;
	}
	@autoreleasepool		// shaderapi's preload worker makes shaders on a thread with no pool of its own
	{
		MtlTranslateShader( dev, sh, (const uint32 *)pFunction, count, false );
	}
	s_xlatCreator++;
	if ( sh->m_bXlatFailed )
	{
		delete sh;
		return nullptr;
	}
	return sh;
}

// ToGL's translator, then the MSL rewrite: the GLSL, MSL, metadata and MSL hash of sh. false if either fails.
static bool MtlTranslateText( CMtlShader *sh, const uint32 *tokens, uint64 *tPhase )
{
	const bool vertex = sh->m_bVertex;
	// ToGL's options on this Mac: env params; for vertex shaders the z/y fixups (whose lines the MSL
	// rewriter removes: they only emit the gl_Position plumbing) and gl_ClipVertex (native clip vertex
	// mode); GL_ARB_shader_texture_lod. No bone UBO (legacy profile) and no sRGB suffix (gamma writes).
	uint options = D3DToGL_OptionUseEnvParams | D3DToGL_OptionLegacyTextureLOD;
	if ( vertex )
		options |= D3DToGL_OptionDoFixupZ | D3DToGL_OptionDoFixupY | D3DToGL_OptionDoUserClipPlanes;

	// One translator per thread (it keeps its state in itself), so the workers translate in parallel.
	static thread_local D3DToGL *t_translator = nullptr;
	if ( !t_translator )
		t_translator = new D3DToGL;
	CUtlBuffer tempbuf( 3000, vertex ? 500000 : 50000, CUtlBuffer::TEXT_BUFFER );
	tempbuf.EnsureCapacity( vertex ? 500000 : 50000 );
	bool bVertexShader = false;
	const int result = t_translator->TranslateShader( (uint32 *)tokens, &tempbuf, &bVertexShader, options,
		vertex ? -1 : sh->m_shadowSamplerMask, sh->m_centroidMask, sh->m_label.empty() ? nullptr : (char *)sh->m_label.c_str() );
	if ( result != DISASM_OK || bVertexShader != vertex )
	{
		Warning( "tometal: translation failed for %s %s\n", sh->m_name.c_str(), sh->m_label.c_str() );
		return false;
	}
	sh->m_glsl = (const char *)tempbuf.Base();
	ParseMetadata( sh->m_glsl.c_str(), sh );
	{ const uint64 t = PhaseNowUs(); s_phaseUs[0] += t - *tPhase; *tPhase = t; }

	std::string error;
	MSLShaderInfo info;
	if ( !GLSLToMSL( sh->m_glsl, vertex, &sh->m_msl, &error, &info ) )
	{
		Warning( "tometal: MSL rewrite failed for %s %s: %s\n", sh->m_name.c_str(), sh->m_label.c_str(), error.c_str() );
		return false;
	}
	sh->m_attribMask = info.attribMask;
	sh->m_bWritesDepth = info.writesDepth;
	sh->m_bUsesClip = info.usesClip;
	if ( !vertex )
		sh->m_fragDataMask = info.fragDataMask;
	sh->m_hash = HashString( sh->m_msl );
	{ const uint64 t = PhaseNowUs(); s_phaseUs[1] += t - *tPhase; *tPhase = t; }
	return true;
}

// Metadata from the translation cache, or ToGL -> GLSL -> MSL; then the shipped library or a compile.
static void MtlTranslateShader( CMtlDevice *dev, CMtlShader *sh, const uint32 *tokens, uint32 count, bool drawPath )
{
	const bool vertex = sh->m_bVertex;
	uint64 tPhase = PhaseNowUs();
	static const bool s_bDumpFromStart = CommandLine()->FindParm( "-mtl_dump_shaders" ) != 0;
	const bool dumping = s_bDumpFromStart || mtl_dump_shaders.GetBool();
	uint64 key = 0, check = 0;
	MtlXlatEntry cached;
	bool fromCache = false;
	if ( s_cacheOn && count && !dumping )
	{
		XlatKey( sh, tokens, count, &key, &check );
		if ( MtlShaderCacheFind( key, check, &cached ) && ( cached.rec.flags & 1 ) == ( vertex ? 1u : 0u ) &&
			( cached.rec.mslLen || dev->ShippedLibrary( cached.rec.mslHash ) ) )
		{
			const MtlXlatRecord &r = cached.rec;
			sh->m_highWater = r.highWater;
			sh->m_highWaterBone = r.highWaterBone;
			sh->m_samplerMask = r.samplerMask;
			sh->m_samplerTypes = r.samplerTypes;
			sh->m_fragDataMask = r.fragDataMask;
			sh->m_attribMask = r.attribMask;
			memcpy( sh->m_attribMap, r.attribMap, sizeof( sh->m_attribMap ) );
			sh->m_bWritesDepth = ( r.flags & 2 ) != 0;
			sh->m_bUsesClip = ( r.flags & 4 ) != 0;
			sh->m_hash = r.mslHash;
			sh->m_msl.swap( cached.msl );
			fromCache = true;
			s_cacheHits++;
			// -mtl_xlatcache_verify (tests): translate it anyway and compare with what the cache gave.
			static const bool s_bVerify = CommandLine()->FindParm( "-mtl_xlatcache_verify" ) != 0;
			if ( s_bVerify )
			{
				CMtlShader t;
				t.m_bVertex = vertex;
				t.m_name = sh->m_name;
				t.m_label = sh->m_label;
				t.m_centroidMask = sh->m_centroidMask;
				t.m_shadowSamplerMask = sh->m_shadowSamplerMask;
				uint64 tv = PhaseNowUs();
				const bool ok = MtlTranslateText( &t, tokens, &tv );
				const bool same = ok && t.m_hash == sh->m_hash && t.m_highWater == sh->m_highWater && t.m_highWaterBone == sh->m_highWaterBone &&
					t.m_samplerMask == sh->m_samplerMask && t.m_samplerTypes == sh->m_samplerTypes && t.m_fragDataMask == sh->m_fragDataMask &&
					t.m_attribMask == sh->m_attribMask && !memcmp( t.m_attribMap, sh->m_attribMap, sizeof( t.m_attribMap ) ) &&
					t.m_bWritesDepth == sh->m_bWritesDepth && t.m_bUsesClip == sh->m_bUsesClip && ( sh->m_msl.empty() || t.m_msl == sh->m_msl );
				static std::atomic<uint> s_verified{ 0 }, s_mismatches{ 0 };
				if ( !same )
				{
					s_mismatches++;
					Warning( "tometal: translation cache MISMATCH for %s %s\n", sh->m_name.c_str(), sh->m_label.c_str() );
				}
				if ( ++s_verified % 1000 == 0 )
					MtlLog( "translation cache verify: %u hits checked, %u mismatches\n", s_verified.load(), s_mismatches.load() );
			}
		}
		else
			s_cacheMisses++;
	}

	if ( !fromCache )
	{
		if ( !MtlTranslateText( sh, tokens, &tPhase ) )
		{
			sh->m_bXlatFailed = true;
			std::vector<uint32>().swap( sh->m_tokens );
			return;
		}

		// -mtl_dump_shaders records from the first shader on (startup preload runs before cfgs execute).
		if ( dumping )
			DumpShader( sh );
		{ const uint64 t = PhaseNowUs(); s_phaseUs[2] += t - tPhase; tPhase = t; }
	}
	std::vector<uint32>().swap( sh->m_tokens );

	FinishShader( dev, sh, fromCache, key, check, count != 0 && !dumping );
	s_phaseUs[3] += PhaseNowUs() - tPhase;

	// The GLSL and MSL text (about 25 KB a shader, thousands of shaders) is only needed to make the shader:
	// the metadata is parsed, the hash taken, the compile has its own copy, dumps are written.
	g_mtlShaderTextBytes += (int64)( sh->m_glsl.capacity() + sh->m_msl.capacity() );
	std::string().swap( sh->m_glsl );
	std::string().swap( sh->m_msl );

	const uint n = ++s_phaseShaders;
	if ( n % 1000 == 0 )
		MtlLog( "%u shaders translated (%u from the shipped library, %u compiled; %u from the translation cache): translate %.0f ms, rewrite %.0f ms, dump %.0f ms, library %.0f ms (summed over threads)\n",
			n, dev->m_shadersShipped.load(), dev->m_shadersCompiled.load(), s_cacheHits.load(),
			s_phaseUs[0] / 1000.0, s_phaseUs[1] / 1000.0, s_phaseUs[2] / 1000.0, s_phaseUs[3] / 1000.0 );
}

// The shipped library's function, or the compile started; the translation remembered.
static void FinishShader( CMtlDevice *dev, CMtlShader *sh, bool fromCache, uint64 key, uint64 check, bool cacheable )
{
	const bool vertex = sh->m_bVertex;
	auto remember = [&]( bool stored )
	{
		if ( fromCache || !cacheable )
			return;
		MtlXlatRecord r;
		memset( &r, 0, sizeof( r ) );
		r.key = key;
		r.check = check;
		r.mslHash = sh->m_hash;
		r.mslLen = stored ? (uint32)sh->m_msl.size() : 0;
		r.flags = ( vertex ? 1 : 0 ) | ( sh->m_bWritesDepth ? 2 : 0 ) | ( sh->m_bUsesClip ? 4 : 0 );
		r.highWater = sh->m_highWater;
		r.highWaterBone = sh->m_highWaterBone;
		r.samplerMask = sh->m_samplerMask;
		r.samplerTypes = sh->m_samplerTypes;
		r.fragDataMask = sh->m_fragDataMask;
		r.attribMask = sh->m_attribMask;
		memcpy( r.attribMap, sh->m_attribMap, sizeof( r.attribMap ) );
		MtlShaderCacheStore( r, stored ? sh->m_msl : std::string() );
	};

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
			remember( false );
			dev->SiblingRegister( sh );
			return;
		}
	}
	if ( sh->m_msl.empty() )
	{
		// Cached as shipped, and the shipped library has no such function after all: nothing to compile.
		Warning( "tometal: no function for %s %s\n", sh->m_name.c_str(), sh->m_label.c_str() );
		sh->m_bXlatFailed = true;
		return;
	}
	dev->m_shadersCompiled++;
	remember( true );
	// -mtl_dump_new_shaders records only what the shipped libraries lack (to grow the corpus cheaply).
	static const bool s_bDumpFromStart = CommandLine()->FindParm( "-mtl_dump_shaders" ) != 0;
	static const bool s_bDumpNew = CommandLine()->FindParm( "-mtl_dump_new_shaders" ) != 0;
	if ( s_bDumpNew && !s_bDumpFromStart && !mtl_dump_shaders.GetBool() && !sh->m_glsl.empty() )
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
}

static std::atomic<uint64> s_shaderWaitUs{ 0 };

bool MtlCompileShader( CMtlDevice *dev, CMtlShader *shader )
{
	MtlShaderReady( shader );
	if ( shader->m_bXlatFailed )
		return false;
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
	if ( shader->m_xlatState.load( std::memory_order_acquire ) != kMtlXlatDone )
		return false;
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
// per process. Every check (and deletion), open and replacement of a shard holds an flock on <dir>/.lock, a file
// that is never replaced, in every game on the install (lane bms-metal-rv3, item 8): a reader can no longer see a new
// shard with the old record and delete it. Adding to a shard reads it, adds and serializes outside the lock, then
// replaces it only if its record is still the one read; if another game replaced it meanwhile, the additions are
// made again on top of that game's shard, so neither game's pipelines are lost.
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

// Removes a directory of plain files (the .open-<pid> clones).
void MtlRemoveTree( const char *dir )
{
	if ( DIR *d = opendir( dir ) )
	{
		while ( dirent *de = readdir( d ) )
			if ( de->d_name[0] != '.' || ( de->d_name[1] && ( de->d_name[1] != '.' || de->d_name[2] ) ) )
				unlink( CFmtStr( "%s/%s", dir, de->d_name ).Get() );
		closedir( d );
	}
	rmdir( dir );
}

// The archive directory's lock (see above), held for the object's life.
struct MtlArchiveLock
{
	int fd = -1;
	explicit MtlArchiveLock( const std::string &dir )
	{
		fd = open( ( dir + "/.lock" ).c_str(), O_RDWR | O_CREAT, 0644 );
		if ( fd >= 0 )
			while ( flock( fd, LOCK_EX ) != 0 && errno == EINTR ) {}
	}
	~MtlArchiveLock()
	{
		if ( fd >= 0 )
		{
			flock( fd, LOCK_UN );
			close( fd );
		}
	}
};

// The shard's URL for MTLBinaryArchiveDescriptor if the file exists and passes its check, else nil (deleted).
// Called with the directory locked.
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

// The shard's record as it is now (all zeros without one): what a replacement checks has not changed.
static MtlArchiveSum MtlShardRecord( const char *path )
{
	char sumPath[MAX_PATH];
	V_snprintf( sumPath, sizeof( sumPath ), "%s.sum", path );
	MtlArchiveSum rec = { 0, 0, 0 };
	if ( FILE *f = fopen( sumPath, "rb" ) )
	{
		if ( fread( &rec, sizeof( rec ), 1, f ) != 1 )
			memset( &rec, 0, sizeof( rec ) );
		fclose( f );
	}
	return rec;
}

// The shard at path, checked and opened under the lock (a new empty archive if it is missing or unusable), and the
// record it was opened with.
// Whether another running game uses this archive directory (its <dir>/.game-<pid> marker, made at its start, with its
// process alive). Looked at again every 5 s at most; called with the directory locked.
static bool MtlOtherGameSharesArchive( CMtlDevice *dev )
{
	const double now = Plat_FloatTime();
	if ( now - dev->m_archiveSharedCheck < 5.0 )
		return dev->m_archiveShared;
	dev->m_archiveSharedCheck = now;
	bool shared = false;
	if ( DIR *d = opendir( dev->m_archiveDir.c_str() ) )
	{
		while ( dirent *de = readdir( d ) )
		{
			int pid = 0;
			if ( sscanf( de->d_name, ".game-%d", &pid ) != 1 || pid <= 0 || pid == (int)getpid() )
				continue;
			if ( kill( pid, 0 ) == 0 || errno != ESRCH )
				shared = true;
			else
				unlink( CFmtStr( "%s/%s", dev->m_archiveDir.c_str(), de->d_name ).Get() );		// a game that is gone
		}
		closedir( d );
	}
	if ( shared != dev->m_archiveShared )
		MtlLog( "pipeline archive: %s\n", shared ? "another game uses this install's archive; shards are opened through private clones" :
			"no other game uses this install's archive any more" );
	dev->m_archiveShared = shared;
	return shared;
}

// While another game uses the directory, Metal reads an archive through a private APFS clone of the checked shard
// (<dir>/.open-<pid>/, removed at Shutdown), not the shared path: with two games on one install, Metal crashed inside
// its archive load (-[_MTLDevice recordBinaryArchiveUsage:]: the realpath of the archive's URL failed and was not
// checked) while the other game replaced shards, with this lock held as well as without it (bms-metal-firstload). A
// game alone opens the shards themselves: a clone is a new file to the page cache, and opening clones made a warm
// start's archive lookups take about a minute on a USB disk instead of under a second.
static id<MTLBinaryArchive> MtlOpenShard( CMtlDevice *dev, const char *path, MtlArchiveSum *pRecord )
{
	MtlArchiveLock lock( dev->m_archiveDir );
	MTLBinaryArchiveDescriptor *ad = [MTLBinaryArchiveDescriptor new];
	ad.url = MtlCheckedArchiveURL( path );
	if ( ad.url && !dev->m_archivePrivateDir.empty() && MtlOtherGameSharesArchive( dev ) )
	{
		char priv[MAX_PATH];
		V_snprintf( priv, sizeof( priv ), "%s/%s.%u", dev->m_archivePrivateDir.c_str(), V_UnqualifiedFileName( path ), dev->m_archiveOpenSeq++ );
		if ( copyfile( path, priv, nullptr, COPYFILE_CLONE ) == 0 )
			ad.url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:priv]];
		else
			unlink( priv );		// (then the shared file, as before)
	}
	NSError *err = nil;
	id<MTLBinaryArchive> archive = [dev->m_device newBinaryArchiveWithDescriptor:ad error:&err];
	if ( !archive && ad.url )
		MtlLog( "pipeline archive %s unusable (%s); starting a new one\n", path, [[err localizedDescription] UTF8String] );
	if ( !archive )
		archive = [dev->m_device newBinaryArchiveWithDescriptor:[MTLBinaryArchiveDescriptor new] error:&err];
	*pRecord = ad.url ? MtlShardRecord( path ) : MtlArchiveSum{ 0, 0, 0 };
	return archive;
}

// Puts a freshly serialized shard (tmpPath) in place at path, with its record, if the shard is still the one read
// (base). *pChanged: another game replaced it since.
static bool MtlInstallArchive( const char *dir, const char *tmpPath, const char *path, const MtlArchiveSum &base, bool *pChanged )
{
	*pChanged = false;
	uint64 size, sum;
	if ( !MtlFileChecksum( tmpPath, &size, &sum ) )
		return false;
	char sumPath[MAX_PATH], sumTmp[MAX_PATH];
	V_snprintf( sumPath, sizeof( sumPath ), "%s.sum", path );
	V_snprintf( sumTmp, sizeof( sumTmp ), "%s.sum.%d.tmp", path, (int)getpid() );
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
	{
		MtlArchiveLock lock( dir );
		const MtlArchiveSum now = MtlShardRecord( path );
		if ( memcmp( &now, &base, sizeof( now ) ) != 0 )
			*pChanged = true;
		else
			ok = rename( tmpPath, path ) == 0 && rename( sumTmp, sumPath ) == 0;
	}
	if ( !ok || *pChanged )
		unlink( sumTmp );
	return ok && !*pChanged;
}

// Metal cannot always save again an archive that was saved or read back (lane bms-r12-archive). Once an archive has been
// serialized, or opened from its file, adding a pipeline whose vertex function a pipeline in it also uses makes the next
// serializeToURL fail with "expecting 'fragment' stage in pipeline no. N" (or "missing 'vertex' stage") for about a
// third of such pairs (macOS 26.5, M5 Pro; -mtl_archive_selftest: 9 of 30 pairs from the recipe list), and that archive
// then no longer finds the pipelines it held. With a different vertex function, or in a new archive saved once, it
// never fails. Every addition opens the shard from its file, so 26% of a first session's additions failed (the user's
// int35 session: 96 "left out of archive"); those pipelines were never saved and were built again every session.
// So when an addition will not serialize, the shard is made again as a new archive, saved once (RebuildShard): what
// the file holds (every known recipe of the shard, looked up in a clean read of the file), this session's additions
// to the shard, and the new pipelines. Archive queue only.
static std::vector<CMtlDevice::ArchivePending> s_shardSession[256];	// this session's additions that were written

static MTLRenderPipelineDescriptor *DescriptorFromRecipe( const MtlPipelineRecipe &r, id<MTLFunction> vfn, id<MTLFunction> ffn );
static void ArchiveSelftest( CMtlDevice *dev );

// serializeToURL stages its work in <user cache dir>/<bundle id>/com.apple.gpuarchiver/gpuarchiver-<random>/ (AIR, GPU
// binaries, descriptors: about 0.5 MB) and leaves it there, whether it succeeds or fails: a player's cache had 3,131 of
// them, 1.8 GB, after three days (lane bms-r12-archive). Each save removes the one it made: the directory's entries
// before and after the call, under an flock every game with this bundle id takes for its saves (the directory is
// shared by every install). MtlSweepGpuArchiver removes those older than 10 minutes that games left before this.
static std::string MtlGpuArchiverDir()
{
	static std::string s_dir = []
	{
		char cache[MAX_PATH];
		NSString *bundle = [[NSBundle mainBundle] bundleIdentifier];
		if ( !bundle || !confstr( _CS_DARWIN_USER_CACHE_DIR, cache, sizeof( cache ) ) )
			return std::string();
		return std::string( cache ) + "/" + [bundle UTF8String] + "/com.apple.gpuarchiver";
	}();
	return s_dir;
}

static void MtlGpuArchiverList( const std::string &dir, std::unordered_set<std::string> *out )
{
	if ( DIR *d = opendir( dir.c_str() ) )
	{
		while ( dirent *de = readdir( d ) )
			if ( !strncmp( de->d_name, "gpuarchiver-", 12 ) )
				out->insert( de->d_name );
		closedir( d );
	}
}

struct MtlGpuArchiverLock
{
	int fd = -1;
	MtlGpuArchiverLock()
	{
		const std::string dir = MtlGpuArchiverDir();
		if ( dir.empty() )
			return;
		fd = open( ( dir + ".tometal-lock" ).c_str(), O_RDWR | O_CREAT, 0644 );
		if ( fd >= 0 )
			while ( flock( fd, LOCK_EX ) != 0 && errno == EINTR ) {}
	}
	~MtlGpuArchiverLock()
	{
		if ( fd >= 0 )
		{
			flock( fd, LOCK_UN );
			close( fd );
		}
	}
};

// serializeToURL, then the removal of the staging directory it left.
static bool MtlSerializeArchive( id<MTLBinaryArchive> archive, NSURL *url, NSError **pErr )
{
	const std::string dir = MtlGpuArchiverDir();
	MtlGpuArchiverLock lock;
	std::unordered_set<std::string> before, after;
	if ( lock.fd >= 0 )
		MtlGpuArchiverList( dir, &before );
	const bool ok = [archive serializeToURL:url error:pErr];
	if ( lock.fd >= 0 )
	{
		MtlGpuArchiverList( dir, &after );
		for ( const std::string &name : after )
			if ( !before.count( name ) )
				[[NSFileManager defaultManager] removeItemAtPath:[NSString stringWithUTF8String:( dir + "/" + name ).c_str()] error:nil];
	}
	return ok;
}

// At start: staging directories older than 10 minutes (left by earlier sessions; a save takes well under a second).
static void MtlSweepGpuArchiver()
{
	const std::string dir = MtlGpuArchiverDir();
	MtlGpuArchiverLock lock;
	if ( lock.fd < 0 )
		return;
	std::unordered_set<std::string> names;
	MtlGpuArchiverList( dir, &names );
	const time_t now = time( nullptr );
	uint removed = 0;
	for ( const std::string &name : names )
	{
		struct stat st;
		const std::string path = dir + "/" + name;
		if ( stat( path.c_str(), &st ) == 0 && S_ISDIR( st.st_mode ) && now - st.st_mtime > 600 &&
			[[NSFileManager defaultManager] removeItemAtPath:[NSString stringWithUTF8String:path.c_str()] error:nil] )
			removed++;
	}
	if ( removed )
		MtlLog( "removed %u staging directories pipeline archive saves left in %s\n", removed, dir.c_str() );
}

static bool ArchiveAddDesc( id<MTLBinaryArchive> archive, MTLRenderPipelineDescriptor *desc, NSError **pErr )
{
	MTLRenderPipelineDescriptor *d = [desc copy];
	d.binaryArchives = nil;
	return [archive addRenderPipelineFunctionsWithDescriptor:d error:pErr];
}

// A new archive of the shard: items, this session's additions to it, and what the file (read back as loaded) holds of
// the shard's known recipes whose shaders are in the shipped libraries. A pipeline of the file that cannot be made
// again (its shaders compiled on this Mac in an earlier session) drops out, and is added again when it is next built.
// *pKept: pipelines taken over from the file and the session.
static id<MTLBinaryArchive> RebuildShard( CMtlDevice *dev, uint index, id<MTLBinaryArchive> loaded, const CMtlDevice::ArchivePending *items, size_t count, uint *pKept )
{
	*pKept = 0;
	NSError *e = nil;
	id<MTLBinaryArchive> fresh = [dev->m_device newBinaryArchiveWithDescriptor:[MTLBinaryArchiveDescriptor new] error:&e];
	if ( !fresh )
		return nil;
	std::unordered_set<MtlPipelineRecipe, MtlKeyHash> done;
	for ( size_t i = 0; i < count; i++ )
		if ( done.insert( items[i].recipe ).second && !ArchiveAddDesc( fresh, items[i].desc, &e ) )
			return nil;
	for ( const CMtlDevice::ArchivePending &it : s_shardSession[index] )
	{
		if ( !done.insert( it.recipe ).second )
			continue;
		if ( !ArchiveAddDesc( fresh, it.desc, &e ) )
			return nil;
		( *pKept )++;
	}
	std::vector<MtlPipelineRecipe> known;
	{
		std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
		auto consider = [&]( const MtlPipelineRecipe &r )
		{
			if ( ( MtlKeyHash()( r ) & 255 ) == index && !done.count( r ) )
				known.push_back( r );
		};
		for ( const MtlPipelineRecipe &r : dev->m_recipeSet )
			consider( r );
		for ( const auto &it : dev->m_recipePipelines )
			consider( it.first );
		for ( const auto &it : dev->m_mapRecipes )
			for ( const MtlPipelineRecipe &r : it.second )
				consider( r );
	}
	for ( const MtlPipelineRecipe &r : known )
	{
		if ( !done.insert( r ).second )
			continue;
		id<MTLLibrary> vlib = dev->ShippedLibrary( r.vsHash ), flib = dev->ShippedLibrary( r.psHash );
		if ( !vlib || !flib )
			continue;
		MTLFunctionConstantValues *cv = [MTLFunctionConstantValues new];
		bool at = r.alphaTest != 0;
		[cv setConstantValue:&at type:MTLDataTypeBool atIndex:0];
		id<MTLFunction> vfn = [vlib newFunctionWithName:[NSString stringWithFormat:@"togl_%016llx", r.vsHash]];
		id<MTLFunction> ffn = [flib newFunctionWithName:[NSString stringWithFormat:@"togl_%016llx", r.psHash] constantValues:cv error:nil];
		if ( !vfn || !ffn )
			continue;
		MTLRenderPipelineDescriptor *desc = DescriptorFromRecipe( r, vfn, ffn );
		if ( !ArchiveSafe( desc ) )
			continue;
		// In the file: a lookup that may not compile.
		desc.binaryArchives = @[ loaded ];
		id<MTLRenderPipelineState> pso = [dev->m_device newRenderPipelineStateWithDescriptor:desc options:MTLPipelineOptionFailOnBinaryArchiveMiss reflection:nil error:nil];
		desc.binaryArchives = nil;
		if ( !pso )
			continue;
		if ( !ArchiveAddDesc( fresh, desc, &e ) )
			return nil;
		( *pKept )++;
	}
	return fresh;
}

// Adds pipelines to their shard and rewrites the shard file, keeping the result only if it can be written (runs on
// the archive queue). Returns the updated archive (also used for lookups from then on), or nil: the set would not
// serialize (*pSerializeFailed) or the file could not be written.
static id<MTLBinaryArchive> ArchiveRewrite( CMtlDevice *dev, uint index, const CMtlDevice::ArchivePending *items, size_t count, bool *pSerializeFailed )
{
	*pSerializeFailed = false;
	char path[MAX_PATH];
	V_snprintf( path, sizeof( path ), "%s/%02x.metalarchive", dev->m_archiveDir.c_str(), index );
	NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
	NSURL *tmp = [url URLByAppendingPathExtension:[NSString stringWithFormat:@"%d.tmp", (int)getpid()]];
	for ( int attempt = 0; attempt < 4; attempt++ )
	{
		MtlArchiveSum base;
		id<MTLBinaryArchive> archive = MtlOpenShard( dev, path, &base );
		NSError *e = nil;
		bool ok = archive != nil;
		for ( size_t i = 0; ok && i < count; i++ )
			ok = ArchiveAddDesc( archive, items[i].desc, &e );
		if ( !ok )
		{
			*pSerializeFailed = true;
			return nil;
		}
		bool serialized = MtlSerializeArchive( archive, tmp, &e );
		if ( !serialized && base.magic )
		{
			// Read from the file: made again as a new archive (see above), from a clean read of the same file (the
			// failed one no longer finds what it held).
			unlink( [[tmp path] UTF8String] );
			MtlArchiveSum again;
			id<MTLBinaryArchive> clean = MtlOpenShard( dev, path, &again );
			if ( memcmp( &again, &base, sizeof( base ) ) != 0 )
			{
				MtlLog( "pipeline archive %02x was replaced by another game while this one added to it; adding again on top of it\n", index );
				continue;
			}
			uint kept = 0;
			const double t0 = Plat_FloatTime();
			id<MTLBinaryArchive> fresh = RebuildShard( dev, index, clean, items, count, &kept );
			NSError *e2 = nil;
			serialized = fresh && MtlSerializeArchive( fresh, tmp, &e2 );
			// Routine (about 84 in a cold session, in bursts as new things come into view): stdout only, like the other
			// archive lines (MtlLogQuiet, lane bms-r12-playhitch).
			MtlLogQuiet( "pipeline archive %02x rebuilt (Metal would not save it again with %u more): %u pipelines kept, %u added, %.0f ms%s\n",
				index, (uint)count, kept, (uint)count, ( Plat_FloatTime() - t0 ) * 1000.0,
				serialized ? "" : CFmtStr( "; that failed too (%s)", e2 ? [[e2 localizedDescription] UTF8String] : "an addition failed" ).Get() );
			if ( serialized )
				archive = fresh;
			else if ( e2 )
				e = e2;
		}
		if ( !serialized )
		{
			unlink( [[tmp path] UTF8String] );
			*pSerializeFailed = true;
			if ( count == 1 )
				MtlLogQuiet( "pipeline left out of archive %02x (%s): %s\n", index, items[0].what.c_str(), [[e localizedDescription] UTF8String] );
			return nil;
		}
		bool changed = false;
		if ( MtlInstallArchive( dev->m_archiveDir.c_str(), [[tmp path] UTF8String], path, base, &changed ) )
		{
			s_shardSession[index].insert( s_shardSession[index].end(), items, items + count );
			CMtlDevice::ArchiveShard &sh = dev->m_shards[index];
			std::lock_guard<std::mutex> lock( dev->m_shardMutex );
			sh.opened = true;
			sh.url = url;
			sh.archive = archive;
			return archive;
		}
		unlink( [[tmp path] UTF8String] );
		if ( !changed )
		{
			MtlLog( "pipeline archive %02x could not be written\n", index );
			return nil;
		}
		MtlLog( "pipeline archive %02x was replaced by another game while this one added to it; adding again on top of it\n", index );
	}
	MtlLog( "pipeline archive %02x kept changing under this game; its %u additions are left for the next session\n", index, (uint)count );
	return nil;
}

// Adds a pipeline to its archive shard (one at a time after a set that would not serialize: a pipeline that still
// will not is left out, and compiled at runtime each session, and nothing already saved is lost).
static id<MTLBinaryArchive> ArchiveAdd( CMtlDevice *dev, const CMtlDevice::ArchivePending &item )
{
	if ( dev->m_archiveDir.empty() )
		return nil;
	const uint index = (uint)( MtlKeyHash()( item.recipe ) & 255 );
	bool serializeFailed;
	id<MTLBinaryArchive> archive = ArchiveRewrite( dev, index, &item, 1, &serializeFailed );
	// -mtl_archive_log: list what each shard holds.
	static const bool s_bLog = CommandLine()->FindParm( "-mtl_archive_log" ) != 0;
	if ( archive && s_bLog )
	{
		MTLRenderPipelineDescriptor *d = item.desc;
		MtlLog( "archive %02x add: %s; formats %u/%u/%u/%u depth %u, masks %u/%u/%u/%u, blend %d, samples %u, vertex %s fragment %s\n",
			index, item.what.c_str(),
			(uint)d.colorAttachments[0].pixelFormat, (uint)d.colorAttachments[1].pixelFormat, (uint)d.colorAttachments[2].pixelFormat, (uint)d.colorAttachments[3].pixelFormat,
			(uint)d.depthAttachmentPixelFormat,
			(uint)d.colorAttachments[0].writeMask, (uint)d.colorAttachments[1].writeMask, (uint)d.colorAttachments[2].writeMask, (uint)d.colorAttachments[3].writeMask,
			(int)d.colorAttachments[0].blendingEnabled, (uint)d.rasterSampleCount,
			[d.vertexFunction.name UTF8String], [d.fragmentFunction.name UTF8String] );
	}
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
		bool serializeFailed;
		if ( ArchiveRewrite( dev, index, items.data(), items.size(), &serializeFailed ) || !serializeFailed )
			return;
	}
	for ( const CMtlDevice::ArchivePending &it : items )
		ArchiveAdd( dev, it );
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
static std::atomic<uint64> s_pipelineWaitUs{ 0 };		// budgeted waits (DrawRequired) in the frame
static std::atomic<uint> s_pipelineWaits{ 0 };

// The mtl_test_slow_shader hook's waits (mtldevice.mm) stand for budgeted waits: counted in the same hitch-line field.
void MtlCountPipelineWait( uint64 us )
{
	s_pipelineWaitUs += us;
	s_pipelineWaits += us > 0;
}

uint64 MtlTakePipelineWaitUs( uint *pCount )
{
	*pCount = s_pipelineWaits.exchange( 0 );
	return s_pipelineWaitUs.exchange( 0 );
}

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

// ---- recipe claims (see CMtlDevice::PendingBuild) ----

uint64 CMtlDevice::ClaimLocked( const MtlPipelineRecipe &r )
{
	if ( m_recipePipelines.count( r ) )
		return 0;
	auto ins = m_pendingRecipes.emplace( r, PendingBuild() );
	if ( !ins.second )
		return 0;
	ins.first->second.token = ++m_buildTokens;
	return ins.first->second.token;
}

bool CMtlDevice::OwnsLocked( const MtlPipelineRecipe &r, uint64 token ) const
{
	auto it = m_pendingRecipes.find( r );
	return it != m_pendingRecipes.end() && it->second.token == token;
}

void CMtlDevice::ReleaseLocked( const MtlPipelineRecipe &r, uint64 token )
{
	auto it = m_pendingRecipes.find( r );
	if ( it != m_pendingRecipes.end() && it->second.token == token )
	{
		if ( it->second.urgent )
			m_urgentBuilds--;
		m_pendingRecipes.erase( it );
		m_pipelineBuilt.notify_all();
	}
}

void CMtlDevice::MarkUrgentLocked( PendingBuild &b )
{
	if ( !b.urgent )
	{
		b.urgent = true;
		m_urgentBuilds++;
	}
}

// keepRecipe: the recipe goes into the persisted list (its shaders are in the shipped libraries, so the pre-build can
// make it at the next start).
id<MTLRenderPipelineState> CMtlDevice::PublishLocked( const MtlPipelineRecipe &r, id<MTLRenderPipelineState> pso, uint64 token, bool keepRecipe )
{
	auto it = m_recipePipelines.find( r );
	if ( it == m_recipePipelines.end() )
		it = m_recipePipelines.emplace( r, pso ).first;
	else if ( !it->second && pso )
		it->second = pso;
	if ( pso && keepRecipe && m_recipeSet.insert( r ).second )
	{
		m_recipes.push_back( r );
		m_recipesDirty = true;
	}
	ReleaseLocked( r, token );
	MapNoteLocked( r, it->second != nil );
	return it->second;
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

// required >= 0 (DrawRequired's reason) and waitMs kMtlWaitBlock: the draw must not be skipped, so a missing pipeline is
// built here, or a build already in flight waited for, instead of being left to the background (lane bms-metal-rv3,
// item 3). required >= 0 and waitMs >= 0 (lane bms-metal-required): the pipeline goes to the background first, ahead of
// the pre-build (PendingBuild::urgent), and the draw waits at most waitMs for it or for its build in flight (its shaders'
// compiles included); then it is skipped. Every such wait counts towards the frame's budget (m_frameWaitMs).
id<MTLRenderPipelineState> CMtlDevice::GetPipeline( const MtlPipelineKey &key, CMtlShader *vs, CMtlShader *ps, IDirect3DVertexDeclaration9 *decl, int required, double waitMs )
{
	{
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		auto it = m_pipelines.find( key );
		if ( it != m_pipelines.end() )
			return it->second;
	}
	const bool block = required >= 0 && waitMs < 0;
	const bool budgeted = required >= 0 && !block;
	const bool async = mtl_async_pipelines.GetBool() && m_asyncGroup && !block;
	const double t0 = Plat_FloatTime();
	const double deadline = t0 + ( budgeted ? waitMs : 0.0 ) / 1000.0;
	// A budgeted draw's outcome: the time it was blocked waiting (not the lookups every missing pipeline costs) counts
	// towards the frame's budget and the hitch line.
	double blockedUs = 0;
	auto waitUntil = [&]( const std::function<void()> &waitFn )
	{
		const double tw = Plat_FloatTime();
		waitFn();
		blockedUs += ( Plat_FloatTime() - tw ) * 1e6;
	};
	auto budgetEnd = [&]( id<MTLRenderPipelineState> pso )
	{
		if ( !budgeted )
			return;
		const double ms = blockedUs / 1000.0;
		ChargeBudgetWait( required, ms );
		( pso ? m_statBudgetHits : m_statBudgetSkips )[required]++;
		s_pipelineWaitUs += (uint64)blockedUs;
		s_pipelineWaits += blockedUs > 0;
	};
	auto skip = [&]() -> id<MTLRenderPipelineState>
	{
		m_drawPipelinePending = true;
		m_statPendingSkips++;
		budgetEnd( nil );
		return nil;
	};
	// A shader still compiling on the Metal compiler service (not in the shipped libraries): skip the draw
	// until it is done rather than wait for it (a budgeted draw waits for it within its budget).
	if ( async && ( !MtlShaderCompileDone( vs ) || !MtlShaderCompileDone( ps ) ) )
	{
		for ( CMtlShader *sh : { vs, ps } )
		{
			if ( !budgeted || MtlShaderCompileDone( sh ) || sh->m_xlatState.load( std::memory_order_acquire ) != kMtlXlatDone || !sh->m_compileGroup )
				continue;
			const double left = deadline - Plat_FloatTime();
			if ( left > 0 )
				waitUntil( [&] { dispatch_group_wait( sh->m_compileGroup, dispatch_time( DISPATCH_TIME_NOW, (int64_t)( left * 1e9 ) ) ); } );
		}
		if ( !MtlShaderCompileDone( vs ) || !MtlShaderCompileDone( ps ) )
			return skip();
	}
	if ( !MtlCompileShader( this, vs ) || !MtlCompileShader( this, ps ) )
	{
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		m_pipelines[key] = nil;
		return nil;
	}

	MtlPipelineRecipe recipe;
	BuildRecipe( key, vs, ps, decl, &recipe );
	const bool shippedShaders = vs->m_bShipped && ps->m_bShipped;
	auto countRequired = [&]( bool waited )
	{
		const double ms = ( Plat_FloatTime() - t0 ) * 1000.0;
		m_statRequired[required]++;
		m_statRequiredWaits += waited;
		m_statRequiredMs += ms;
		s_pipelineBuildUs += (uint64)( ms * 1000.0 );		// the frame's hitch line counts it as pipeline work
		s_pipelineBuilds++;
	};
	uint64 token = 0;
	{
		// Built at startup from the persisted list, in the background, or for another draw with the same recipe; else
		// claim it (or take over the pre-build's claim), wait for a build in flight, or skip the draw.
		std::unique_lock<std::mutex> lock( m_pipelineMutex );
		bool waited = false;
		for ( ;; )
		{
			// (nil: a build of it failed; its draws stay skipped, as a failed build here would.)
			auto it = m_recipePipelines.find( recipe );
			if ( it != m_recipePipelines.end() )
			{
				m_pipelines[key] = it->second;
				if ( it->second )
				{
					if ( !m_sibBuiltSet.empty() && m_sibBuiltSet.erase( recipe ) )
						m_sibUsed++;		// a pre-built sibling saved this draw a build
					SiblingUseLocked( recipe );		// first use this session: its siblings are likely next
				}
				if ( waited && block )
					countRequired( true );
				budgetEnd( it->second );
				return it->second;
			}
			auto p = m_pendingRecipes.find( recipe );
			if ( p == m_pendingRecipes.end() )
			{
				token = ClaimLocked( recipe );
				break;
			}
			if ( !p->second.submitted )
			{
				// The pre-build claimed it and has not handed it to the compiler yet: this draw builds it now.
				p->second.token = token = ++m_buildTokens;
				m_statPromoted++;
				break;
			}
			if ( required < 0 || p->second.gaveUp )
				return skip();
			if ( budgeted )
			{
				// In flight (the pre-build's, or this thread's for an earlier draw): ahead of the rest of the pre-build,
				// and waited for while the frame's budget lasts.
				if ( !p->second.urgent )
					m_statUrgent++;
				MarkUrgentLocked( p->second );
				const double now = Plat_FloatTime();
				if ( now >= deadline )
					return skip();
				waitUntil( [&] { m_pipelineBuilt.wait_for( lock, std::chrono::microseconds( (int64_t)( ( deadline - now ) * 1e6 ) + 1 ) ); } );
				continue;
			}
			waited = true;
			if ( Plat_FloatTime() - t0 > 5.0 )
			{
				Warning( "tometal: a pipeline build did not finish in 5 s; its draws are left out until it does\n" );
				p->second.gaveUp = true;
				return skip();
			}
			m_pipelineBuilt.wait_for( lock, std::chrono::milliseconds( 100 ) );
		}
	}

	MTLRenderPipelineDescriptor *desc = DescriptorFromRecipe( recipe, vs->m_fn, FragmentFunction( ps, key.alphaTest != 0 ) );
	const std::string what = vs->m_name + " " + vs->m_label + " + " + ps->m_name + " " + ps->m_label;
	NSError *err = nil;
	bool fromShipped = false;
	const double tLookup = Plat_FloatTime();
	id<MTLBinaryArchive> keyArchive = ArchiveSafe( desc ) ? ArchiveFor( recipe ) : nil;
	// Compiled offline or on an earlier run: an archive has it (no compiler work, well under a millisecond).
	id<MTLRenderPipelineState> pso = NewPipelineFromArchives( desc, keyArchive, &fromShipped );
	m_hitchLookupUs += (uint64)( ( Plat_FloatTime() - tLookup ) * 1e6 );		// the hitch line (render thread)
	m_hitchLookups++;
	const bool fromArchive = pso != nil;
	if ( !pso && desc.fragmentFunction && async )
	{
		// Build it in the background, ahead of the pre-build; the draws that need it are skipped until then (a budgeted
		// draw first waits for it while its budget lasts).
		std::unique_lock<std::mutex> lock( m_pipelineMutex );
		auto p = m_pendingRecipes.find( recipe );
		if ( p == m_pendingRecipes.end() || p->second.token != token )
			return skip();		// (cannot happen: only this thread takes claims over)
		p->second.submitted = true;
		MarkUrgentLocked( p->second );		// (the claim's end, PublishLocked, takes it off m_urgentBuilds)
		m_statAsyncBuilds++;
		m_statAsyncBuildsTotal++;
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
				// A failed build stays failed (nil), as on the render thread: its draws are skipped. It never replaces
				// a pipeline another build published.
				std::lock_guard<std::mutex> lock2( dev->m_pipelineMutex );
				dev->PublishLocked( rc, built, token, shippedShaders );
				if ( built )
					dev->SiblingUseLocked( rc );
			}
			if ( ms > mtl_pipeline_log_ms.GetFloat() || mtl_debug.GetInt() )
				MtlLogQuiet( "pipeline (background) %s, %.1f ms until ready\n", what.c_str(), ms );
			if ( built )
				QueueArchiveAdd( dev, rc, desc, what );
			dispatch_group_leave( group );
		}];
		// A budgeted draw: wait for it while the frame's budget lasts.
		while ( budgeted )
		{
			auto it = m_recipePipelines.find( recipe );
			if ( it != m_recipePipelines.end() )
			{
				m_pipelines[key] = it->second;
				budgetEnd( it->second );
				return it->second;
			}
			const double now = Plat_FloatTime();
			if ( now >= deadline )
				break;
			waitUntil( [&] { m_pipelineBuilt.wait_for( lock, std::chrono::microseconds( (int64_t)( ( deadline - now ) * 1e6 ) + 1 ) ); } );
		}
		return skip();
	}
	if ( !pso && desc.fragmentFunction )
		pso = [m_device newRenderPipelineStateWithDescriptor:desc error:&err];
	const double ms = ( Plat_FloatTime() - t0 ) * 1000.0;
	if ( !pso )
		Warning( "tometal: pipeline %s + %s failed: %s\n", vs->m_name.c_str(), ps->m_name.c_str(), err ? [[err localizedDescription] UTF8String] : "no function" );
	if ( block && !fromArchive )
		countRequired( false );
	else if ( budgeted )
		budgetEnd( pso );		// an archive hit (or mtl_async_pipelines 0)
	else
	{
		s_pipelineBuildUs += (uint64)( ms * 1000.0 );
		s_pipelineBuilds++;
	}
	m_statPipelinesBuilt++;
	m_statPipelineMs += ms;
	m_statWorstPipelineMs = MAX( m_statWorstPipelineMs, ms );
	if ( ms > mtl_pipeline_log_ms.GetFloat() || mtl_debug.GetInt() )
		MtlLog( "pipeline %u%s%s: %s, %.1f ms\n", m_statPipelinesBuilt, fromShipped ? " (shipped archive)" : fromArchive ? " (archive)" : "",
			block && !fromArchive ? " (built for a draw that is not skipped)" : "", what.c_str(), ms );
	if ( pso && !fromArchive )
		QueueArchiveAdd( this, recipe, desc, what );

	std::lock_guard<std::mutex> lock( m_pipelineMutex );
	pso = PublishLocked( recipe, pso, token, shippedShaders );
	m_pipelines[key] = pso;
	if ( pso )
		SiblingUseLocked( recipe );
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
	// The sibling scans read the lists this fills: they wait until it returns.
	struct ListsReady { CMtlDevice *d; ~ListsReady() { d->m_sibListsReady = true; } } listsReady{ this };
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
	// The sibling scans run in the pre-build's group (Shutdown waits for it); made before the workers that register shaders.
	if ( !m_prebuildGroup )
		m_prebuildGroup = dispatch_group_create();
	if ( !m_sibQueue && !CommandLine()->FindParm( "-mtl_noprebuild_siblings" ) )
		m_sibQueue = dispatch_queue_create( "tometal.siblings", dispatch_queue_attr_make_with_qos_class(
			dispatch_queue_attr_make_with_autorelease_frequency( DISPATCH_QUEUE_SERIAL, DISPATCH_AUTORELEASE_FREQUENCY_WORK_ITEM ), QOS_CLASS_UTILITY, 0 ) );

	// The translation cache and workers (after the shipped libraries, which the workers look shaders up in).
	MtlShaderCacheInit( this );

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
	// This game's clones of the shards Metal reads (MtlOpenShard); those of games that are gone are removed.
	if ( DIR *d = opendir( dir ) )
	{
		while ( dirent *de = readdir( d ) )
		{
			int pid = 0;
			if ( sscanf( de->d_name, ".open-%d", &pid ) == 1 && pid > 0 && pid != (int)getpid() && kill( pid, 0 ) != 0 && errno == ESRCH )
				MtlRemoveTree( CFmtStr( "%s/%s", dir, de->d_name ).Get() );
		}
		closedir( d );
	}
	m_archivePrivateDir = CFmtStr( "%s/.open-%d", dir, (int)getpid() ).Get();
	MtlRemoveTree( m_archivePrivateDir.c_str() );
	if ( mkdir( m_archivePrivateDir.c_str(), 0755 ) != 0 )
		m_archivePrivateDir.clear();
	// This game's marker: other games on the install open shards through clones while it runs (MtlOpenShard).
	m_archiveGameMarker = CFmtStr( "%s/.game-%d", dir, (int)getpid() ).Get();
	if ( FILE *f = fopen( m_archiveGameMarker.c_str(), "w" ) )
		fclose( f );
	// Background QoS: the additions only matter to the next session; they yield CPU and disk to the game.
	m_archiveQueue = dispatch_queue_create( "tometal.archive", dispatch_queue_attr_make_with_qos_class(
		dispatch_queue_attr_make_with_autorelease_frequency( DISPATCH_QUEUE_SERIAL, DISPATCH_AUTORELEASE_FREQUENCY_WORK_ITEM ), QOS_CLASS_BACKGROUND, 0 ) );
	dispatch_async( m_archiveQueue, ^{ MtlSweepGpuArchiver(); } );

	// Every shard, opened now in the background (ShardAt), so that neither the pre-build nor a draw in the first minutes of
	// play has to open one: before, the pre-build opened them one by one as its recipes came up (taking a minute or
	// more on a busy USB disk) and a draw that reached an unopened shard opened it inside its frame.
	// -mtl_noshardprefetch (tests) leaves them to be opened on first use, as before.
	if ( !CommandLine()->FindParm( "-mtl_noshardprefetch" ) )
	{
		CMtlDevice *dev = this;
		const double ts = Plat_FloatTime();
		m_shardPrefetchGroup = dispatch_group_create();
		dispatch_group_async( m_shardPrefetchGroup, dispatch_get_global_queue( QOS_CLASS_UTILITY, 0 ), ^{
			uint present = 0, i = 0;
			for ( ; i < 256 && !dev->m_stopPrebuild; i++ )
			@autoreleasepool
			{
				char shard[MAX_PATH];
				V_snprintf( shard, sizeof( shard ), "%s/%02x.metalarchive", dev->m_archiveDir.c_str(), i );
				present += access( shard, R_OK ) == 0;
				dev->ShardAt( i );
			}
			MtlLog( "pipeline archive: %u shards opened ahead (%u had a file) in %.0f ms\n", i, present, ( Plat_FloatTime() - ts ) * 1000.0 );
		} );
	}

	// The recipes of pipelines used before (this install's list, and the list shipped next to the shader
	// libraries, recorded from test runs): build them now, in the background, from the shipped libraries.
	if ( m_shippedLibraries.empty() )
		return;
	std::deque<MtlPipelineRecipe> &prebuild = m_prebuildQueue;		// no loop runs yet: no lock needed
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
				const bool msaaCopy = !own && r.samples > 1;
				if ( msaaCopy )
				{
					MtlPipelineRecipe original = r;
					original.samples = 1;
					m_msaaOriginals.insert( original );
				}
				if ( !m_recipeSet.insert( r ).second )
					continue;
				if ( own )
					m_recipes.push_back( r );
				if ( msaaCopy )
					m_msaaRecipes[r.samples].push_back( r );
				else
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
		// The per-map lists (shipped.py, from maprecipes.tsv): name, count, recipes.
		V_StripFilename( spath );
		V_strncat( spath, "/tometal_maprecipes.bin", sizeof( spath ) );
		FILE *f = CommandLine()->FindParm( "-mtl_nomapprebuild" ) ? nullptr : fopen( spath, "rb" );
		uint32 hdr[4] = { 0, 0, 0, 0 };
		uint nRecipes = 0;
		if ( f && fread( hdr, sizeof( hdr ), 1, f ) == 1 && hdr[0] == 0x4D50414D && hdr[1] == 1 && hdr[2] == sizeof( MtlPipelineRecipe ) )
		{
			for ( uint m = 0; m < hdr[3]; m++ )
			{
				uint32 len = 0, count = 0;
				char name[256];
				if ( fread( &len, 4, 1, f ) != 1 || len >= sizeof( name ) || fread( name, 1, len, f ) != len || fread( &count, 4, 1, f ) != 1 )
					break;
				name[len] = 0;
				std::vector<MtlPipelineRecipe> &list = m_mapRecipes[name];
				list.resize( count );
				if ( count && fread( list.data(), sizeof( MtlPipelineRecipe ), count, f ) != count )
				{
					m_mapRecipes.erase( name );
					break;
				}
				nRecipes += count;
			}
			MtlLog( "per-map pipeline lists: %u maps, %u recipes, from %s\n", (uint)m_mapRecipes.size(), nRecipes, spath );
		}
		if ( f )
			fclose( f );
	}

	if ( m_archiveQueue && CommandLine()->FindParm( "-mtl_archive_selftest" ) )
	{
		CMtlDevice *dev = this;
		dispatch_async( m_archiveQueue, ^{ ArchiveSelftest( dev ); } );
	}
	std::lock_guard<std::mutex> lock( m_pipelineMutex );
	m_prebuildPending = (int)m_prebuildQueue.size();
	StartPrebuildLocked();
}

// -mtl_archive_selftest (lane bms-r12-archive): which archive operations Metal can save again, on real pairs of the
// recipe list's pipelines that share a vertex function (A, B, C) and a control (D, another vertex function). Results
// are logged per group and in all; then the game goes on as usual.
static MTLRenderPipelineDescriptor *SelftestDesc( CMtlDevice *dev, const MtlPipelineRecipe &r )
{
	id<MTLLibrary> vlib = dev->ShippedLibrary( r.vsHash ), flib = dev->ShippedLibrary( r.psHash );
	if ( !vlib || !flib )
		return nil;
	MTLFunctionConstantValues *cv = [MTLFunctionConstantValues new];
	bool at = r.alphaTest != 0;
	[cv setConstantValue:&at type:MTLDataTypeBool atIndex:0];
	id<MTLFunction> vfn = [vlib newFunctionWithName:[NSString stringWithFormat:@"togl_%016llx", r.vsHash]];
	id<MTLFunction> ffn = [flib newFunctionWithName:[NSString stringWithFormat:@"togl_%016llx", r.psHash] constantValues:cv error:nil];
	if ( !vfn || !ffn )
		return nil;
	MTLRenderPipelineDescriptor *d = DescriptorFromRecipe( r, vfn, ffn );
	return ArchiveSafe( d ) ? d : nil;
}

static void ArchiveSelftest( CMtlDevice *dev )
{
	std::map<uint64, std::vector<MtlPipelineRecipe>> byVs;
	{
		std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
		for ( const MtlPipelineRecipe &r : dev->m_recipeSet )
			byVs[r.vsHash].push_back( r );
	}
	const std::string dir = CFmtStr( "%s/.selftest-%d", dev->m_archiveDir.c_str(), (int)getpid() ).Get();
	mkdir( dir.c_str(), 0755 );
	auto url = [&]( const char *name ) { return [NSURL fileURLWithPath:[NSString stringWithUTF8String:( dir + "/" + name ).c_str()]]; };
	auto fresh = [&]() { return [dev->m_device newBinaryArchiveWithDescriptor:[MTLBinaryArchiveDescriptor new] error:nil]; };
	auto loadf = [&]( const char *name ) { MTLBinaryArchiveDescriptor *ad = [MTLBinaryArchiveDescriptor new]; ad.url = url( name ); return [dev->m_device newBinaryArchiveWithDescriptor:ad error:nil]; };
	auto add = [&]( id<MTLBinaryArchive> a, MTLRenderPipelineDescriptor *d ) { NSError *e = nil; return ArchiveAddDesc( a, d, &e ); };
	auto ser = [&]( id<MTLBinaryArchive> a, const char *name ) { NSError *e = nil; unlink( ( dir + "/" + name ).c_str() ); return MtlSerializeArchive( a, url( name ), &e ); };
	auto hit = [&]( id<MTLBinaryArchive> a, MTLRenderPipelineDescriptor *d )
	{
		MTLRenderPipelineDescriptor *c = [d copy];
		c.binaryArchives = @[ a ];
		return [dev->m_device newRenderPipelineStateWithDescriptor:c options:MTLPipelineOptionFailOnBinaryArchiveMiss reflection:nil error:nil] != nil;
	};
	const char *names[] = { "T1 fresh{A,B}", "T2 fresh{A} saved, +B saved again", "T3 read back{A} +B", "T4 read back{A}: A hits",
		"T5 read back{A} +B failed: A hits", "T6 fresh{A} +B saved +C saved again", "T7 read back{A} +D (other vs)",
		"T8 fresh{A} saved +D saved again", "T9 two reads of {A}, +B on the 2nd", "T10 read back{A,B}, nothing added, saved", "T11 read back{A}: +A again saved" };
	const int kTests = 11;
	int ok[kTests] = {}, ran[kTests] = {};
	MTLRenderPipelineDescriptor *control = nil;
	int groups = 0;
	for ( auto &g : byVs )
	{
		if ( groups >= 30 )
			break;
		std::vector<MTLRenderPipelineDescriptor *> ds;
		for ( const MtlPipelineRecipe &r : g.second )
			if ( MTLRenderPipelineDescriptor *d = SelftestDesc( dev, r ) )
			{
				ds.push_back( d );
				if ( ds.size() == 3 )
					break;
			}
		if ( ds.size() < 3 )
		{
			if ( ds.size() && !control )
				control = ds[0];
			continue;
		}
		if ( !control )
			continue;
		MTLRenderPipelineDescriptor *A = ds[0], *B = ds[1], *C = ds[2], *D = control;
		control = A;		// the next group's control: another vertex function
		groups++;
		int r[kTests];
		{ id<MTLBinaryArchive> a = fresh(); r[0] = add( a, A ) && add( a, B ) && ser( a, "t1" ); }
		{ id<MTLBinaryArchive> a = fresh(); r[1] = add( a, A ) && ser( a, "t2a" ) && add( a, B ) && ser( a, "t2b" ); }
		{ id<MTLBinaryArchive> a = fresh(); add( a, A ); ser( a, "f1" ); }
		{ id<MTLBinaryArchive> b = loadf( "f1" ); r[2] = b && add( b, B ) && ser( b, "t3" ); }
		{ id<MTLBinaryArchive> b = loadf( "f1" ); r[3] = b && hit( b, A ); }
		{ id<MTLBinaryArchive> b = loadf( "f1" ); bool s3 = b && add( b, B ) && ser( b, "t5" ); r[4] = s3 ? -1 : ( b && hit( b, A ) ); }
		{ id<MTLBinaryArchive> a = fresh(); r[5] = add( a, A ) && add( a, B ) && ser( a, "t6a" ) && add( a, C ) && ser( a, "t6b" ); }
		{ id<MTLBinaryArchive> b = loadf( "f1" ); r[6] = b && add( b, D ) && ser( b, "t7" ); }
		{ id<MTLBinaryArchive> a = fresh(); r[7] = add( a, A ) && ser( a, "t8a" ) && add( a, D ) && ser( a, "t8b" ); }
		{ id<MTLBinaryArchive> b1 = loadf( "f1" ), b2 = loadf( "f1" ); r[8] = b1 && b2 && add( b2, B ) && ser( b2, "t9" ); }
		{ id<MTLBinaryArchive> a = fresh(); add( a, A ); add( a, B ); ser( a, "f2" ); id<MTLBinaryArchive> b = loadf( "f2" ); r[9] = b && ser( b, "t10" ); }
		{ id<MTLBinaryArchive> b = loadf( "f1" ); r[10] = b && add( b, A ) && ser( b, "t11" ); }
		std::string line;
		for ( int i = 0; i < kTests; i++ )
		{
			if ( r[i] >= 0 )
			{
				ran[i]++;
				ok[i] += r[i] ? 1 : 0;
			}
			line += CFmtStr( " T%d:%s", i + 1, r[i] < 0 ? "-" : r[i] ? "ok" : "FAIL" ).Get();
		}
		MtlLog( "archive selftest vs %016llx:%s\n", g.first, line.c_str() );
	}
	for ( int i = 0; i < kTests; i++ )
		MtlLog( "archive selftest %s: %d of %d ok\n", names[i], ok[i], ran[i] );
	MtlRemoveTree( dir.c_str() );
	MtlLog( "archive selftest done (%d groups)\n", groups );
}

// The backbuffer's sample count (device creation, Reset): the shipped recipes of that count go to the pre-build,
// ahead of the 1x recipes they are copies of (those draw into the backbuffer only without MSAA) and behind the
// rest, the off-screen targets' recipes, which MSAA draws too.
void CMtlDevice::SetBackbufferSamples( uint samples )
{
	std::lock_guard<std::mutex> lock( m_pipelineMutex );
	m_backSamples = MAX( 1u, samples );
	auto it = m_msaaRecipes.find( m_backSamples );
	if ( it == m_msaaRecipes.end() || m_stopPrebuild )
		return;
	auto split = std::stable_partition( m_prebuildQueue.begin(), m_prebuildQueue.end(),
		[this]( const MtlPipelineRecipe &r ) { return !m_msaaOriginals.count( r ); } );
	m_prebuildQueue.insert( split, it->second.begin(), it->second.end() );
	m_prebuildPending += (int)it->second.size();
	MtlLog( "pipeline pre-build: %u shipped %ux MSAA recipes queued\n", (uint)it->second.size(), m_backSamples );
	m_msaaRecipes.erase( it );
	StartPrebuildLocked();
}

// On a low-priority queue, at most 12 compiles in flight: a first launch without the shipped archive (or on
// a GPU or OS it was not built for) compiles hundreds, in parallel on the Metal compiler service. Each one
// is in m_pendingRecipes while it builds, so a draw that needs it waits for it (skipped) instead of
// building it again; a pipeline the render thread is waiting for goes first (m_urgentBuilds). The local
// archive gets each compiled pipeline afterwards, on its own serial queue (the next session loads it).
void CMtlDevice::StartPrebuildLocked()
{
	StartPrebuildLoopLocked( false );
	StartPrebuildLoopLocked( true );
}

// siblingLoop: the loop over m_prebuildSiblings, which runs beside the lists' (lane bms-r12-prebuild): the lists' pre-build
// is mostly local archive lookups, which a busy USB disk stretched to 100 s and more, and siblings use no archive.
void CMtlDevice::StartPrebuildLoopLocked( bool siblingLoop )
{
	if ( m_stopPrebuild )
		return;
	if ( siblingLoop ? ( !m_sibLoopDone || m_prebuildSiblings.empty() ) : ( !m_prebuildLoopDone || ( m_prebuildQueue.empty() && m_prebuildFront.empty() ) ) )
		return;
	if ( !siblingLoop )
		m_prebuildT0 = Plat_FloatTime();
	const double t0 = m_prebuildT0;
	CMtlDevice *dev = this;
	( siblingLoop ? m_sibLoopDone : m_prebuildLoopDone ) = false;
	if ( !m_prebuildGroup )
		m_prebuildGroup = dispatch_group_create();
	dispatch_group_t group = m_prebuildGroup;
	dispatch_group_async( group, dispatch_get_global_queue( QOS_CLASS_UTILITY, 0 ), ^{
		// 12 compiles in flight at most: the compiler service keeps room for the draws' own builds (item 9).
		dispatch_semaphore_t slots = dispatch_semaphore_create( 12 );
		auto listFinished = [dev, t0]( bool ok, bool compiled )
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
		// The next recipe: a loading map's first (PrebuildMap), then the queued lists in order; or (the other loop) a sibling.
		for ( ;; )
		@autoreleasepool		// this block runs for thousands of recipes on one GCD thread
		{
			if ( dev->m_stopPrebuild )
				break;
			MtlPipelineRecipe r;
			bool front = false, sibling = false;
			{
				std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
				if ( siblingLoop )
				{
					if ( !mtl_prebuild_siblings.GetBool() && !dev->m_prebuildSiblings.empty() )
					{
						// Turned off (a cfg or + command runs after the startup shader preload has queued the first ones).
						const uint n = (uint)dev->m_prebuildSiblings.size();
						dev->m_prebuildSiblings.clear();
						dev->m_sibPending -= MIN( dev->m_sibPending, n );
						MtlLog( "pipeline siblings: off (mtl_prebuild_siblings 0): %u queued ones dropped\n", n );
					}
					if ( dev->m_prebuildSiblings.empty() )
					{
						dev->m_sibLoopDone = true;
						break;
					}
					r = dev->m_prebuildSiblings.front();
					dev->m_prebuildSiblings.pop_front();
					sibling = true;
				}
				else if ( !dev->m_prebuildFront.empty() )
				{
					r = dev->m_prebuildFront.front();
					dev->m_prebuildFront.pop_front();
					front = true;
				}
				else if ( !dev->m_prebuildQueue.empty() )
				{
					r = dev->m_prebuildQueue.front();
					dev->m_prebuildQueue.pop_front();
				}
				else
				{
					dev->m_prebuildLoopDone = true;
					break;
				}
			}
			// A list recipe counts towards the pre-build's total; a map's own (a copy of one further on) is counted by the
			// map's accounting (PublishLocked / MapNoteLocked).
			// A sibling counts towards its own (SiblingDoneLocked).
			// ours false: built or being built by someone else (a draw), not counted as the sibling pre-build's.
			auto finished = [dev, front, sibling, listFinished, r]( bool ok, bool compiled, bool buildable = true, bool ours = true )
			{
				if ( sibling )
				{
					std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
					dev->SiblingDoneLocked( ok && ours, compiled, buildable, ours, r );
				}
				else if ( !front )
					listFinished( ok, compiled );
			};
			// Claimed before anything else (lane bms-metal-rv3, item 5): already built, or someone else's, is skipped.
			uint64 token;
			{
				std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
				token = dev->ClaimLocked( r );
			}
			if ( !token )
			{
				finished( true, false, true, false );
				continue;
			}
			if ( sibling )
			{
				// Siblings: no archive, and every step asynchronous, so up to mtl_prebuild_siblings_inflight of them specialise
				// their pixel function (a compile of its own, tens of ms) and build at once; the lists' loop does the
				// specialisation on its own thread, one at a time, which held siblings to ~55 ms each.
				while ( ( dev->m_urgentBuilds > 0 || dev->m_sibInFlight >= MAX( 1, mtl_prebuild_siblings_inflight.GetInt() ) ) && !dev->m_stopPrebuild )
					usleep( 2000 );
				id<MTLLibrary> svlib = dev->ShippedLibrary( r.vsHash ), sflib = dev->ShippedLibrary( r.psHash );
				bool gone = false;
				{
					std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
					if ( dev->m_stopPrebuild || !dev->OwnsLocked( r, token ) || !svlib || !sflib )
					{
						gone = true;
						dev->ReleaseLocked( r, token );
					}
					else
						dev->m_pendingRecipes[r].submitted = true;
				}
				if ( dev->m_stopPrebuild )
					break;
				if ( gone )
				{
					finished( false, false, svlib && sflib, !( svlib && sflib ) );
					continue;
				}
				id<MTLFunction> svfn = [svlib newFunctionWithName:[NSString stringWithFormat:@"togl_%016llx", r.vsHash]];
				MTLFunctionConstantValues *scv = [MTLFunctionConstantValues new];
				bool sat = r.alphaTest != 0;
				[scv setConstantValue:&sat type:MTLDataTypeBool atIndex:0];
				MtlPipelineRecipe rc = r;
				dev->m_sibInFlight++;
				dispatch_group_enter( group );
				[sflib newFunctionWithName:[NSString stringWithFormat:@"togl_%016llx", r.psHash] constantValues:scv
					completionHandler:^( id<MTLFunction> sffn, NSError * )
				{
					auto done = [dev, rc, token, finished, group]( id<MTLRenderPipelineState> built, bool buildable )
					{
						{
							std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
							if ( buildable )
								dev->PublishLocked( rc, built, token, false );
							else
							{
								dev->ReleaseLocked( rc, token );
								dev->MapNoteLocked( rc, false );
							}
						}
						dev->m_sibInFlight--;
						finished( built != nil, buildable, buildable );
						dispatch_group_leave( group );
					};
					if ( !svfn || !sffn || dev->m_stopPrebuild )
					{
						done( nil, false );
						return;
					}
					MTLRenderPipelineDescriptor *sdesc = DescriptorFromRecipe( rc, svfn, sffn );
					[dev->m_device newRenderPipelineStateWithDescriptor:sdesc completionHandler:^( id<MTLRenderPipelineState> built, NSError * )
					{
						done( built, true );
					}];
				}];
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
				// Not buildable ahead (a draw builds it from its own shaders): not a failure of the recipe.
				{
					std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
					dev->ReleaseLocked( r, token );
					dev->MapNoteLocked( r, false );
				}
				finished( false, false, false );		// (takes m_pipelineMutex itself)
				continue;
			}
			MTLRenderPipelineDescriptor *desc = DescriptorFromRecipe( r, vfn, ffn );
			MtlPipelineRecipe rc = r;
			// In the shipped or the local archive: no compiler work.
			bool shipped = false;
			const bool archiveSafe = ArchiveSafe( desc );
			const double tl = Plat_FloatTime();
			// Siblings stay out of the local archive (no lookup, no addition): on a USB disk a lookup costs 12-50 ms, a
			// compile Apple's own per-app Metal cache already holds well under 1 ms (the user's int35 start compiled 2,536
			// in 1.1 s), and thousands of additions would rewrite the shards. Their first build per Mac is a real compile.
			id<MTLBinaryArchive> recipeArchive = archiveSafe && !sibling ? dev->ArchiveFor( r ) : nil;
			id<MTLRenderPipelineState> pso = dev->NewPipelineFromArchives( desc, recipeArchive, &shipped );
			s_prebuildLookupUs += (uint64)( ( Plat_FloatTime() - tl ) * 1e6 );
			if ( pso )
			{
				{
					std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
					dev->PublishLocked( r, pso, token, false );
				}
				finished( true, false );
				continue;
			}
			const double tw = Plat_FloatTime();
			dispatch_semaphore_wait( slots, DISPATCH_TIME_FOREVER );
			s_prebuildSlotWaitUs += (uint64)( ( Plat_FloatTime() - tw ) * 1e6 );
			// Live misses first (item 9): while a draw's own build is in flight, nothing more of the pre-build goes to the
			// compiler service (for up to 5 s per recipe, so a stuck build cannot stop the pre-build). The claim stays open
			// meanwhile, so a draw that needs this recipe takes it over and builds it itself.
			for ( int i = 0; i < 2500 && dev->m_urgentBuilds > 0 && !dev->m_stopPrebuild; i++ )
				usleep( 2000 );
			// Siblings: a few at a time, so they leave the compiler service (and the CPU) to the game while it plays.
			while ( sibling && dev->m_sibInFlight >= MAX( 1, mtl_prebuild_siblings_inflight.GetInt() ) && !dev->m_stopPrebuild )
				usleep( 2000 );
			bool taken = false;
			{
				std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
				if ( dev->m_stopPrebuild || !dev->OwnsLocked( r, token ) )
				{
					taken = true;
					if ( dev->m_stopPrebuild )
						dev->ReleaseLocked( r, token );
				}
				else
					dev->m_pendingRecipes[r].submitted = true;
			}
			if ( dev->m_stopPrebuild )
			{
				dispatch_semaphore_signal( slots );
				break;
			}
			if ( taken )
			{
				dispatch_semaphore_signal( slots );		// a draw took it over
				finished( true, false, true, false );
				continue;
			}
			dispatch_group_enter( group );
			if ( sibling )
				dev->m_sibInFlight++;
			[dev->m_device newRenderPipelineStateWithDescriptor:desc completionHandler:^( id<MTLRenderPipelineState> built, NSError * )
			{
				{
					std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
					dev->PublishLocked( rc, built, token, false );
				}
				if ( sibling )
					dev->m_sibInFlight--;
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

// The list is taken, and the dirty flag cleared, under m_pipelineMutex (where the builds add to it); the file is written
// on its own queue. A write that fails marks the list dirty again, so the next save tries again (lane bms-metal-rv3,
// item 6). wait: return once it is written (Shutdown).
void CMtlDevice::SaveRecipeList( bool wait )
{
	char rpath[MAX_PATH];
	if ( !ModWritePath( "mtlpipelines.bin", rpath, sizeof( rpath ) ) )
		return;
	std::vector<MtlPipelineRecipe> list;
	{
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		if ( !m_recipesDirty )
		{
			if ( wait && m_recipeSaveQueue )
				dispatch_sync( m_recipeSaveQueue, ^{} );
			return;
		}
		m_recipesDirty = false;
		list = m_recipes;
	}
	if ( !m_recipeSaveQueue )
		m_recipeSaveQueue = dispatch_queue_create( "tometal.recipes", dispatch_queue_attr_make_with_qos_class( DISPATCH_QUEUE_SERIAL, QOS_CLASS_UTILITY, 0 ) );
	CMtlDevice *dev = this;
	std::string path = rpath;
	dispatch_block_t block = ^
	{
		char tmp[MAX_PATH];
		V_snprintf( tmp, sizeof( tmp ), "%s.%d.tmp", path.c_str(), (int)getpid() );
		FILE *f = fopen( tmp, "wb" );
		const uint32 hdr[3] = { kRecipeMagic, kRecipeVersion, (uint32)sizeof( MtlPipelineRecipe ) };
		const bool testFail = MtlTestSaveFails( s_testRecipeSaveFails );
		bool ok = f && fwrite( hdr, sizeof( hdr ), 1, f ) == 1 &&
			fwrite( list.data(), sizeof( MtlPipelineRecipe ), testFail ? list.size() / 2 : list.size(), f ) == ( testFail ? list.size() / 2 : list.size() ) && !testFail;
		if ( f && fclose( f ) != 0 )
			ok = false;
		if ( testFail )
			MtlLog( "test (-mtl_test_savefail): this pipeline list save stops part-way\n" );
		else if ( ok )
			MtlLogQuiet( "pipeline list saved: %u recipes\n", (uint)list.size() );
		// A short write (a full disk) must not replace the good list.
		if ( !ok || rename( tmp, path.c_str() ) != 0 )
		{
			unlink( tmp );
			Warning( "tometal: could not write the pipeline list %s; trying again at the next save\n", path.c_str() );
			std::lock_guard<std::mutex> lock( dev->m_pipelineMutex );
			dev->m_recipesDirty = true;
		}
	};
	if ( wait )
		dispatch_sync( m_recipeSaveQueue, block );
	else
		dispatch_async( m_recipeSaveQueue, block );
}

id<MTLBinaryArchive> CMtlDevice::ArchiveFor( const MtlPipelineRecipe &r )
{
	if ( m_archiveDir.empty() )
		return nil;
	return ShardAt( (uint)( MtlKeyHash()( r ) & 255 ) );
}

// A shard is opened once, by whoever needs it first: the draw that needs one of its pipelines, the startup pre-build,
// or the opener started with the archive (below, where m_archiveDir is set up). Opening one takes the directory lock, reads the
// whole file for its check and hands it to Metal, which on a cold USB disk took 0.3-1.5 s inside a frame when a draw
// in play was the first to need its shard (lane bms-r12-coldhitch). The per-shard mutex makes a second caller wait
// for the open in progress instead of opening the shard again behind the directory lock.
id<MTLBinaryArchive> CMtlDevice::ShardAt( uint index )
{
	if ( m_archiveDir.empty() )
		return nil;
	ArchiveShard &sh = m_shards[index & 255];
	{
		std::lock_guard<std::mutex> lock( m_shardMutex );
		if ( sh.opened )
			return sh.archive;
	}
	std::lock_guard<std::mutex> opening( sh.openMutex );
	{
		std::lock_guard<std::mutex> lock( m_shardMutex );
		if ( sh.opened )
			return sh.archive;		// opened while this caller waited
	}
	// Checked and opened under the directory lock (MtlOpenShard: it reads the file), published under m_shardMutex.
	char path[MAX_PATH];
	V_snprintf( path, sizeof( path ), "%s/%02x.metalarchive", m_archiveDir.c_str(), index & 255 );
	NSURL *url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
	MtlArchiveSum record;
	id<MTLBinaryArchive> archive = MtlOpenShard( this, path, &record );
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
	SaveRecipeList( false );
	MtlShaderCacheSave( false );
}

void CMtlDevice::SavePipelineCache()
{
	SaveRecipeList( true );
	MtlShaderCacheSave( true );
	if ( m_archiveQueue )
		dispatch_sync( m_archiveQueue, ^{} );		// let the queued additions reach their files
}

// A map starts loading (the engine's loading plaque, through shaderapi): while the startup pre-build is still going,
// the map's recorded recipes that are neither built nor building go to its front, so they are compiled during the
// loading screen. Once the pre-build is done there is nothing left to do: every map recipe is in its lists.
// Every named load replaces what the one before put at the front, also when this map has no list (lane bms-metal-rv3,
// item 9: the old map's remaining recipes stayed ahead of everything else).
void CMtlDevice::PrebuildMap( const char *map )
{
	char name[256];
	V_strncpy( name, V_UnqualifiedFileName( map ), sizeof( name ) );
	V_StripExtension( name, name, sizeof( name ) );
	V_strlower( name );
	auto it = m_mapRecipes.find( name );
	std::lock_guard<std::mutex> lock( m_pipelineMutex );
	const size_t dropped = m_prebuildFront.size();
	m_prebuildFront.clear();
	m_mapWaiting.clear();
	m_mapGen++;
	m_mapPrebuildName = name;
	m_mapTotal = m_mapBuilt = m_mapFailed = 0;
	m_mapPrebuildT0 = Plat_FloatTime();
	// The map's recorded pipelines' siblings, during its loading screen (taken to the sibling queue at the next Present).
	if ( it != m_mapRecipes.end() )
		for ( const MtlPipelineRecipe &r : it->second )
			if ( r.samples == 1 || r.samples == m_backSamples )
				SiblingUseLocked( r );
	if ( it == m_mapRecipes.end() || m_prebuildLoopDone )
	{
		if ( it != m_mapRecipes.end() || dropped || mtl_debug.GetInt() )
			MtlLog( "map %s (load %u): %s%s\n", name, m_mapGen, it == m_mapRecipes.end() ? "no recorded pipeline list" : "pre-build already done",
				dropped ? CFmtStr( "; %u recipes of the map before no longer go first", (uint)dropped ).Get() : "" );
		return;
	}
	uint listed = 0, queued = 0, building = 0;
	// With MSAA, the 1x recipes that have a copy at its sample count go last: they draw into the backbuffer only
	// without it.
	std::vector<MtlPipelineRecipe> ordered = it->second;
	if ( m_backSamples > 1 )
		std::stable_partition( ordered.begin(), ordered.end(),
			[this]( const MtlPipelineRecipe &r ) { return !m_msaaOriginals.count( r ); } );
	for ( const MtlPipelineRecipe &r : ordered )
	{
		if ( r.samples > 1 && r.samples != m_backSamples )
			continue;		// another MSAA setting's
		listed++;
		if ( m_recipePipelines.count( r ) || !m_mapWaiting.insert( r ).second )
			continue;		// built (or failed) already, or listed twice
		if ( m_pendingRecipes.count( r ) )
		{
			building++;		// counted when its build ends
			continue;
		}
		m_prebuildFront.push_back( r );
		queued++;
	}
	m_mapTotal = (uint)m_mapWaiting.size();
	MtlLog( "map %s (load %u): %u recorded pipelines at %ux, %u not built yet (%u being built): pre-built first\n", name, m_mapGen,
		listed, m_backSamples, queued, building );
}

// r's build ended (built, failed, or the pre-build could not make it): if the loading map needs it, count it. The last
// one logs how long the map's pipelines took, and says ready only if every one of them was built.
void CMtlDevice::MapNoteLocked( const MtlPipelineRecipe &r, bool built )
{
	if ( m_mapWaiting.empty() || !m_mapWaiting.erase( r ) )
		return;
	( built ? m_mapBuilt : m_mapFailed )++;
	if ( !m_mapWaiting.empty() )
		return;
	const double ms = ( Plat_FloatTime() - m_mapPrebuildT0 ) * 1000.0;
	if ( !m_mapFailed )
		MtlLog( "map %s (load %u): its pipelines ready %.0f ms after its load began (%u built)\n", m_mapPrebuildName.c_str(), m_mapGen, ms, m_mapBuilt );
	else
		MtlLog( "map %s (load %u): its pipelines' builds done %.0f ms after its load began: %u built, %u failed or left to its draws\n",
			m_mapPrebuildName.c_str(), m_mapGen, ms, m_mapBuilt, m_mapFailed );
}

// ---- siblings (see CMtlDevice::SibShader) ----

// The axis table's entry for a shader name, or -1.
static int MtlSibFileIndex( const std::string &name )
{
	static const std::unordered_map<std::string, int> s_index = []
	{
		std::unordered_map<std::string, int> m;
		for ( int i = 0; i < (int)ARRAYSIZE( s_MtlSibShaderAxes ); i++ )
			m.emplace( s_MtlSibShaderAxes[i].name, i );
		return m;
	}();
	std::string lower = name;
	for ( char &c : lower )
		c = (char)tolower( (unsigned char)c );
	auto it = s_index.find( lower );
	return it == s_index.end() ? -1 : it->second;
}

// Translation workers (FinishShader): a shipped shader of a static combo with sibling axes is now known by hash. The scan
// runs 300 ms after the first new one, so a material's whole set of dynamic combos is usually in by then.
void CMtlDevice::SiblingRegister( const CMtlShader *sh )
{
	if ( sh->m_staticIndex < 0 || sh->m_dynamicIndex < 0 || !mtl_prebuild_siblings.GetBool() || !m_sibQueue )
		return;
	const int file = MtlSibFileIndex( sh->m_name );
	if ( file < 0 )
		return;
	SibShader s;
	s.file = (uint16)file;
	s.statik = sh->m_staticIndex;
	s.dyn = sh->m_dynamicIndex;
	s.attribMask = sh->m_attribMask;
	s.fragDataMask = sh->m_fragDataMask;
	memcpy( s.attribMap, sh->m_attribMap, sizeof( s.attribMap ) );
	const uint64 key = ( (uint64)file << 32 ) | (uint32)sh->m_staticIndex;
	std::lock_guard<std::mutex> lock( m_sibMutex );
	if ( m_sibStopped )
		return;
	m_sibShaders.emplace( sh->m_hash, s );		// (two combos with the same MSL: the same metadata)
	m_sibStatics[key].emplace( sh->m_dynamicIndex, sh->m_hash );
	m_sibDirty.insert( key );
	if ( m_sibScanScheduled )
		return;
	m_sibScanScheduled = true;
	CMtlDevice *dev = this;
	dispatch_group_t group = m_prebuildGroup;
	dispatch_group_enter( group );		// (under m_sibMutex: Shutdown sets m_sibStopped under it before it waits for the group)
	dispatch_after( dispatch_time( DISPATCH_TIME_NOW, 300 * NSEC_PER_MSEC ), m_sibQueue, ^{
		@autoreleasepool
		{
			dev->SiblingScan();
		}
		dispatch_group_leave( group );
	} );
}

// Every recipe known, indexed by shader hash (once): the persisted and shipped lists (m_recipeSet, MSAA copies included)
// and the map lists. A recipe of them is never queued as a sibling (the lists' own loop builds it).
void CMtlDevice::SiblingIndexLocked()
{
	if ( m_sibIndexed )
		return;
	m_sibIndexed = true;
	std::vector<MtlPipelineRecipe> known;
	{
		std::lock_guard<std::mutex> lock2( m_pipelineMutex );
		known.assign( m_recipeSet.begin(), m_recipeSet.end() );
	}
	for ( const auto &m : m_mapRecipes )
		known.insert( known.end(), m.second.begin(), m.second.end() );
	for ( const MtlPipelineRecipe &r : known )
	{
		if ( !m_sibSourceSet.insert( r ).second )
			continue;
		const uint32 idx = (uint32)m_sibSources.size();
		m_sibSources.push_back( r );
		m_sibByHash[r.vsHash].push_back( idx );
		if ( r.psHash != r.vsHash )
			m_sibByHash[r.psHash].push_back( idx );
	}
}

// The recipes that use the static combos registered since the last scan: their siblings, queued.
void CMtlDevice::SiblingScan()
{
	std::vector<MtlPipelineRecipe> out;
	const double t0 = Plat_FloatTime();
	uint candidates = 0;
	{
		std::lock_guard<std::mutex> lock( m_sibMutex );
		if ( m_sibStopped || m_stopPrebuild )
		{
			m_sibScanScheduled = false;
			return;
		}
		if ( !m_sibListsReady )
		{
			// (still scheduled) again in 300 ms
			CMtlDevice *dev = this;
			dispatch_group_t group = m_prebuildGroup;
			dispatch_group_enter( group );
			dispatch_after( dispatch_time( DISPATCH_TIME_NOW, 300 * NSEC_PER_MSEC ), m_sibQueue, ^{
				@autoreleasepool
				{
					dev->SiblingScan();
				}
				dispatch_group_leave( group );
			} );
			return;
		}
		m_sibScanScheduled = false;
		SiblingIndexLocked();
		std::unordered_set<uint32> cand;
		for ( uint64 key : m_sibDirty )
		{
			auto st = m_sibStatics.find( key );
			if ( st == m_sibStatics.end() )
				continue;
			for ( const auto &d : st->second )
			{
				auto it = m_sibByHash.find( d.second );
				if ( it != m_sibByHash.end() )
					cand.insert( it->second.begin(), it->second.end() );
			}
		}
		m_sibDirty.clear();
		candidates = (uint)cand.size();
		for ( uint32 idx : cand )
			SiblingGenerateLocked( m_sibSources[idx], &out );
	}
	if ( !out.empty() || mtl_debug.GetInt() )
		SiblingQueue( out, CFmtStr( "the map's shaders: %u known recipes use them, %.1f ms", candidates, ( Plat_FloatTime() - t0 ) * 1000.0 ).Get() );
}

// A draw uses r for the first time this session (built ahead or for it): its siblings are likely next, the same surface
// in fog, in a reflection, in or out of the sun's shadows. Collected under m_pipelineMutex; Present hands them to the
// sibling queue (SiblingFlushUses), so the drawing thread does nothing more.
void CMtlDevice::SiblingUseLocked( const MtlPipelineRecipe &r )
{
	if ( m_sibQueue && mtl_prebuild_siblings.GetBool() && m_sibUseSeen.insert( r ).second )
		m_sibUsePending.push_back( r );
}

void CMtlDevice::SiblingFlushUses()
{
	std::vector<MtlPipelineRecipe> uses;
	{
		std::lock_guard<std::mutex> lock( m_pipelineMutex );
		if ( m_sibUsePending.empty() )
			return;
		uses.swap( m_sibUsePending );
	}
	std::lock_guard<std::mutex> lock( m_sibMutex );
	if ( m_sibStopped )
		return;
	CMtlDevice *dev = this;
	dispatch_group_async( m_prebuildGroup, m_sibQueue, ^{
		std::vector<MtlPipelineRecipe> out;
		const double t0 = Plat_FloatTime();
		{
			std::lock_guard<std::mutex> lock2( dev->m_sibMutex );
			if ( dev->m_sibStopped || !dev->m_sibListsReady )
				return;
			dev->SiblingIndexLocked();
			for ( const MtlPipelineRecipe &rc : uses )
			{
				if ( dev->m_sibSourceSet.insert( rc ).second )
				{
					const uint32 idx = (uint32)dev->m_sibSources.size();
					dev->m_sibSources.push_back( rc );
					dev->m_sibByHash[rc.vsHash].push_back( idx );
					if ( rc.psHash != rc.vsHash )
						dev->m_sibByHash[rc.psHash].push_back( idx );
				}
				dev->SiblingGenerateLocked( rc, &out );
			}
		}
		if ( !out.empty() || mtl_debug.GetInt() )
			dev->SiblingQueue( out, CFmtStr( "%u pipelines drawn or listed for the map, %.1f ms", (uint)uses.size(), ( Plat_FloatTime() - t0 ) * 1000.0 ).Get() );
	} );
}

// r's siblings: along each axis of mtlsiblingaxes.h in turn, every value of that axis's variables in r's vertex and pixel
// shaders (the fog axis changes both shaders together), the rest of r kept. A sibling whose shader was not made (or is
// not shipped) is left out, and so is one whose vertex shader reads other attributes or whose pixel shader writes other
// targets (unless the vertex shader reads fewer: those attributes are dropped from the layout).
void CMtlDevice::SiblingGenerateLocked( const MtlPipelineRecipe &r, std::vector<MtlPipelineRecipe> *out )
{
	auto vi = m_sibShaders.find( r.vsHash ), pi = m_sibShaders.find( r.psHash );
	const SibShader *sv = vi != m_sibShaders.end() && vi->second.file < ARRAYSIZE( s_MtlSibShaderAxes ) ? &vi->second : nullptr;
	const SibShader *sp = pi != m_sibShaders.end() && pi->second.file < ARRAYSIZE( s_MtlSibShaderAxes ) ? &pi->second : nullptr;
	if ( !sv && !sp )
		return;
	const std::unordered_map<int32, uint64> *vsSet = nullptr, *psSet = nullptr;
	if ( sv )
	{
		auto it = m_sibStatics.find( ( (uint64)sv->file << 32 ) | (uint32)sv->statik );
		vsSet = it != m_sibStatics.end() ? &it->second : nullptr;
	}
	if ( sp )
	{
		auto it = m_sibStatics.find( ( (uint64)sp->file << 32 ) | (uint32)sp->statik );
		psSet = it != m_sibStatics.end() ? &it->second : nullptr;
	}
	struct Var { bool ps; uint32 mult; uint8 count, cur; };
	for ( int axis = 0; axis < kMtlSibAxes; axis++ )
	{
		Var vars[16];
		int n = 0;
		uint total = 1;
		for ( int side = 0; side < 2; side++ )
		{
			const SibShader *s = side ? sp : sv;
			if ( !s )
				continue;
			const MtlSibShaderAxes &a = s_MtlSibShaderAxes[s->file];
			for ( int i = 0; i < a.n && n < 16; i++ )
			{
				if ( a.v[i].axis != axis )
					continue;
				vars[n++] = { side == 1, a.v[i].mult, a.v[i].count, (uint8)( ( s->dyn / a.v[i].mult ) % a.v[i].count ) };
				total *= a.v[i].count;
			}
		}
		if ( !n || total > 64 )
			continue;
		for ( uint c = 0; c < total; c++ )
		{
			int32 dv = sv ? sv->dyn : 0, dp = sp ? sp->dyn : 0;
			bool changed = false;
			uint rest = c;
			for ( int i = 0; i < n; i++ )
			{
				const int digit = (int)( rest % vars[i].count );
				rest /= vars[i].count;
				if ( digit == vars[i].cur )
					continue;
				changed = true;
				( vars[i].ps ? dp : dv ) += ( digit - (int)vars[i].cur ) * (int32)vars[i].mult;
			}
			if ( !changed )
				continue;
			MtlPipelineRecipe s = r;
			if ( sv && dv != sv->dyn )
			{
				if ( !vsSet )
					continue;
				auto h = vsSet->find( dv );
				if ( h == vsSet->end() )
					continue;
				const SibShader &nv = m_sibShaders[h->second];
				if ( ( nv.attribMask & ~sv->attribMask ) != 0 )
					continue;		// reads an attribute r's layout lacks
				bool same = true;
				for ( int a = 0; a < 16; a++ )
					if ( ( nv.attribMask & ( 1u << a ) ) && nv.attribMap[a] != sv->attribMap[a] )
						same = false;
				if ( !same )
					continue;
				s.vsHash = h->second;
				if ( nv.attribMask != sv->attribMask )
				{
					// Fewer attributes: BuildRecipe would leave the others out, and the streams nothing reads then.
					for ( int a = 0; a < 16; a++ )
						if ( !( nv.attribMask & ( 1u << a ) ) )
						{
							s.attrFormat[a] = 0;
							s.attrOffset[a] = 0;
							s.attrBuffer[a] = 0;
						}
					for ( int b = 0; b < 8; b++ )
					{
						bool used = false;
						for ( int a = 0; a < 16; a++ )
							used |= s.attrFormat[a] && s.attrBuffer[a] == b;
						if ( !used )
						{
							s.layoutStride[b] = 0;
							s.layoutStep[b] = 0;
						}
					}
				}
			}
			if ( sp && dp != sp->dyn )
			{
				if ( !psSet )
					continue;
				auto h = psSet->find( dp );
				if ( h == psSet->end() )
					continue;
				if ( m_sibShaders[h->second].fragDataMask != sp->fragDataMask )
					continue;		// other targets written: other write masks
				s.psHash = h->second;
			}
			if ( !m_sibSourceSet.count( s ) && m_sibQueued.insert( s ).second )
				out->push_back( s );		// (a recipe of the lists, or one drawn already, is no sibling to build)
		}
	}
}

// Queues the siblings not built or building, newest first (the map that loads now before an earlier one's), up to
// mtl_prebuild_siblings_max a session, and only at the backbuffer's sample count (or 1x).
void CMtlDevice::SiblingQueue( std::vector<MtlPipelineRecipe> &list, const char *why )
{
	if ( !mtl_prebuild_siblings.GetBool() )
		return;		// turned off since (a cfg runs after the startup shader preload began)
	std::lock_guard<std::mutex> lock( m_pipelineMutex );
	if ( m_stopPrebuild )
		return;
	const uint cap = (uint)MAX( 0, mtl_prebuild_siblings_max.GetInt() );
	uint added = 0, capped = 0;
	std::vector<MtlPipelineRecipe> batch;
	for ( const MtlPipelineRecipe &r : list )
	{
		if ( r.samples > 1 && r.samples != m_backSamples )
			continue;
		if ( m_recipePipelines.count( r ) || m_pendingRecipes.count( r ) )
			continue;
		if ( m_sibTotal >= cap )
		{
			capped++;
			continue;
		}
		batch.push_back( r );
		m_sibTotal++;
		added++;
	}
	if ( added )
	{
		if ( m_sibPending == 0 )
			m_sibT0 = Plat_FloatTime();
		m_sibPending += added;
		m_prebuildSiblings.insert( m_prebuildSiblings.begin(), batch.begin(), batch.end() );
	}
	// Routine, per batch and often during play, under m_pipelineMutex: stdout only (MtlLogQuiet, as lane bms-r12-playhitch
	// does for the other routine pipeline lines; merge bms-int-37). mtl_log_console 1 or mtl_debug brings it back.
	if ( added || capped || mtl_debug.GetInt() )
		MtlLogQuiet( "pipeline siblings: %u queued (%s)%s\n", added, why, capped ? CFmtStr( "; %u over mtl_prebuild_siblings_max", capped ).Get() : "" );
	if ( added )
		StartPrebuildLocked();
}

// A sibling's pre-build ended (m_pipelineMutex held). The last one of a batch logs the totals.
void CMtlDevice::SiblingDoneLocked( bool built, bool compiled, bool buildable, bool ours, const MtlPipelineRecipe &r )
{
	if ( !ours )
		;		// built or building elsewhere
	else if ( !buildable )
		m_sibSkipped++;
	else if ( !built )
		m_sibFailed++;
	else
	{
		m_sibBuilt++;
		m_sibCompiled += compiled;
		m_sibBuiltSet.insert( r );
	}
	if ( m_sibPending > 0 && --m_sibPending == 0 )
		MtlLogQuiet( "pipeline siblings: %u built (%u compiled, %u from the archives), %u not buildable ahead, %u failed; %.0f ms after the batch began; "
			"%u used by draws so far\n", m_sibBuilt, m_sibCompiled, m_sibBuilt - m_sibCompiled, m_sibSkipped, m_sibFailed,
			( Plat_FloatTime() - m_sibT0 ) * 1000.0, m_sibUsed );
}

void CMtlDevice::SiblingShutdown()
{
	{
		std::lock_guard<std::mutex> lock( m_sibMutex );
		m_sibStopped = true;
	}
	std::lock_guard<std::mutex> lock( m_pipelineMutex );
	if ( m_sibTotal )
		MtlLog( "pipeline siblings this session: %u queued, %u built (%u compiled), %u not buildable ahead, %u failed, %u used by draws\n",
			m_sibTotal, m_sibBuilt, m_sibCompiled, m_sibSkipped, m_sibFailed, m_sibUsed );
}

void IDirect3DDevice9::PrebuildMapPipelines( const char *pMapName )
{
	if ( m_mtl && pMapName && pMapName[0] )
		m_mtl->PrebuildMap( pMapName );
}

// The engine asks from its main thread, before it renders the frame it captures. The frames still queued for the
// render thread are counted in: the three frames from now are drawn whole (DrawRequired).
void IDirect3DDevice9::CaptureFrame()
{
	// -mtl_test_capture_asplayed: a screenshot shows the frame as it is played, its skipped draws left out (the jpeg
	// pairs of lane bms-metal-required).
	static const bool bAsPlayed = CommandLine()->FindParm( "-mtl_test_capture_asplayed" ) != 0;
	if ( m_mtl && !bAsPlayed )
		m_mtl->m_captureFrames = 3;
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
	// (Copies for ToGL's interface, which nothing reads: the device reads the CMtlShader once it is translated.)
	if ( sh->m_xlatState.load( std::memory_order_acquire ) == kMtlXlatDone )
	{
		ps->m_pixHighWater = sh->m_highWater;
		ps->m_pixSamplerMask = sh->m_samplerMask;
		ps->m_pixSamplerTypes = sh->m_samplerTypes;
		ps->m_pixFragDataMask = sh->m_fragDataMask;
	}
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
			MtlReleaseShader( m_shader );	// cancels a queued translation, lets one in flight and a compile finish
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
	// (Copies for ToGL's interface, which nothing reads: the device reads the CMtlShader once it is translated.)
	if ( sh->m_xlatState.load( std::memory_order_acquire ) == kMtlXlatDone )
	{
		vs->m_vtxHighWater = sh->m_highWater;
		vs->m_vtxHighWaterBone = sh->m_highWaterBone;
		memcpy( vs->m_vtxAttribMap, sh->m_attribMap, sizeof( vs->m_vtxAttribMap ) );
		uint maxAttr = 0;
		for ( int i = 0; i < 16; i++ )
			if ( sh->m_attribMap[i] != 0xBB )
				maxAttr = i;
		vs->m_maxVertexAttrs = maxAttr + 1;
	}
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
			MtlReleaseShader( m_shader );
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
	return MtlShaderCompileDone( sh );		// translated, and its library compiled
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
	MtlShaderReady( vs->m_shader );
	MtlShaderReady( psA->m_shader );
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
	MtlShaderReady( psB->m_shader );
	key.ps = MtlShaderKeyId( psB->m_shader );
	id<MTLRenderPipelineState> green = dev->GetPipeline( key, vs->m_shader, psB->m_shader, nullptr );
	MtlLog( "pipeline key test: red shader %p (msl %016llx), green shader %p (msl %016llx), same address %s; pipelines %s\n",
		addrA, (unsigned long long)hashA, (void *)psB->m_shader, (unsigned long long)psB->m_shader->m_hash,
		addrA == (const void *)psB->m_shader ? "yes" : "no",
		( red && green && red == green ) ? "SAME: the green shader would draw with the red shader's pipeline" : ( red && green ) ? "different (correct)" : "missing" );
	psB->Release( 0 );
	vs->Release( 0 );
}
