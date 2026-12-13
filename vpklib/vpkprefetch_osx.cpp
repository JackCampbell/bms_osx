//===== Mac only (lane bms-r13-loadtime): level-load prefetch from the VPKs, and a file I/O trace =====//
//
// Level loads read about 1 GB from the VPK archives on the main thread: one 1 MiB read-cache line at a time
// (CPackedStoreReadCache), in the order the loaders ask, hopping between ~100 archive files. On a hard disk each line
// costs a seek (~15-20 ms), so a cold load spends 30-60 s waiting on the disk while the same load with the data in the
// file cache takes ~6 s.
//
// When a map's BSP is opened from a VPK (the first thing a map load, a save load or a level change reads), a
// background thread works out which files the load will read, from the map alone:
//   the BSP; every VMT the BSP names (texdata strings, entity keys) and the textures those VMTs name; every model the
//   BSP names (static props, entity keys), its .vvd/.dx90.vtx/.phy/.ani, its include models, the gib and ragdoll
//   models its .phy's break sections name, and its materials. VMTs in the BSP's pakfile (the cubemap patches of
//   world materials) are read from there; what they include is looked up in the VPKs. Lumps and game lumps stored
//   LZMA-compressed (Blue Shift's maps) are expanded first.
// It turns them into the 1 MiB archive lines the engine's read cache will ask for, drops the lines already in the
// macOS file cache (mincore) and reads the rest with a few threads (pread into a scratch buffer, runs of up to 8 MiB
// sorted by archive and offset), in the order the load needs them: the BSP, the materials' lines, then each round
// of models' lines (the MDLs are parsed from the file cache afterwards, not read one seek at a time), then the rest.
// The file cache then holds them when the main thread asks. Nothing the engine loads changes: the engine still
// reads, checks and uses the same bytes in the same order; it only finds them in memory.
//
// BMS_PREFETCH=0 turns it off; BMS_PREFETCH_THREADS (default 3) sets the reader threads.
//
// BMS_IO_TRACE=<file> writes one tab-separated line per event, for devtools/bytematch/bms/macos/loadtime/iotrace.py:
//   V  ms thread store file archive offset size   a file opened inside a VPK (CPackedStore::OpenFile)
//   L  ms thread store archive line bytes ms      a 1 MiB VPK read-cache line read through the engine (ReadCacheLine)
//   O  ms thread handle path ms                   a loose or archive file opened by filesystem_stdio (handle 0: failed)
//   R  ms thread handle offset size got ms        a read through filesystem_stdio
//   C  ms thread handle                           a close
//   P  ms thread archive offset bytes ms          a prefetch read
//   Q  ms thread text                             a prefetch summary line
// thread is M (main) or W (any other). Linux and Windows never build this file (projects.json darwin_additions).
//
//===========================================================================================================//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include <pthread.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <algorithm>
#include <string>
#include <vector>
#include <set>
#include <map>
#include <utility>
#include "tier0/platform.h"
#include "tier0/threadtools.h"
#include "tier0/dbg.h"
#include "tier1/strtools.h"
#include "tier1/lzmaDecoder.h"
#include "vpklib/packedstore.h"
#include "packedstore_internal.h"
#include "vpklib/vpkprefetch_osx.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Trace
//-----------------------------------------------------------------------------
static FILE *s_pTrace;
static pthread_once_t s_TraceOnce = PTHREAD_ONCE_INIT;
static pthread_mutex_t s_TraceMutex = PTHREAD_MUTEX_INITIALIZER;

static void TraceFlush()
{
	pthread_mutex_lock( &s_TraceMutex );
	if ( s_pTrace )
		fflush( s_pTrace );
	pthread_mutex_unlock( &s_TraceMutex );
}

static void TraceInit()
{
	const char *pPath = getenv( "BMS_IO_TRACE" );
	if ( !pPath || !*pPath )
		return;
	s_pTrace = fopen( pPath, "w" );
	if ( !s_pTrace )
		return;
	setvbuf( s_pTrace, NULL, _IOFBF, 1 << 20 );
	atexit( TraceFlush );
}

bool VPKTraceOn_OSX()
{
	pthread_once( &s_TraceOnce, TraceInit );
	return s_pTrace != NULL;
}

void VPKTrace_OSX( char chTag, const char *pFmt, ... )
{
	if ( !VPKTraceOn_OSX() )
		return;
	const double flNowMs = Plat_FloatTime() * 1000.0;
	const char chThread = ThreadInMainThread() ? 'M' : 'W';
	va_list args;
	va_start( args, pFmt );
	pthread_mutex_lock( &s_TraceMutex );
	fprintf( s_pTrace, "%c\t%.3f\t%c\t", chTag, flNowMs, chThread );
	vfprintf( s_pTrace, pFmt, args );
	fputc( '\n', s_pTrace );
	pthread_mutex_unlock( &s_TraceMutex );
	va_end( args );
}

void VPKTraceLine_OSX( const char *pStore, int nArchive, int nLine, int nBytes, double flStartSeconds )
{
	if ( flStartSeconds > 0.0 )
		VPKTrace_OSX( 'L', "%s\t%d\t%d\t%d\t%.3f", pStore, nArchive, nLine, nBytes, ( Plat_FloatTime() - flStartSeconds ) * 1000.0 );
}

//-----------------------------------------------------------------------------
// The stores the engine has opened files from. A store unregisters itself in its destructor; the prefetch thread
// only touches a store while holding s_StoreMutex, so it never sees a destroyed one.
//-----------------------------------------------------------------------------
static pthread_mutex_t s_StoreMutex = PTHREAD_MUTEX_INITIALIZER;
static std::vector<CPackedStore *> s_Stores;

void VPKPrefetchRegisterStore_OSX( CPackedStore *pStore )
{
	pthread_mutex_lock( &s_StoreMutex );
	if ( std::find( s_Stores.begin(), s_Stores.end(), pStore ) == s_Stores.end() )
		s_Stores.push_back( pStore );
	pthread_mutex_unlock( &s_StoreMutex );
}

