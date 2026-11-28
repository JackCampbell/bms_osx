// Host build of tometal's GLSL -> MSL rewriter (tometal/glsltomsl.cpp), for the shipped shader libraries.
//
//   glsltomsl_cli <out-dir> < list        each input line: <path to a .glsl file> <vs|ps> [name and label...]
//   (out-dir "-": translate and print the hashes only)
//
// Writes <out-dir>/<msl hash>_<vs|ps>.metal: a comment line with the name and label, then the MSL, exactly
// as tometal's MtlCreateShader produces it at runtime (same source, same FNV-1a 64 hash of the text), which is
// what build_metallib.py expects. Prints one line per input: <glsl hash> <msl hash> <vs|ps>, or
// "FAIL <path> <error>" (exit status 1 if any failed).
#include "../../../../../tometal/glsltomsl.h"

#include <stdint.h>
#include <stdio.h>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

static uint64_t Fnv1a64( const std::string &s )
{
	uint64_t h = 1469598103934665603ull;
	for ( unsigned char c : s )
		h = ( h ^ c ) * 1099511628211ull;
	return h;
}

int main( int argc, char **argv )
{
	if ( argc != 2 )
	{
		fprintf( stderr, "usage: %s <out-dir> < list\n", argv[0] );
		return 2;
	}
	const std::string out = argv[1];
	std::string line;
	int failed = 0;
	while ( std::getline( std::cin, line ) )
	{
		std::istringstream fields( line );
		std::string path, stage, rest;
		if ( !( fields >> path >> stage ) )
			continue;
		std::getline( fields, rest );
		if ( !rest.empty() && rest[0] == ' ' )
			rest.erase( 0, 1 );
		std::ifstream in( path, std::ios::binary );
		std::stringstream buf;
		buf << in.rdbuf();
		const std::string glsl = buf.str();
		std::string msl, error;
		MSLShaderInfo info;
		if ( !in || !GLSLToMSL( glsl, stage == "vs", &msl, &error, &info ) )
		{
			printf( "FAIL %s %s\n", path.c_str(), error.c_str() );
			failed++;
			continue;
		}
		if ( out != "-" )
		{
			char name[64];
			snprintf( name, sizeof( name ), "%016llx_%s.metal", (unsigned long long)Fnv1a64( msl ), stage.c_str() );
			std::ofstream f( out + "/" + name, std::ios::binary );
			f << "// " << rest << "\n" << msl;
		}
		printf( "%016llx %016llx %s\n", (unsigned long long)Fnv1a64( glsl ), (unsigned long long)Fnv1a64( msl ), stage.c_str() );
	}
	return failed ? 1 : 0;
}
