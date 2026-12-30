//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Claw light settings and love bands proxy shared by npc_xort and
//			npc_xortEB (c_npc_xortEB.cpp).
//
//=============================================================================//

#ifndef C_NPC_XORT_H
#define C_NPC_XORT_H
#ifdef _WIN32
#pragma once
#endif

#include "functionproxy.h"

extern ConVar cl_xort_light_on;
extern ConVar cl_xort_light_col_R;
extern ConVar cl_xort_light_col_G;
extern ConVar cl_xort_light_col_B;
extern ConVar cl_xort_light_intensity;
extern ConVar cl_xort_light_range;
extern ConVar cl_xort_light_ttl_Zap;
extern ConVar cl_xort_light_ttl_dispel;

//-----------------------------------------------------------------------------
// Purpose: "XortLoveBands" material proxy: skin bands that fade in over 2.5 s while a controller possesses the
//			slave and fade out after it is freed. Only npc_xort has them; on anything else the result is 0.
//-----------------------------------------------------------------------------
class DLL_LOCAL CMaterialProxyXortLoveBands : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity );
};

#endif // C_NPC_XORT_H
