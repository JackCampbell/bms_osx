//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: sprites drawn above other players' heads: team markers in team games and
//			dominated/nemesis markers. Drawn from the view renderer.
//
//=============================================================================//

#ifndef BMS_PLAYER_MARKERS_H
#define BMS_PLAYER_MARKERS_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"

class IMaterial;

// Half size of a marker sprite in world units (8); the voice head-label icon size (voice_status.cpp).
extern float g_flHeadIconSize;

class CDominationMarker : CAutoGameSystem
{
public:
	CDominationMarker();
	virtual ~CDominationMarker();

	virtual bool Init();
	virtual void Shutdown();

	void Draw();

private:
	IMaterial *m_pDominatedMaterial;
	IMaterial *m_pNemesisMaterial;
};

class CTeamMarker : CAutoGameSystem
{
public:
	CTeamMarker();
	virtual ~CTeamMarker();

	virtual bool Init();
	virtual void Shutdown();

	void Draw();

private:
	IMaterial *m_pMaterial;
};

CDominationMarker *DominationMarker();
CTeamMarker *TeamMarker();

#endif // BMS_PLAYER_MARKERS_H