void VPKPrefetchUnregisterStore_OSX( CPackedStore *pStore )
{
	pthread_mutex_lock( &s_StoreMutex );
	s_Stores.erase( std::remove( s_Stores.begin(), s_Stores.end(), pStore ), s_Stores.end() );
	pthread_mutex_unlock( &s_StoreMutex );
}

//-----------------------------------------------------------------------------
// Prefetch
//-----------------------------------------------------------------------------
namespace
{

const int64 k_nLine = 1 << 20;			// CPackedStoreReadCache::k_cubCacheBufferSize
const int64 k_nMaxRun = 8 << 20;		// longest single prefetch read
const int64 k_nSmallArchive = 64 << 20;	// an archive this small that holds VMTs is read whole (bms_materials_000: 14 MB)

struct Located_t
{
	int m_nArchive;		// index into CPrefetch::m_Archives
	int64 m_nOffset;
	int64 m_nSize;
};

struct Run_t
{
	int m_nArchive;
	int64 m_nOffset;
	int64 m_nSize;
	bool operator<( const Run_t &o ) const
	{
		return m_nArchive != o.m_nArchive ? m_nArchive < o.m_nArchive : m_nOffset < o.m_nOffset;
	}
};

static volatile int s_nGeneration;	// a newer map's prefetch makes older ones stop
static __thread bool t_bPrefetchThread;	// the prefetch thread's own OpenFile lookups are not hooked

std::string Lower( const std::string &in )
{
	std::string out;
	out.reserve( in.size() );
	for ( size_t i = 0; i < in.size(); ++i )
	{
		char c = in[i];
		if ( c == '\\' )
			c = '/';
		else if ( c >= 'A' && c <= 'Z' )
			c = c - 'A' + 'a';
		if ( c == '/' && ( out.empty() || out[out.size() - 1] == '/' ) )
			continue;	// no leading or double slashes
		out += c;
	}
	size_t b = out.find_first_not_of( " \t" ), e = out.find_last_not_of( " \t" );
	return b == std::string::npos ? std::string() : out.substr( b, e - b + 1 );
}

bool EndsWith( const std::string &s, const char *pSuffix )
{
	size_t n = strlen( pSuffix );
	return s.size() >= n && s.compare( s.size() - n, n, pSuffix ) == 0;
}

int32 I32( const std::string &d, int64 o )
{
	if ( o < 0 || o + 4 > (int64)d.size() )
		return 0;
	int32 v;
	memcpy( &v, &d[(size_t)o], 4 );
	return v;
}

std::string Str( const std::string &d, int64 o )
{
	if ( o < 0 || o >= (int64)d.size() )
		return std::string();
	size_t e = d.find( '\0', (size_t)o );
	if ( e == std::string::npos )
		return std::string();
	return d.substr( (size_t)o, e - (size_t)o );
}

// A BSP lump or game lump stored LZMA-compressed (Valve's lzma_header_t, then the stream; bspzip -repack writes them:
// Blue Shift's maps keep their entities, texture names and static props this way), expanded in place.
bool Expand( std::string &d )
{
	if ( d.size() < sizeof( lzma_header_t ) || !CLZMA::IsCompressed( (unsigned char *)&d[0] ) )
		return false;
	lzma_header_t hdr;
	memcpy( &hdr, d.data(), sizeof( hdr ) );
	if ( hdr.actualSize == 0 || hdr.actualSize > ( 256u << 20 ) || (uint64)hdr.lzmaSize + sizeof( hdr ) > d.size() )
		return false;
	std::string out( hdr.actualSize, '\0' );
	if ( CLZMA::Uncompress( (unsigned char *)&d[0], (unsigned char *)&out[0] ) != hdr.actualSize )
		return false;
	d.swap( out );
	return true;
}

// A VMT's $parameters that have a path-like value (key, value), and its patch includes.
void ScanVMT( const std::string &text, std::vector<std::pair<std::string, std::string> > &values, std::vector<std::string> &includes )
{
	std::vector<std::string> toks;
	size_t i = 0, n = text.size();
	while ( i < n )
	{
		char c = text[i];
		if ( c == '/' && i + 1 < n && text[i + 1] == '/' )
		{
			while ( i < n && text[i] != '\n' )
				++i;
		}
		else if ( c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\0' )
			++i;
		else if ( c == '{' || c == '}' )
		{
			toks.push_back( std::string( 1, c ) );
			++i;
		}
		else if ( c == '"' )
		{
			size_t e = text.find( '"', i + 1 );
			if ( e == std::string::npos )
				e = n;
			toks.push_back( text.substr( i + 1, e - i - 1 ) );
			i = e + 1;
		}
		else
		{
			size_t b = i;
			while ( i < n && !strchr( " \t\r\n{}\"", text[i] ) && text[i] )
				++i;
			toks.push_back( text.substr( b, i - b ) );
		}
	}
	for ( size_t k = 0; k + 1 < toks.size(); ++k )
	{
		const std::string &key = toks[k], &val = toks[k + 1];
		if ( key == "{" || key == "}" || val == "{" || val == "}" || key.empty() )
			continue;
		if ( !strcasecmp( key.c_str(), "include" ) )
		{
			includes.push_back( val );
			++k;
		}
		else if ( key[0] == '$' || key[0] == '%' )
		{
			bool bLetters = false;
			for ( size_t j = 0; j < val.size(); ++j )
				if ( ( val[j] >= 'a' && val[j] <= 'z' ) || ( val[j] >= 'A' && val[j] <= 'Z' ) || val[j] == '_' )
					bLetters = true;
			if ( bLetters && val.find( '[' ) == std::string::npos )
				values.push_back( std::make_pair( Lower( key.substr( 1 ) ), val ) );
			++k;
		}
	}
}

class CPrefetch
{
public:
	CPrefetch( const std::string &map, int nGeneration ) : m_Map( map ), m_nGeneration( nGeneration ) {}
	~CPrefetch()
	{
		for ( size_t i = 0; i < m_Fds.size(); ++i )
			if ( m_Fds[i] >= 0 )
				close( m_Fds[i] );
	}

	void Run( const std::string &bspArchive, int64 nOffset, int64 nSize );

private:
	bool Stale() const { return m_nGeneration != s_nGeneration; }
	bool Locate( const std::string &name, Located_t &out );
	int ArchiveIndex( const char *pPath );
	int Fd( int nArchive );
	bool ReadBytes( const Located_t &loc, std::string &out, int64 nMax = -1 );
	void ReadWhole( int nArchive );
	void Want( const Located_t &loc );
	void Material( const std::string &name );
	void Models( std::vector<std::string> names );
	void ParseBSP( const Located_t &bsp );
	void ParsePak( const Located_t &pak );
	void ReadWanted();

	// nThreads threads run Work( i ) for i in [0, n)
	struct Pool_t
	{
		CPrefetch *m_pThis;
		int m_nKind;		// 0: read m_pRuns[i] into the file cache; 1: read m_pLocs[i] into m_pData[i]
		std::vector<Run_t> *m_pRuns;
		const std::vector<Located_t> *m_pLocs;
		std::vector<std::string> *m_pData;
		size_t m_nCount;
		size_t m_nNext;
		int64 m_nBytes;
		int m_nReads;
		pthread_mutex_t m_Mutex;
	};
	static void *PoolThread( void *p );
	void RunPool( Pool_t &pool, int nThreads );

	std::string m_Map;
	int m_nGeneration;
	int m_nThreads = 3;
	std::vector<std::string> m_Archives;
	std::map<std::string, int> m_ArchiveIndex;
	std::vector<int> m_Fds;
	std::vector<Run_t> m_Wanted;
	std::set<std::string> m_DoneMaterials, m_DoneModels;
	std::vector<std::string> m_Materials, m_Models;
	std::map<int, std::string> m_WholeArchives;	// small archives holding VMTs, in memory
	std::map<std::string, Located_t> m_PakVMTs;		// the BSP pakfile's stored (uncompressed) VMTs
	std::set<int> m_TriedWhole;
	int m_nFiles = 0;
	std::set<std::pair<int, int64> > m_DoneLines;	// (archive, line) already checked and, if needed, read
	int64 m_nWantedBytes = 0, m_nReadBytes = 0, m_nBspBytes = 0, m_nBudget = 0;
	int m_nReads = 0;
};

int CPrefetch::ArchiveIndex( const char *pPath )
{
	std::map<std::string, int>::iterator it = m_ArchiveIndex.find( pPath );
	if ( it != m_ArchiveIndex.end() )
		return it->second;
	int n = (int)m_Archives.size();
	m_Archives.push_back( pPath );
	m_Fds.push_back( -2 );
	m_ArchiveIndex[pPath] = n;
	return n;
}

int CPrefetch::Fd( int nArchive )
{
	if ( m_Fds[nArchive] == -2 )
	{
		m_Fds[nArchive] = open( m_Archives[nArchive].c_str(), O_RDONLY );
		if ( m_Fds[nArchive] >= 0 )
			fcntl( m_Fds[nArchive], F_RDAHEAD, 0 );	// read exactly the lines asked for
	}
	return m_Fds[nArchive];
}

// Where the engine's VPKs keep a file (the first registered store that has it). Only files in numbered archives are
// prefetched; data embedded in a _dir.vpk or kept in the directory's preload bytes is left to the engine.
bool CPrefetch::Locate( const std::string &name, Located_t &out )
{
	bool bFound = false;
	char szArchive[MAX_PATH];
	pthread_mutex_lock( &s_StoreMutex );
	for ( size_t i = 0; i < s_Stores.size() && !bFound; ++i )
	{
		CPackedStoreFileHandle h = s_Stores[i]->OpenFile( name.c_str() );
		if ( !h || h.m_nFileNumber == VPKFILENUMBER_EMBEDDED_IN_DIR_FILE )
			continue;
		const int64 nSize = (int64)h.m_nFileSize - h.m_nMetaDataSize;
		if ( nSize <= 0 )
			continue;
		s_Stores[i]->GetDataFileName( szArchive, sizeof( szArchive ), h.m_nFileNumber );
		out.m_nOffset = (int64)(uint32)h.m_nFileOffset;
		out.m_nSize = nSize;
		bFound = true;
	}
	pthread_mutex_unlock( &s_StoreMutex );
	if ( bFound )
		out.m_nArchive = ArchiveIndex( szArchive );
	return bFound;
}

bool CPrefetch::ReadBytes( const Located_t &loc, std::string &out, int64 nMax )
{
	const int64 nSize = nMax >= 0 && nMax < loc.m_nSize ? nMax : loc.m_nSize;
	std::map<int, std::string>::iterator it = m_WholeArchives.find( loc.m_nArchive );
	if ( it != m_WholeArchives.end() )
	{
		if ( loc.m_nOffset + nSize > (int64)it->second.size() )
			return false;
		out.assign( it->second, (size_t)loc.m_nOffset, (size_t)nSize );
		return true;
	}
	int fd = Fd( loc.m_nArchive );
	if ( fd < 0 )
		return false;
	out.resize( (size_t)nSize );
	int64 nDone = 0;
	while ( nDone < nSize )
	{
		ssize_t n = pread( fd, &out[(size_t)nDone], (size_t)( nSize - nDone ), loc.m_nOffset + nDone );
		if ( n <= 0 )
			return false;
		nDone += n;
	}
	return true;
}

// A small archive that holds VMTs is read whole, in one sequential read, instead of one seek per VMT.
void CPrefetch::ReadWhole( int nArchive )
{
	if ( !m_TriedWhole.insert( nArchive ).second )
		return;
	struct stat st;
	int fd = Fd( nArchive );
	if ( fd < 0 || fstat( fd, &st ) != 0 || st.st_size > k_nSmallArchive )
		return;
	std::string &all = m_WholeArchives[nArchive];
	all.resize( (size_t)st.st_size );
	int64 nDone = 0;
	while ( nDone < st.st_size )
	{
		ssize_t n = pread( fd, &all[(size_t)nDone], (size_t)( st.st_size - nDone ), nDone );
		if ( n <= 0 )
			break;
		nDone += n;
	}
	if ( nDone != st.st_size )
		m_WholeArchives.erase( nArchive );
}

void CPrefetch::Want( const Located_t &loc )
{
	Run_t r;
	r.m_nArchive = loc.m_nArchive;
	r.m_nOffset = loc.m_nOffset & ~( k_nLine - 1 );
	r.m_nSize = ( ( loc.m_nOffset + loc.m_nSize + k_nLine - 1 ) & ~( k_nLine - 1 ) ) - r.m_nOffset;
	m_Wanted.push_back( r );
	++m_nFiles;
}

void CPrefetch::Material( const std::string &nameIn )
{
	std::string name = Lower( nameIn );
	if ( name.compare( 0, 10, "materials/" ) == 0 )
		name = name.substr( 10 );
	if ( EndsWith( name, ".vmt" ) )
		name = name.substr( 0, name.size() - 4 );
	if ( name.empty() || !m_DoneMaterials.insert( name ).second || Stale() )
		return;
	std::string text;
	std::map<std::string, Located_t>::const_iterator pak = m_PakVMTs.find( "materials/" + name + ".vmt" );
	if ( pak != m_PakVMTs.end() )
	{
		// the map's pakfile comes first in the engine's search paths; the BSP's lines are already wanted
		if ( !ReadBytes( pak->second, text, 256 << 10 ) )
			return;
	}
	else
	{
		Located_t loc;
		if ( !Locate( "materials/" + name + ".vmt", loc ) )
			return;
		Want( loc );
		ReadWhole( loc.m_nArchive );
		if ( !ReadBytes( loc, text, 256 << 10 ) )
			return;
	}
	std::vector<std::pair<std::string, std::string> > values;
	std::vector<std::string> includes;
	ScanVMT( text, values, includes );
	for ( size_t i = 0; i < values.size(); ++i )
	{
		std::string t = Lower( values[i].second );
		if ( EndsWith( t, ".vtf" ) )
			t = t.substr( 0, t.size() - 4 );
		Located_t tex;
		if ( Locate( "materials/" + t + ".vtf", tex ) )
		{
			Want( tex );
			// Black Mesa's generated replacements ("<texture>_hotfix_<parameter>_generated.vtf")
			if ( Locate( "materials/" + t + "_hotfix_" + values[i].first + "_generated.vtf", tex ) )
				Want( tex );
		}
		if ( Locate( "materials/" + name + "_hotfix_" + values[i].first + "_generated.vtf", tex ) )
			Want( tex );
	}
	for ( size_t i = 0; i < includes.size(); ++i )
		Material( includes[i] );
}

// Models, their companion files, their materials and their include models (studiohdr_t: textures at 204/208,
// cdtextures at 212/216, include models at 336/340; a 64-byte mstudiotexture_t names itself relative to its start).
// Each round reads the round's MDLs in parallel, sorted by place on disk.
void CPrefetch::Models( std::vector<std::string> names )
{
	for ( int nRound = 0; nRound < 4 && !names.empty() && !Stale(); ++nRound )
	{
		// (file, is a .phy): the round's MDLs and their .phy files, read together
		std::vector<std::pair<Located_t, bool> > items;
		for ( size_t i = 0; i < names.size(); ++i )
		{
			std::string name = Lower( names[i] );
			if ( name.compare( 0, 7, "models/" ) != 0 )
				name = "models/" + name;	// .phy break sections name models relative to models/
			if ( !EndsWith( name, ".mdl" ) )
				name += ".mdl";
			Located_t loc;
			if ( !m_DoneModels.insert( name ).second || !Locate( name, loc ) )
				continue;
			Want( loc );
			const std::string base = name.substr( 0, name.size() - 4 );
			static const char *s_Companions[] = { ".vvd", ".dx90.vtx", ".phy", ".ani" };
			for ( size_t k = 0; k < ARRAYSIZE( s_Companions ); ++k )
			{
				Located_t c;
				if ( Locate( base + s_Companions[k], c ) )
				{
					Want( c );
					if ( k == 2 && c.m_nSize <= ( 4 << 20 ) )
						items.push_back( std::make_pair( c, true ) );
				}
			}
			if ( loc.m_nSize > ( 4 << 20 ) )
				loc.m_nSize = 4 << 20;
			items.push_back( std::make_pair( loc, false ) );
		}
		// The round's lines (each MDL sits next to its companions, all wanted anyway) in long sorted reads, then the
		// MDL and PHY bytes from the file cache: hundreds of scattered small reads would each cost a seek.
		ReadWanted();
		if ( Stale() )
			return;
		std::vector<std::string> data( items.size() );
		for ( size_t i = 0; i < items.size(); ++i )
			ReadBytes( items[i].first, data[i] );
		names.clear();
		for ( size_t i = 0; i < data.size(); ++i )
		{
			const std::string &d = data[i];
			if ( items[i].second )
			{
				// break { "model" "props_c17/oildrumchunk01a" ... } and break { "ragdoll" "....mdl" ... }
				const std::string text = Lower( d );
				size_t at = 0;
				while ( ( at = text.find( "break", at ) ) != std::string::npos )
				{
					const size_t b = text.find( '{', at ), e = b == std::string::npos ? b : text.find( '}', b );
					if ( e == std::string::npos )
						break;
					std::vector<std::string> quoted;
					for ( size_t q = text.find( '"', b ); q != std::string::npos && q < e; )
					{
						const size_t qe = text.find( '"', q + 1 );
						if ( qe == std::string::npos || qe > e )
							break;
						quoted.push_back( text.substr( q + 1, qe - q - 1 ) );
						q = text.find( '"', qe + 1 );
					}
					for ( size_t k = 0; k + 1 < quoted.size(); ++k )
						if ( quoted[k] == "model" || quoted[k] == "ragdoll" )
							names.push_back( quoted[k + 1] );
					at = e;
				}
				continue;
			}
			if ( d.size() < 344 || memcmp( d.data(), "IDST", 4 ) )
				continue;
			const int nTex = I32( d, 204 ), nTexAt = I32( d, 208 ), nCd = I32( d, 212 ), nCdAt = I32( d, 216 );
			const int nInc = I32( d, 336 ), nIncAt = I32( d, 340 );
			std::vector<std::string> cds;
			for ( int k = 0; k < nCd && k < 64 && nCdAt > 0; ++k )
			{
				std::string cd = Lower( Str( d, I32( d, nCdAt + 4 * k ) ) );
				if ( !cd.empty() && cd[cd.size() - 1] != '/' )
					cd += '/';
				cds.push_back( cd );
			}
			for ( int k = 0; k < nTex && k < 1024 && nTexAt > 0; ++k )
			{
				const int64 at = nTexAt + 64 * (int64)k;
				const std::string tex = Lower( Str( d, at + I32( d, at ) ) );
				if ( tex.empty() )
					continue;
				for ( size_t c = 0; c < cds.size(); ++c )
				{
					Located_t vmt;
					if ( Locate( "materials/" + cds[c] + tex + ".vmt", vmt ) )
					{
						Material( cds[c] + tex );
						break;
					}
				}
			}
			for ( int k = 0; k < nInc && k < 64 && nIncAt > 0; ++k )
			{
				const int64 at = nIncAt + 8 * (int64)k;
				names.push_back( Str( d, at + I32( d, at + 4 ) ) );
			}
		}
	}
}

void CPrefetch::ParseBSP( const Located_t &bsp )
{
	std::string h;
	if ( !ReadBytes( bsp, h, 8 + 16 * 64 + 4 ) || h.size() < 8 + 16 * 64 || memcmp( h.data(), "VBSP", 4 ) )
		return;
	struct Lump_t { int64 ofs, len; bool packed; };
	Lump_t lumps[64];
	for ( int i = 0; i < 64; ++i )
	{
		lumps[i].ofs = (uint32)I32( h, 8 + 16 * i );
		lumps[i].len = (uint32)I32( h, 8 + 16 * i + 4 );
		lumps[i].packed = I32( h, 8 + 16 * i + 12 ) != 0;	// LZMA: the fourCC field holds the expanded size
	}
	Located_t at = bsp;
	// A lump's bytes, expanded if it is stored compressed.
	auto readLump = [&]( int i, std::string &out ) -> bool
	{
		Located_t l = bsp;
		l.m_nOffset = bsp.m_nOffset + lumps[i].ofs;
		l.m_nSize = lumps[i].len;
		return ReadBytes( l, out ) && ( !lumps[i].packed || Expand( out ) );
	};
	// LUMP_PAKFILE (40): the map's own files, a zip; first, so the world's materials find their cubemap patches
	if ( !lumps[40].packed && lumps[40].len > 22 )
	{
		at.m_nOffset = bsp.m_nOffset + lumps[40].ofs;
		at.m_nSize = lumps[40].len;
		ParsePak( at );
	}
	// LUMP_TEXDATA_STRING_DATA (43) and _TABLE (44): the world's materials
	std::string data, table;
	if ( lumps[43].len > 0 && lumps[44].len > 0 && readLump( 43, data ) && readLump( 44, table ) )
	{
		for ( size_t i = 0; i + 4 <= table.size(); i += 4 )
			m_Materials.push_back( Str( data, I32( table, (int64)i ) ) );
	}
	// LUMP_GAME_LUMP (35): the static prop dictionary ('sprp'); a game lump's offset counts from the BSP's start
	if ( !lumps[35].packed && lumps[35].len >= 4 )
	{
		std::string gl;
		at.m_nOffset = bsp.m_nOffset + lumps[35].ofs;
		at.m_nSize = lumps[35].len;
		if ( ReadBytes( at, gl ) )
		{
			const int n = I32( gl, 0 );
			for ( int i = 0; i < n && i < 64; ++i )
			{
				const int64 e = 4 + 16 * (int64)i;
				if ( e + 16 > (int64)gl.size() || memcmp( gl.data() + e, "prps", 4 ) )
					continue;	// not the static props
				// GAMELUMPFLAG_COMPRESSED: filelen is the expanded size; the stored one runs to the next entry's
				// offset (the compressor adds a terminal entry).
				const bool bCompressed = ( I32( gl, e + 4 ) & 1 ) != 0;
				if ( bCompressed && e + 32 > (int64)gl.size() )
					continue;
				Located_t sp = bsp;
				sp.m_nOffset = bsp.m_nOffset + (uint32)I32( gl, e + 8 );
				sp.m_nSize = bCompressed ? (int64)(uint32)I32( gl, e + 24 ) - (uint32)I32( gl, e + 8 ) : (uint32)I32( gl, e + 12 );
				std::string dict;
				if ( sp.m_nSize <= 0 || !ReadBytes( sp, dict, bCompressed ? -1 : 4 + 128 * 4096 ) || ( bCompressed && !Expand( dict ) ) )
					continue;
				const int nNames = I32( dict, 0 );
				for ( int k = 0; k < nNames && 4 + 128 * ( k + 1 ) <= (int)dict.size(); ++k )
					m_Models.push_back( Str( dict, 4 + 128 * k ) );
			}
		}
	}
	// LUMP_ENTITIES (0): every quoted value naming a model, a material or a sprite
	if ( lumps[0].len > 0 )
	{
		std::string ents;
		if ( readLump( 0, ents ) )
		{
			size_t i = 0;
			std::string prev;
			while ( ( i = ents.find( '"', i ) ) != std::string::npos )
			{
				size_t e = ents.find( '"', i + 1 );
				if ( e == std::string::npos )
					break;
				std::string v = Lower( ents.substr( i + 1, e - i - 1 ) );
				i = e + 1;
				if ( EndsWith( v, ".mdl" ) )
					m_Models.push_back( v );
				else if ( EndsWith( v, ".vmt" ) || EndsWith( v, ".spr" ) )
					m_Materials.push_back( v.substr( 0, v.size() - 4 ) );
				else if ( prev == "texture" && !v.empty() )
					m_Materials.push_back( v );	// infodecal, info_overlay ("material" names a .vmt-less path too)
				else if ( prev == "material" && !v.empty() )
					m_Materials.push_back( v );
				else if ( prev == "skyname" && !v.empty() )
				{
					// the sky box's six faces, LDR and HDR
					static const char *s_Sides[] = { "rt", "bk", "lf", "ft", "up", "dn" };
					for ( size_t k = 0; k < ARRAYSIZE( s_Sides ); ++k )
					{
						m_Materials.push_back( "skybox/" + v + s_Sides[k] );
						m_Materials.push_back( "skybox/" + v + "_hdr" + s_Sides[k] );
					}
				}
				prev = v;
			}
		}
	}
}

// The pakfile zip's central directory: every stored VMT's data, as a place in the BSP's archive.
void CPrefetch::ParsePak( const Located_t &pak )
{
	std::string tail;
	Located_t t = pak;
	const int64 nTail = std::min( pak.m_nSize, (int64)( 22 + 65535 ) );
	t.m_nOffset = pak.m_nOffset + pak.m_nSize - nTail;
	t.m_nSize = nTail;
	if ( !ReadBytes( t, tail ) )
		return;
	size_t eocd = std::string::npos;
	for ( size_t i = tail.size() - 22 + 1; i-- > 0; )
	{
		if ( !memcmp( tail.data() + i, "PK\x05\x06", 4 ) )
		{
			eocd = i;
			break;
		}
	}
	if ( eocd == std::string::npos )
		return;
	const int64 nCdSize = (uint32)I32( tail, eocd + 12 ), nCdOfs = (uint32)I32( tail, eocd + 16 );
	if ( nCdSize <= 0 || nCdSize > ( 64 << 20 ) || nCdOfs + nCdSize > pak.m_nSize )
		return;
	std::string cd;
	t.m_nOffset = pak.m_nOffset + nCdOfs;
	t.m_nSize = nCdSize;
	if ( !ReadBytes( t, cd ) )
		return;
	struct PakVMT_t { std::string m_Name; int64 m_nHeader, m_nSize; };
	std::vector<PakVMT_t> vmts;
	for ( size_t i = 0; i + 46 <= cd.size() && !memcmp( cd.data() + i, "PK\x01\x02", 4 ); )
	{
		uint16 nMethod, nName, nExtra, nComment;
		memcpy( &nMethod, cd.data() + i + 10, 2 );
		memcpy( &nName, cd.data() + i + 28, 2 );
		memcpy( &nExtra, cd.data() + i + 30, 2 );
		memcpy( &nComment, cd.data() + i + 32, 2 );
		if ( i + 46 + nName > cd.size() )
			break;
		const std::string name = Lower( cd.substr( i + 46, nName ) );
		if ( nMethod == 0 && EndsWith( name, ".vmt" ) )
		{
			PakVMT_t v = { name, (int64)(uint32)I32( cd, i + 42 ), (int64)(uint32)I32( cd, i + 20 ) };
			vmts.push_back( v );
		}
		i += 46 + nName + nExtra + nComment;
	}
	// each local header (30 bytes, then its own name and extra lengths) precedes the data; the BSP's lines are in
	// the file cache by now (step 1 of Run), so these small reads are memory copies
	for ( size_t i = 0; i < vmts.size(); ++i )
	{
		std::string lh;
		t.m_nOffset = pak.m_nOffset + vmts[i].m_nHeader;
		t.m_nSize = 30;
		if ( vmts[i].m_nHeader + 30 > pak.m_nSize || !ReadBytes( t, lh ) || memcmp( lh.data(), "PK\x03\x04", 4 ) )
			continue;
		uint16 nName, nExtra;
		memcpy( &nName, lh.data() + 26, 2 );
		memcpy( &nExtra, lh.data() + 28, 2 );
		Located_t data = pak;
		data.m_nOffset = t.m_nOffset + 30 + nName + nExtra;
		data.m_nSize = vmts[i].m_nSize;	// stored: the compressed size is the size
		if ( data.m_nSize > 0 && data.m_nOffset + data.m_nSize <= pak.m_nOffset + pak.m_nSize )
			m_PakVMTs[vmts[i].m_Name] = data;
	}
}

void *CPrefetch::PoolThread( void *p )
{
	Pool_t &pool = *(Pool_t *)p;
	CPrefetch *pThis = pool.m_pThis;
	std::vector<char> buf( pool.m_nKind == 0 ? (size_t)k_nMaxRun : 0 );
	for ( ;; )
	{
		pthread_mutex_lock( &pool.m_Mutex );
		if ( pool.m_nNext >= pool.m_nCount || pThis->Stale() )
		{
			pthread_mutex_unlock( &pool.m_Mutex );
			break;
		}
		const size_t i = pool.m_nNext++;
		pthread_mutex_unlock( &pool.m_Mutex );
		const double flStart = Plat_FloatTime();
		int64 nDone = 0;
		int nArchive;
		int64 nOffset;
		if ( pool.m_nKind == 0 )
		{
			const Run_t &r = ( *pool.m_pRuns )[i];
			nArchive = r.m_nArchive;
			nOffset = r.m_nOffset;
			const int fd = pThis->m_Fds[r.m_nArchive];	// opened by RunPool
			while ( fd >= 0 && nDone < r.m_nSize )
			{
				ssize_t n = pread( fd, &buf[0], (size_t)( r.m_nSize - nDone ), r.m_nOffset + nDone );
				if ( n <= 0 )
					break;
				nDone += n;
			}
		}
		else
		{
			const Located_t &loc = ( *pool.m_pLocs )[i];
			nArchive = loc.m_nArchive;
			nOffset = loc.m_nOffset;
			std::string &out = ( *pool.m_pData )[i];
			const int fd = pThis->m_Fds[loc.m_nArchive];
			out.resize( (size_t)loc.m_nSize );
			while ( fd >= 0 && nDone < loc.m_nSize )
			{
				ssize_t n = pread( fd, &out[(size_t)nDone], (size_t)( loc.m_nSize - nDone ), loc.m_nOffset + nDone );
				if ( n <= 0 )
					break;
				nDone += n;
			}
			out.resize( (size_t)nDone );
		}
		if ( VPKTraceOn_OSX() )
			VPKTrace_OSX( 'P', "%s\t%lld\t%lld\t%.3f", pThis->m_Archives[nArchive].c_str(), (long long)nOffset,
				(long long)nDone, ( Plat_FloatTime() - flStart ) * 1000.0 );
		pthread_mutex_lock( &pool.m_Mutex );
		pool.m_nBytes += nDone;
		pool.m_nReads++;
		pthread_mutex_unlock( &pool.m_Mutex );
	}
	return NULL;
}

void CPrefetch::RunPool( Pool_t &pool, int nThreads )
{
	// open every archive first, so the threads only read m_Fds
	for ( size_t i = 0; i < pool.m_nCount; ++i )
		Fd( pool.m_nKind == 0 ? ( *pool.m_pRuns )[i].m_nArchive : ( *pool.m_pLocs )[i].m_nArchive );
	pool.m_nNext = 0;
	pool.m_nBytes = 0;
	pool.m_nReads = 0;
	pthread_mutex_init( &pool.m_Mutex, NULL );
	std::vector<pthread_t> threads;
	for ( int i = 1; i < nThreads && (size_t)i < pool.m_nCount; ++i )
	{
		pthread_t t;
		if ( pthread_create( &t, NULL, PoolThread, &pool ) == 0 )
			threads.push_back( t );
	}
	PoolThread( &pool );
	for ( size_t i = 0; i < threads.size(); ++i )
		pthread_join( threads[i], NULL );
	pthread_mutex_destroy( &pool.m_Mutex );
}

// The lines of r that are not in the file cache, as runs of at most k_nMaxRun.
void NonResident( int fd, const Run_t &r, std::vector<Run_t> &out )
{
	void *p = mmap( NULL, (size_t)r.m_nSize, PROT_READ, MAP_SHARED, fd, r.m_nOffset );
	if ( p == MAP_FAILED )
	{
		for ( int64 o = 0; o < r.m_nSize; o += k_nMaxRun )
		{
			Run_t piece = { r.m_nArchive, r.m_nOffset + o, std::min( k_nMaxRun, r.m_nSize - o ) };
			out.push_back( piece );
		}
		return;
	}
	const size_t nPage = (size_t)getpagesize();
	std::vector<char> vec( ( (size_t)r.m_nSize + nPage - 1 ) / nPage );
	const bool bOk = mincore( p, (size_t)r.m_nSize, &vec[0] ) == 0;
	munmap( p, (size_t)r.m_nSize );
	const size_t nPagesPerLine = (size_t)k_nLine / nPage;
	Run_t cur = r;
	cur.m_nSize = 0;
	for ( int64 l = 0; l * k_nLine < r.m_nSize; ++l )
	{
		bool bResident = bOk;
		for ( size_t k = 0; bResident && k < nPagesPerLine && l * nPagesPerLine + k < vec.size(); ++k )
			bResident = ( vec[l * nPagesPerLine + k] & MINCORE_INCORE ) != 0;
		if ( bResident )
			continue;
		const int64 off = r.m_nOffset + l * k_nLine;
		if ( cur.m_nSize && cur.m_nOffset + cur.m_nSize == off && cur.m_nSize < k_nMaxRun )
		{
			cur.m_nSize += k_nLine;
			continue;
		}
		if ( cur.m_nSize )
			out.push_back( cur );
		cur.m_nOffset = off;
		cur.m_nSize = k_nLine;
	}
	if ( cur.m_nSize )
		out.push_back( cur );
}

int64 PrefetchBudget()
{
	int64 nMem = 0;
	size_t len = sizeof( nMem );
	if ( sysctlbyname( "hw.memsize", &nMem, &len, NULL, 0 ) != 0 || nMem <= 0 )
		nMem = (int64)8 << 30;
	return std::min( (int64)2 << 30, nMem / 8 );
}

// The wanted lines not handled yet: merged into runs, without the resident lines, within the budget, read sorted.
void CPrefetch::ReadWanted()
{
	std::sort( m_Wanted.begin(), m_Wanted.end() );
	std::vector<Run_t> runs;
	for ( size_t i = 0; i < m_Wanted.size(); ++i )
	{
		const Run_t &r = m_Wanted[i];
		for ( int64 o = r.m_nOffset; o < r.m_nOffset + r.m_nSize; o += k_nLine )
		{
			if ( !m_DoneLines.insert( std::make_pair( r.m_nArchive, o / k_nLine ) ).second )
				continue;
			m_nWantedBytes += k_nLine;
			if ( !runs.empty() && runs.back().m_nArchive == r.m_nArchive && runs.back().m_nOffset + runs.back().m_nSize == o &&
				runs.back().m_nSize < k_nMaxRun )
				runs.back().m_nSize += k_nLine;
			else
			{
				Run_t n = { r.m_nArchive, o, k_nLine };
				runs.push_back( n );
			}
		}
	}
	m_Wanted.clear();
	std::vector<Run_t> todo;
	for ( size_t i = 0; i < runs.size(); ++i )
	{
		const int fd = Fd( runs[i].m_nArchive );
		if ( fd >= 0 )
			NonResident( fd, runs[i], todo );
	}
	size_t nKeep = 0;
	while ( nKeep < todo.size() && m_nReadBytes + todo[nKeep].m_nSize <= m_nBudget )
		m_nReadBytes += todo[nKeep++].m_nSize;
	todo.resize( nKeep );
	if ( todo.empty() )
		return;
	Pool_t pool;
	pool.m_pThis = this;
	pool.m_nKind = 0;
	pool.m_pRuns = &todo;
	pool.m_pLocs = NULL;
	pool.m_pData = NULL;
	pool.m_nCount = todo.size();
	RunPool( pool, m_nThreads );
	m_nReads += pool.m_nReads;
}

void CPrefetch::Run( const std::string &bspArchive, int64 nOffset, int64 nSize )
{
	const double flStart = Plat_FloatTime();
	const char *pThreads = getenv( "BMS_PREFETCH_THREADS" );
	if ( pThreads && atoi( pThreads ) > 0 )
		m_nThreads = std::min( 16, atoi( pThreads ) );
	m_nBudget = PrefetchBudget();
	Located_t bsp = { ArchiveIndex( bspArchive.c_str() ), nOffset, nSize };

	// In the order the load needs them: 1. the BSP, which the load reads first.
	Want( bsp );
	ReadWanted();
	m_nBspBytes = m_nReadBytes;
	const double flBsp = Plat_FloatTime();
	if ( Stale() )
		return;

	// 2. The materials the map names (the world's first) and their textures.
	ParseBSP( bsp );
	for ( size_t i = 0; i < m_Materials.size() && !Stale(); ++i )
		Material( m_Materials[i] );
	ReadWanted();
	const double flMaterials = Plat_FloatTime();

	// 3. The models, round by round (static props, entities, then their include and gib models), with their
	//    materials; 4. whatever is left.
	if ( !Stale() )
		Models( m_Models );
	if ( !Stale() )
		ReadWanted();
	const double flEnd = Plat_FloatTime();

	char szLine[512];
	V_snprintf( szLine, sizeof( szLine ), "[prefetch] %s%s: %d materials, %d models, %d files, %.0f MB of lines in %d archives; "
		"read %.0f MB not cached (BSP %.0f MB) in %d reads by %d threads; BSP %.1f s, materials %.1f s, models and rest %.1f s\n",
		m_Map.c_str(), Stale() ? " (stopped: another map)" : "", (int)m_DoneMaterials.size(), (int)m_DoneModels.size(),
		m_nFiles, m_nWantedBytes / 1e6, (int)m_Archives.size(), m_nReadBytes / 1e6, m_nBspBytes / 1e6,
		m_nReads, m_nThreads, flBsp - flStart, flMaterials - flBsp, flEnd - flMaterials );
	Msg( "%s", szLine );
	if ( VPKTraceOn_OSX() )
		VPKTrace_OSX( 'Q', "%s", szLine );
}

struct PrefetchJob_t
{
	std::string m_Map;
	int m_nGeneration;
	std::string m_Archive;
	int64 m_nOffset, m_nSize;
};

void *PrefetchThread( void *p )
{
	PrefetchJob_t *pJob = (PrefetchJob_t *)p;
	pthread_setname_np( "VPK prefetch" );
	t_bPrefetchThread = true;
	{
		CPrefetch prefetch( pJob->m_Map, pJob->m_nGeneration );
		prefetch.Run( pJob->m_Archive, pJob->m_nOffset, pJob->m_nSize );
	}
	delete pJob;
	return NULL;
}

} // namespace

// CPackedStore::OpenFile, for every file found in a VPK.
void VPKPrefetchOnOpen_OSX( CPackedStore *pStore, const char *pFileName, int nArchive, int nOffset, int nSize )
{
	static const bool s_bOff = getenv( "BMS_PREFETCH" ) && !strcmp( getenv( "BMS_PREFETCH" ), "0" );
	if ( t_bPrefetchThread )
		return;	// (every store registered itself in its constructor: no lock here on the engine's opens)
	if ( VPKTraceOn_OSX() )
		VPKTrace_OSX( 'V', "%s\t%s\t%d\t%d\t%d", pStore->BaseName(), pFileName, nArchive, nOffset, nSize );
	if ( s_bOff || nArchive == VPKFILENUMBER_EMBEDDED_IN_DIR_FILE )
		return;
	const std::string name = Lower( pFileName );
	if ( name.compare( 0, 5, "maps/" ) != 0 || !EndsWith( name, ".bsp" ) || name.find( '/', 5 ) != std::string::npos )
		return;
	// A load opens its BSP several times: one prefetch per map, until another map's BSP is opened or a minute passes.
	static pthread_mutex_t s_Mutex = PTHREAD_MUTEX_INITIALIZER;
	static std::string *s_pLastMap = new std::string;
	static double s_flLast;
	pthread_mutex_lock( &s_Mutex );
	const double flNow = Plat_FloatTime();
	const bool bRepeat = *s_pLastMap == name && flNow - s_flLast < 60.0;
	if ( !bRepeat )
	{
		*s_pLastMap = name;
		s_flLast = flNow;
	}
	pthread_mutex_unlock( &s_Mutex );
	if ( bRepeat )
		return;
	char szArchive[MAX_PATH];
	pStore->GetDataFileName( szArchive, sizeof( szArchive ), nArchive );
	PrefetchJob_t *pJob = new PrefetchJob_t;
	pJob->m_Map = name.substr( 5, name.size() - 9 );
	pJob->m_nGeneration = __sync_add_and_fetch( &s_nGeneration, 1 );
	pJob->m_Archive = szArchive;
	pJob->m_nOffset = (int64)(uint32)nOffset;
	pJob->m_nSize = (int64)(uint32)nSize;
	pthread_attr_t attr;
	pthread_attr_init( &attr );
	pthread_attr_setdetachstate( &attr, PTHREAD_CREATE_DETACHED );
	pthread_t t;
	if ( pthread_create( &t, &attr, PrefetchThread, pJob ) != 0 )
		delete pJob;
	pthread_attr_destroy( &attr );
}
