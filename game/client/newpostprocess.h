//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's screen-space post processing (god rays, xog fog).
//
//=============================================================================//

#ifndef NEWPOSTPROCESS_H
#define NEWPOSTPROCESS_H
#ifdef _WIN32
#pragma once
#endif

class C_NewXogGlobal;
class C_NewXogVolume;
struct newGodRaysDir_t;
struct newGodRaysPoint_t;
struct newGodRaysSpot_t;

class CNewPostProcess
{
public:
	void RemoveGodRaysDir( newGodRaysDir_t *pRays );
	void RemoveGodRaysPoint( newGodRaysPoint_t *pRays );
	void RemoveGodRaysSpot( newGodRaysSpot_t *pRays );

	void SetXogGlobal( C_NewXogGlobal *pXog );
	void SetXogSkyOnly( C_NewXogGlobal *pXog );
	void RemoveXogGlobal( C_NewXogGlobal *pXog );
	void RemoveXogSkyOnly( C_NewXogGlobal *pXog );
	void AddXogVolume( C_NewXogVolume *pXog );
	void RemoveXogVolume( C_NewXogVolume *pXog );
};

extern CNewPostProcess g_NewPostProcess;

#endif // NEWPOSTPROCESS_H
