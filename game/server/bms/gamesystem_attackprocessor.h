//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Game system that ticks the registered NPC attack components
//
//=============================================================================//

#ifndef GAMESYSTEM_ATTACKPROCESSOR_H
#define GAMESYSTEM_ATTACKPROCESSOR_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "utlvector.h"

class CAttackComponentBase;

class CGameSystemAttackProcessor : public CAutoGameSystemPerFrame
{
public:
	CGameSystemAttackProcessor( const char *pszName );
	~CGameSystemAttackProcessor();

	virtual void OnRestore( void );
	virtual void FrameUpdatePostEntityThink( void );

	void RegisterAttackComponent( CAttackComponentBase *pComponent );
	void UnRegisterAttackComponent( CAttackComponentBase *pComponent );

private:
	CUtlVector< CAttackComponentBase * > m_attackComponents;
};

CGameSystemAttackProcessor *GameSystemAttackProcessor( void );

#endif // GAMESYSTEM_ATTACKPROCESSOR_H
