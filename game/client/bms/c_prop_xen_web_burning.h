//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Burn factor material proxy shared by burnable webs and the Nihilanth's shield.
//
//=============================================================================//

#ifndef C_PROP_XEN_WEB_BURNING_H
#define C_PROP_XEN_WEB_BURNING_H
#ifdef _WIN32
#pragma once
#endif

#include "functionproxy.h"

class CMaterialProxyWebBurnFactor : public CResultProxy
{
public:
	virtual void OnBind( void *pC_BaseEntity );
};

#endif // C_PROP_XEN_WEB_BURNING_H
