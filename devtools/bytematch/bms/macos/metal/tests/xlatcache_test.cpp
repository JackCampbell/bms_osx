// xlatcache_test.cpp: tometal's translation cache file (tometal/mtlxlatcache.cpp) under several processes, CPU only.
//
//   clang++ -std=c++17 -O1 -I tometal tometal/mtlxlatcache.cpp devtools/bytematch/bms/macos/metal/tests/xlatcache_test.cpp -o xlatcache_test
//   ./xlatcache_test <empty scratch directory>
//
// Each check prints one line; the program exits non-zero at the first failure. The scenarios are the ones lane
// bms-metal-rv3 found (items 1 and 2): two builds sharing a cache directory, two cold games of one build, a write that
// fails part-way (a full disk), a game killed while writing, and many games appending at once.

#include "mtlxlatcache.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace MtlXlatCache;

#define CHECK( cond ) do { if ( !( cond ) ) { fprintf( stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond ); exit( 1 ); } } while ( 0 )

static void Build( uint8_t out[16], char c ) { memset( out, c, 16 ); }

static Record Rec( uint64_t key, uint32_t flags = 1 )
{
	Record r;
	memset( &r, 0, sizeof( r ) );
	r.key = key;
	r.check = key * 31 + 7;
	r.mslHash = key ^ 0xabcdef;
	r.flags = flags;
	r.highWater = (uint32_t)key;
	return r;
}

static std::string Msl( uint64_t key, size_t len = 200 )
{
	std::string s;
	char buf[32];
	snprintf( buf, sizeof( buf ), "// shader %llu\n", (unsigned long long)key );
	while ( s.size() < len )
		s += buf;
	s.resize( len );
	return s;
}

// What a game does: keep the records in memory, save the batch, keep it if the save failed.
struct Game
{
	File file;
	std::unordered_map<uint64_t, Entry> all;
	std::string batch;
	void Add( uint64_t key, size_t mslLen )
	{
		Entry &e = all[key];
		e.rec = Rec( key );
		e.msl = Msl( key, mslLen );
		AppendRecord( &batch, e.rec, e.msl );
	}
	bool Save()
	{
		std::unordered_map<uint64_t, Entry> theirs;
		bool rewrote;
		auto serializeAll = [this]( std::string *out )
		{
			for ( const auto &it : all )
				AppendRecord( out, it.second.rec, it.second.msl );
		};
		if ( !file.Save( batch, serializeAll, &theirs, &rewrote ) )
			return false;
		batch.clear();
		for ( auto &it : theirs )
			all.emplace( it.first, it.second );
		return true;
	}
};

static std::unordered_map<uint64_t, Entry> LoadAs( const std::string &dir, char build, bool *pTorn )
{
	uint8_t b[16];
	Build( b, build );
	File f;
	CHECK( f.Open( dir, b ) );
	std::unordered_map<uint64_t, Entry> out;
	CHECK( f.Load( &out, pTorn ) );
	return out;
}

static off_t FileSize( const std::string &path )
{
	struct stat st;
	return stat( path.c_str(), &st ) == 0 ? st.st_size : -1;
}

static void Wipe( const std::string &dir )
{
	std::string cmd = "rm -rf '" + dir + "'";
	CHECK( system( cmd.c_str() ) == 0 );
	mkdir( dir.c_str(), 0755 );
}

