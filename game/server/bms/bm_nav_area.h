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
	virtual ~CBlackMesaNavArea() {}

	virtual void OnServerActivate( void );
	virtual void OnRoundRestart( void );

	virtual void Save( CUtlBuffer &fileBuffer, unsigned int version ) const;
	virtual NavErrorType Load( CUtlBuffer &fileBuffer, unsigned int version, unsigned int subVersion );

	virtual void SaveToSelectedSet( KeyValues *areaKey ) const;
	virtual void RestoreFromSelectedSet( KeyValues *areaKey );

	virtual bool IsAbleToMergeWith( CNavArea *other ) const;
	virtual void InheritAttributes( CNavArea *first, CNavArea *second = NULL );

	virtual void Dump( CUtlBuffer &fileBuffer ) const;
	virtual void AddPotentiallyVisibleActor( CBaseCombatCharacter *who );
	virtual void RemovePotentiallyVisibleActor( CBaseCombatCharacter *who );
	virtual void OnCombat( void );
	virtual float GetCombatIntensity( void ) const;

	Vector FindRandomSpot( void ) const;
	void DrawAttributeFlags( void ) const;

	static unsigned int GetGameAttributeFromString( const char *pszName );

	bool HasGameAttributes( unsigned int nFlags ) const { return ( m_nGameAttributeFlags & nFlags ) != 0; }
	void SetGameAttributes( unsigned int nFlags ) { m_nGameAttributeFlags |= nFlags; }
	void ClearGameAttributes( unsigned int nFlags ) { m_nGameAttributeFlags &= ~nFlags; }
	unsigned int GetGameAttributes( void ) const { return m_nGameAttributeFlags; }

	void ClearAllPotentiallyVisibleActors( void );
	bool HasPotentiallyVisibleActors( void ) const { return m_potentiallyVisibleActor[ 0 ].Count() > 0; }

	bool IsGameVisited( void ) const { return m_nGameVisitedIndex == m_nNextGameVistedIndex; }
	void MarkGameVisited( void ) { m_nGameVisitedIndex = m_nNextGameVistedIndex; }

	static unsigned int m_nNextGameVistedIndex;

private:
	unsigned int m_nGameVisitedIndex;
	unsigned int m_nGameAttributeFlags;

	float m_combatIntensity;
	IntervalTimer m_combatTimer;

	CUtlVector< CHandle< CBaseCombatCharacter > > m_potentiallyVisibleActor[ 1 ];
};

inline void CBlackMesaNavArea::ClearAllPotentiallyVisibleActors( void )
{
	for( int i=0; i<ARRAYSIZE( m_potentiallyVisibleActor ); ++i )
		m_potentiallyVisibleActor[i].RemoveAll();
}

//--------------------------------------------------------------------------------------------------------
/**
 * For nav_flood_select: takes areas connected to the start area, optionally only within a radius, a height
 * tolerance (nav_flood_select_tolerance) and with the same value of the game attributes given to the command
 */
class FloodSelectCollector
{
public:
	bool operator() ( CNavArea *baseArea );

	CNavArea *m_start;
	unsigned int m_requiredAttributes;
	unsigned int m_excludedAttributes;
	float m_maxRange;
	int m_count;
};

#endif // BM_NAV_AREA_H
