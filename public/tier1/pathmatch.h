//========= Copyright Valve Corporation, All rights reserved. ============//
#ifndef TIER1_PATHMATCH_H
#define TIER1_PATHMATCH_H

#ifdef OSX
#include <stddef.h>

// Resolve the actual spelling of a loose-file path when ENABLE_PATHMATCH is set,
// or when the volume is case-sensitive (pathconf _PC_CASE_SENSITIVE).
bool PathMatchDarwin( const char *pPath, char *pResolved, size_t nResolvedSize );
#endif

#endif
