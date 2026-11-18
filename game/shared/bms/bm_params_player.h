//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Player gameplay params.
//
//=============================================================================//

#ifndef BM_PARAMS_PLAYER_H
#define BM_PARAMS_PLAYER_H
#ifdef _WIN32
#pragma once
#endif

#include "bm_params_manager.h"

class playerParams_t : public IParamsInstance
{
public:
	virtual void	InitParams( const char *pszName );
	virtual bool	ValidateParams( void );
};

#endif // BM_PARAMS_PLAYER_H
