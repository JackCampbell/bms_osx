//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the NPC attack components ticked by CGameSystemAttackProcessor
//
//=============================================================================//

#ifndef ATTACKCOMPONENT_BASE_H
#define ATTACKCOMPONENT_BASE_H
#ifdef _WIN32
#pragma once
#endif

#include "ehandle.h"

class CBaseCombatCharacter;

// An attack that keeps running by itself after an NPC started it. Make it a member of the NPC: it registers itself and
// Tick is then called every server frame, after all entities have thought.
class CAttackComponentBase
{
public:
	DECLARE_CLASS_NOBASE( CAttackComponentBase );
	DECLARE_DATADESC();

	CAttackComponentBase();
	virtual ~CAttackComponentBase();

	virtual void Tick( float flFrameTime ) = 0;
	virtual void OnRestore();

	void SetParentCombatCharacter( CBaseCombatCharacter *pParent );
	CBaseCombatCharacter *GetParentCombatCharacter();
	const CBaseCombatCharacter *GetParentCombatCharacter() const;

	void InternalTick( float flFrameTime );
	void MarkForRestore();

private:
	bool m_bMarkedForRestore;
	bool m_bRestorePending;

protected:
	CHandle<CBaseCombatCharacter> m_hParentCombatCharacter;
};

#endif // ATTACKCOMPONENT_BASE_H
