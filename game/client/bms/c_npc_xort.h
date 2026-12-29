//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Claw light settings and love bands proxy shared by the xort and
//			the energy ball xort (c_npc_xortEB.cpp).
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
// Purpose: Love bands on the xort's skin while it dispels
//-----------------------------------------------------------------------------
class DLL_LOCAL CMaterialProxyXortLoveBands : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity );
};

#endif // C_NPC_XORT_H
