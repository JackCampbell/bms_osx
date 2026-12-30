//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the NPC attack components ticked by CGameSystemAttackProcessor
//
//=============================================================================//

#include "cbase.h"
#include "attackcomponent_base.h"
#include "gamesystem_attackprocessor.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_DATADESC_NO_BASE( CAttackComponentBase )
	DEFINE_FIELD( m_hParentCombatCharacter, FIELD_EHANDLE ),
END_DATADESC()

void CAttackComponentBase::OnRestore()
{
}

CAttackComponentBase::~CAttackComponentBase()
{
	GameSystemAttackProcessor()->UnRegisterAttackComponent( this );
}

CAttackComponentBase::CAttackComponentBase() : m_bMarkedForRestore( false ), m_bRestorePending( false )
{
	GameSystemAttackProcessor()->RegisterAttackComponent( this );
}

void CAttackComponentBase::SetParentCombatCharacter( CBaseCombatCharacter *pParent )
{
	m_hParentCombatCharacter = pParent;
}

CBaseCombatCharacter *CAttackComponentBase::GetParentCombatCharacter()
{
	return m_hParentCombatCharacter;
}

const CBaseCombatCharacter *CAttackComponentBase::GetParentCombatCharacter() const
{
	return m_hParentCombatCharacter;
}

void CAttackComponentBase::InternalTick( float flFrameTime )
{
	// After loading a save, OnRestore runs one frame late.
	if ( m_bMarkedForRestore )
	{
		m_bRestorePending = true;
		m_bMarkedForRestore = false;
		return;
	}

	if ( m_bRestorePending )
	{
		OnRestore();
		m_bRestorePending = false;
	}

	Tick( flFrameTime );
}

void CAttackComponentBase::MarkForRestore()
{
	m_bMarkedForRestore = true;
	m_bRestorePending = false;
}
