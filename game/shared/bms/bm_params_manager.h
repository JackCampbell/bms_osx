//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Gameplay params: typed parameter blocks (weapons, player) loaded
//			from the DMX files in scripts/gameplay, looked up by name.
//
//=============================================================================//

#ifndef BM_PARAMS_MANAGER_H
#define BM_PARAMS_MANAGER_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/memalloc.h"

class CUtlBuffer;
struct DmxElementUnpackStructure_t;

typedef unsigned short ParamsHandle_t;

//-----------------------------------------------------------------------------
// One loaded params block
//-----------------------------------------------------------------------------
class iParamsDefinition;

class IParamsInstance : public CMemZeroOnNew
{
public:
	virtual ~IParamsInstance() {}

	virtual void	InitParams( const char *pszName ) = 0;
	virtual bool	ValidateParams( void ) = 0;

	const iParamsDefinition	*m_pDefinition;
};

//-----------------------------------------------------------------------------
// A params type: its name, DMX layout and factory
//-----------------------------------------------------------------------------
class iParamsDefinition
{
public:
	virtual ~iParamsDefinition() {}

	virtual const char *GetName( void ) const = 0;
	virtual ParamsHandle_t GetHandle( void ) const = 0;
	virtual IParamsInstance *CreateInstance( void ) const = 0;
	virtual const DmxElementUnpackStructure_t *GetDMXStructure( void ) const = 0;
};

abstract_class IParamsManager
{
public:
	virtual ~IParamsManager() {}

	virtual void	Reload( void ) = 0;
	virtual ParamsHandle_t RegisterParamsDefinition( iParamsDefinition *pDefinition ) = 0;
	virtual ParamsHandle_t GetInvalidInstanceHandle( void ) const = 0;
	virtual ParamsHandle_t GetParamsInstanceHandle( const char *pszName ) const = 0;
	virtual IParamsInstance *GetParamsInstance( ParamsHandle_t hInstance ) const = 0;
	virtual ParamsHandle_t LoadParamsInstance( const char *pszName, CUtlBuffer &buf ) = 0;
};

IParamsManager *GetParamsManager( void );

#endif // BM_PARAMS_MANAGER_H
