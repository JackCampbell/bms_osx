//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa navigation area
//
//=============================================================================//

#ifndef BM_NAV_AREA_H
#define BM_NAV_AREA_H
#ifdef _WIN32
#pragma once
#endif

#include "nav_area.h"

class CBlackMesaNavArea : public CNavArea
{
public:
	DECLARE_CLASS( CBlackMesaNavArea, CNavArea );

	CBlackMesaNavArea();

	virtual void OnServerActivate( void );
	virtual void OnRoundRestart( void );

	virtual void Save( CUtlBuffer &fileBuffer, unsigned int version ) const;
	virtual NavErrorType Load( CUtlBuffer &fileBuffer, unsigned int version, unsigned int subVersion );

	virtual void SaveToSelectedSet( KeyValues *areaKey ) const;
	virtual void RestoreFromSelectedSet( KeyValues *areaKey );

	virtual bool IsAbleToMergeWith( CNavArea *other ) const;
	virtual void InheritAttributes( CNavArea *first, CNavArea *second = NULL );

	// Retail CNavArea declares these virtual (Dump at slot 17, the rest at 38-41);
	// nav_area.h does not have them yet, so here they are appended after its last slot.
	virtual void Dump( CUtlBuffer &fileBuffer ) const;
	virtual void AddPotentiallyVisibleActor( CBaseCombatCharacter *who );
	virtual void RemovePotentiallyVisibleActor( CBaseCombatCharacter *who );
	virtual void OnCombat( void );
	virtual float GetCombatIntensity( void ) const;

	Vector FindRandomSpot( void ) const;
	void DrawAttributeFlags( void ) const;

	static unsigned int GetGameAttributeFromString( const char *pszName );

	bool HasGameAttributes( unsigned int nFlags ) const { return ( m_nGameAttributeFlags & nFlags ) != 0; }

	static unsigned int m_nNextGameVistedIndex;

private:
	unsigned int m_nGameVisitedIndex;
	unsigned int m_nGameAttributeFlags;

	float m_combatIntensity;
	IntervalTimer m_combatTimer;

	CUtlVector< CHandle< CBaseCombatCharacter > > m_potentiallyVisibleActor;
};

#endif // BM_NAV_AREA_H
