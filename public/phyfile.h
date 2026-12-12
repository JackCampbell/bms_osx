//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef PHYFILE_H
#define PHYFILE_H
#pragma once

#include "datamap.h"

typedef struct phyheader_s
{
	DECLARE_STUDIO_BYTESWAP_DATADESC();
	int		size;
	int		id;
	int		solidCount;
#ifdef PLATFORM_64BITS
	int		checkSum;	// checksum of source .mdl file
#else
	long	checkSum;	// checksum of source .mdl file
#endif
} phyheader_t;

#endif // PHYFILE_H
