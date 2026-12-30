//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Shell casing effects loaded from scripts/animevents/<weapon classname>.txt
//
//=============================================================================//

#ifndef TE_BRASSEJECTMANAGER_H
#define TE_BRASSEJECTMANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "tier1/utlhashtable.h"
#include "tier1/utlstring.h"

struct BrassEjectData_t
{
	int		casing_count;
	float	forward_speed_min;
	float	forward_speed_max;
	float	right_speed_min;
	float	right_speed_max;
	float	up_speed_min;
	float	up_speed_max;
	float	lifetime;
	int		skin;										// read from the file, but never used
	float	gravity;									// read from the file, but never used
	char	fps_eject_model[128];
};

typedef CUtlHashtable< CUtlString, BrassEjectData_t > BrassEjectEffectMap_t;

class CTE_BrassEjectManager : public CAutoGameSystem
{
public:
	CTE_BrassEjectManager();

	virtual const char *Name();
	virtual bool Init();
	virtual void Shutdown();

	BrassEjectData_t *GetEjectData( const char *pszWeapon, const char *pszEffect );
	bool ParseEjectFile( const char *pszWeapon, const char *pszFile );
	bool LoadEjectFiles();
	bool ReloadEjectFiles();

private:
	CUtlHashtable< CUtlString, BrassEjectEffectMap_t * > m_WeaponEjects;
};

CTE_BrassEjectManager *BrassEjectManager();

#endif // TE_BRASSEJECTMANAGER_H
