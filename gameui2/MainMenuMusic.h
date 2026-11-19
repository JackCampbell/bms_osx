//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Streams the main menu music through the engine sound system and fades it
//
//===========================================================================//

#ifndef MAINMENUMUSIC_H
#define MAINMENUMUSIC_H
#pragma once

#include "tier1/utlstring.h"

class CMainMenuMusic
{
public:
	static CMainMenuMusic *CreateInstance();
	static void DestroyInstance();
	static CMainMenuMusic *GetInstance();

	CMainMenuMusic();
	~CMainMenuMusic();

	void Reset();
	bool IsPlaying();
	void SetVolume( float flVolume );
	void FadeVolume( float flStartVolume, float flTargetVolume, float flFadeTime );
	bool Play( float flStartVolume, float flTargetVolume, float flFadeTime );
	void Stop();
	void Update( float flFrameTime );
	bool HasSound();
	void SetSound( const char *pszSound );

private:
	CUtlString m_strSound;
	int m_nGuid;
	bool m_bFading;
	float m_flTargetVolume;
	float m_flStartVolume;
	float m_flFadeTime;
	float m_flFadeElapsed;
};

#endif // MAINMENUMUSIC_H
