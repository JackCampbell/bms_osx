//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Lists of props that breakable crates spew (scripts/proplist.txt)
//
//=============================================================================//

#ifndef CRATESPEWMANAGER_H
#define CRATESPEWMANAGER_H
#ifdef _WIN32
#pragma once
#endif

#define MAX_CRATE_SPEW_PROPS	16						// further props in a section are ignored

struct SPropSpew
{
	char m_szName[MAX_PATH];
	int m_nNumProps;
	char m_szProps[MAX_CRATE_SPEW_PROPS][MAX_PATH];
};

class IBlackMesaCrateSpewManager
{
public:
	virtual ~IBlackMesaCrateSpewManager();

	virtual const SPropSpew *GetCrateSpew( const char *pszName ) const = 0;
};

extern IBlackMesaCrateSpewManager *s_pBlackMesaCrateSpewManager;

#endif // CRATESPEWMANAGER_H
