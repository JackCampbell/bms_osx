// Verifies the signature sections of retail VPK directory files with the
// CCrypto object and Crypto++ library of a Darwin build.
//
//   vpksig_test <name_dir.vpk> ...
//
// A file passes when its signature verifies and the same check fails after one
// signed byte has been changed.  Exit status is the number of failures.

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vector>

typedef unsigned char uint8;
typedef unsigned int uint32;

class CCrypto
{
public:
	static bool RSAVerifySignatureSHA256( const uint8 *pubData, const uint32 cubData,
		const uint8 *pubSignature, const uint32 cubSignature,
		const uint8 *pubPublicKey, const uint32 cubPublicKey );
};

int main( int argc, char **argv )
{
	int failures = 0, checked = 0;
	for ( int i = 1; i < argc; ++i )
	{
		FILE *f = fopen( argv[i], "rb" );
		if ( !f ) { printf( "FAIL %s: cannot open\n", argv[i] ); ++failures; continue; }
		fseek( f, 0, SEEK_END );
		std::vector<uint8> file( ftell( f ) );
		rewind( f );
		size_t got = fread( file.data(), 1, file.size(), f );
		fclose( f );

		uint32 h[7] = {};
		if ( got == file.size() && file.size() >= sizeof( h ) )
			memcpy( h, file.data(), sizeof( h ) );
		// marker, version, tree, embedded data, chunk hashes, self hashes, signature
		if ( h[0] != 0x55aa1234 || h[1] != 2 || !h[6] ) { printf( "SKIP %s: unsigned\n", argv[i] ); continue; }

		uint64_t signedSize = sizeof( h ) + (uint64_t)h[2] + h[3] + h[4] + h[5];
		uint32 keySize = 0, sigSize = 0;
		uint64_t at = signedSize;
		if ( at + 4 <= file.size() ) memcpy( &keySize, &file[at], 4 );
		const uint64_t keyAt = at + 4;
		at = keyAt + keySize;
		if ( at + 4 <= file.size() ) memcpy( &sigSize, &file[at], 4 );
		const uint64_t sigAt = at + 4;
		if ( !keySize || !sigSize || sigAt + sigSize > file.size() )
		{
			printf( "FAIL %s: malformed signature section\n", argv[i] );
			++failures;
			continue;
		}

		const bool good = CCrypto::RSAVerifySignatureSHA256( file.data(), (uint32)signedSize,
			&file[sigAt], sigSize, &file[keyAt], keySize );
		file[signedSize / 2] ^= 1;
		const bool tampered = CCrypto::RSAVerifySignatureSHA256( file.data(), (uint32)signedSize,
			&file[sigAt], sigSize, &file[keyAt], keySize );
		const bool pass = good && !tampered;
		printf( "%s %s: signed %llu bytes, key %u, signature %u, verifies %d, tampered verifies %d\n",
			pass ? "PASS" : "FAIL", argv[i], (unsigned long long)signedSize, keySize, sigSize, good, tampered );
		++checked;
		failures += !pass;
	}
	printf( "%d signed files checked, %d failures\n", checked, failures );
	return checked ? failures : 1;
}