int main( int argc, char **argv )
{
	if ( argc != 2 )
	{
		fprintf( stderr, "usage: %s <scratch dir>\n", argv[0] );
		return 2;
	}
	const std::string root = argv[1];
	const std::string dir = root + "/mtlshadercache";
	uint8_t a[16], b[16];
	Build( a, 'A' );
	Build( b, 'B' );

	// 1. Two builds in one directory (the review's blocker): A validated its file, B starts and writes, A appends.
	//    Each build's reader must see only its own build's translations.
	{
		Wipe( dir );
		Game ga, gb;
		CHECK( ga.file.Open( dir, a ) && gb.file.Open( dir, b ) );
		bool torn;
		CHECK( ga.file.Load( &ga.all, &torn ) );
		ga.Add( 4, 64 );
		CHECK( ga.Save() );
		CHECK( gb.file.Load( &gb.all, &torn ) && gb.all.empty() );
		gb.Add( 4, 80 );		// the same key: B's rewriter produced different MSL for the same tokens
		CHECK( gb.Save() );
		ga.Add( 5, 64 );		// A appends after B wrote
		CHECK( ga.Save() );
		CHECK( ga.file.Path() != gb.file.Path() );
		auto seenB = LoadAs( dir, 'B', &torn );
		CHECK( !torn && seenB.size() == 1 && seenB[4].msl == Msl( 4, 80 ) );
		auto seenA = LoadAs( dir, 'A', &torn );
		CHECK( !torn && seenA.size() == 2 && seenA[4].msl == Msl( 4, 64 ) );
		printf( "ok: two builds share the directory; each reads only its own translations (A 2 records, B 1, key 4 differs)\n" );
	}

	// 2. Two cold games of one build: both found no file, both save. Neither's records are lost.
	{
		Wipe( dir );
		int go[2];
		CHECK( pipe( go ) == 0 );
		pid_t kids[2];
		for ( int k = 0; k < 2; k++ )
		{
			kids[k] = fork();
			if ( kids[k] == 0 )
			{
				Game g;
				bool torn;
				if ( !g.file.Open( dir, a ) || !g.file.Load( &g.all, &torn ) )
					_exit( 3 );
				for ( int i = 0; i < 100; i++ )
					g.Add( 1000 * ( k + 1 ) + i, 150 );
				char c;
				if ( read( go[0], &c, 1 ) != 1 )		// both are loaded before either saves
					_exit( 4 );
				_exit( g.Save() ? 0 : 5 );
			}
		}
		usleep( 200000 );
		CHECK( write( go[1], "xx", 2 ) == 2 );
		for ( pid_t k : kids )
		{
			int status;
			CHECK( waitpid( k, &status, 0 ) == k && WIFEXITED( status ) && WEXITSTATUS( status ) == 0 );
		}
		bool torn;
		auto seen = LoadAs( dir, 'A', &torn );
		CHECK( !torn && seen.size() == 200 );
		printf( "ok: two cold games of one build: %zu of 200 records kept (one wrote the file, the other appended)\n", seen.size() );
	}

	// 3. A write that fails part-way (a full disk), then more records: nothing is lost, nothing is misread.
	{
		Wipe( dir );
		Game g;
		bool torn;
		CHECK( g.file.Open( dir, a ) && g.file.Load( &g.all, &torn ) );
		g.Add( 1, 0 );
		g.Add( 2, 300 );
		CHECK( g.Save() );
		const off_t before = FileSize( g.file.Path() );
		g.Add( 3, 500 );
		g.file.m_testShortWrite = 100;		// stops inside record 3's MSL
		CHECK( !g.Save() );
		CHECK( FileSize( g.file.Path() ) == before );		// the partial record was cut off again
		CHECK( !g.batch.empty() );							// and the batch kept for the next save
		g.Add( 4, 50 );
		CHECK( g.Save() );
		auto seen = LoadAs( dir, 'A', &torn );
		CHECK( !torn && seen.size() == 4 && seen[3].msl == Msl( 3, 500 ) && seen[4].msl == Msl( 4, 50 ) );
		// The same on the first write of a new file.
		Wipe( dir );
		Game h;
		CHECK( h.file.Open( dir, a ) && h.file.Load( &h.all, &torn ) );
		h.Add( 7, 400 );
		h.file.m_testShortWrite = 30;
		CHECK( !h.Save() && FileSize( h.file.Path() ) == -1 );
		CHECK( h.Save() );
		seen = LoadAs( dir, 'A', &torn );
		CHECK( !torn && seen.size() == 1 && seen[7].msl == Msl( 7, 400 ) );
		printf( "ok: a failed append leaves the file as it was and the batch is written by the next save (4 of 4); a failed first write too (1 of 1)\n" );
	}

	// 4. A game killed in the middle of an append left part of a record; another game then appends.
	{
		Wipe( dir );
		Game g;
		bool torn;
		CHECK( g.file.Open( dir, a ) && g.file.Load( &g.all, &torn ) );
		g.Add( 1, 100 );
		g.Add( 2, 100 );
		CHECK( g.Save() );
		std::string partial;
		AppendRecord( &partial, Rec( 3 ), Msl( 3, 400 ) );
		partial.resize( partial.size() - 37 );
		FILE *f = fopen( g.file.Path().c_str(), "ab" );
		CHECK( f && fwrite( partial.data(), 1, partial.size(), f ) == partial.size() && fclose( f ) == 0 );
		auto seen = LoadAs( dir, 'A', &torn );
		CHECK( torn && seen.size() == 2 );
		Game other;
		CHECK( other.file.Open( dir, a ) && other.file.Load( &other.all, &torn ) && torn );
		other.Add( 9, 120 );
		CHECK( other.Save() );
		seen = LoadAs( dir, 'A', &torn );
		CHECK( !torn && seen.size() == 3 && seen.count( 9 ) && !seen.count( 3 ) );
		// One flipped byte inside a record's MSL: the reader stops before it.
		f = fopen( g.file.Path().c_str(), "r+b" );
		CHECK( f && fseek( f, sizeof( Header ) + sizeof( Record ) + 10, SEEK_SET ) == 0 && fputc( 'Z', f ) != EOF && fclose( f ) == 0 );
		seen = LoadAs( dir, 'A', &torn );
		CHECK( torn && seen.empty() );
		printf( "ok: a torn tail is not read and the next writer cuts it off (3 records after); a damaged record stops the reader\n" );
	}

	// 5. Six games appending at once, 150 saves each.
	{
		Wipe( dir );
		const int kGames = 6, kSaves = 150;
		pid_t kids[kGames];
		for ( int k = 0; k < kGames; k++ )
		{
			kids[k] = fork();
			if ( kids[k] == 0 )
			{
				Game g;
				bool torn;
				if ( !g.file.Open( dir, a ) || !g.file.Load( &g.all, &torn ) )
					_exit( 3 );
				for ( int i = 0; i < kSaves; i++ )
				{
					g.Add( (uint64_t)k * 100000 + i, (size_t)( 20 + ( i * 37 ) % 900 ) );
					if ( !g.Save() )
						_exit( 4 );
				}
				_exit( 0 );
			}
		}
		for ( pid_t k : kids )
		{
			int status;
			CHECK( waitpid( k, &status, 0 ) == k && WIFEXITED( status ) && WEXITSTATUS( status ) == 0 );
		}
		bool torn;
		auto seen = LoadAs( dir, 'A', &torn );
		CHECK( !torn && seen.size() == (size_t)( kGames * kSaves ) );
		printf( "ok: %d games x %d saves at once: %zu of %d records, no torn record\n", kGames, kSaves, seen.size(), kGames * kSaves );
	}

	// 6. Old files: another build's file not written for 30 days and the old single-file cache go; a recent one stays.
	{
		Wipe( dir );
		Game gb;
		bool torn;
		CHECK( gb.file.Open( dir, b ) && gb.file.Load( &gb.all, &torn ) );
		gb.Add( 1, 10 );
		CHECK( gb.Save() );
		uint8_t c[16];
		Build( c, 'C' );
		Game gc;
		CHECK( gc.file.Open( dir, c ) && gc.file.Load( &gc.all, &torn ) );
		gc.Add( 1, 10 );
		CHECK( gc.Save() );
		const std::string legacy = root + "/mtlshadercache.bin";
		FILE *f = fopen( legacy.c_str(), "wb" );
		CHECK( f && fclose( f ) == 0 );
		struct timeval old[2];
		old[0].tv_sec = old[1].tv_sec = time( nullptr ) - 30 * 86400;
		old[0].tv_usec = old[1].tv_usec = 0;
		CHECK( utimes( gb.file.Path().c_str(), old ) == 0 && utimes( legacy.c_str(), old ) == 0 );
		File fa;
		CHECK( fa.Open( dir, a, 14, legacy ) );
		CHECK( FileSize( gb.file.Path() ) == -1 && FileSize( legacy ) == -1 && FileSize( gc.file.Path() ) > 0 );
		printf( "ok: another build's file unused for 30 days and the old single-file cache are removed; a recent one stays\n" );
	}

	Wipe( dir );
	rmdir( dir.c_str() );
	return 0;
}
