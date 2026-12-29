//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Streams the main menu music through the engine sound system and fades it
//
//===========================================================================//

#include "MainMenuMusic.h"
#include <algorithm>
#include "EngineInterface.h"
#include "engine/IEngineSound.h"
#include "tier1/fmtstr.h"
#include "mathlib/mathlib.h"
#include "mathlib/vector4d.h"
// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CMainMenuMusic *s_pMainMenuMusic = NULL;

CMainMenuMusic::CMainMenuMusic() : m_strSound( "" )
{
	m_nGuid = 0;
	m_bFading = false;
	m_flTargetVolume = 1.0f;
	m_flStartVolume = 1.0f;
	m_flFadeTime = 0.0f;
	m_flFadeElapsed = 0.0f;
}

CMainMenuMusic *CMainMenuMusic::CreateInstance()
{
	if ( s_pMainMenuMusic )
		return s_pMainMenuMusic;

	s_pMainMenuMusic = new CMainMenuMusic;
	return s_pMainMenuMusic;
}

void CMainMenuMusic::DestroyInstance()
{
	if ( s_pMainMenuMusic )
	{
		delete s_pMainMenuMusic;
		s_pMainMenuMusic = NULL;
	}
}

CMainMenuMusic *CMainMenuMusic::GetInstance()
{
	return s_pMainMenuMusic;
}

CMainMenuMusic::~CMainMenuMusic()
{
}

void CMainMenuMusic::Reset()
{
	Stop();

	m_strSound.Clear();
	m_nGuid = 0;
	m_flTargetVolume = 1.0f;
	m_flStartVolume = 1.0f;
	m_flFadeTime = 0.0f;
	m_flFadeElapsed = 0.0f;
	m_bFading = false;
}

bool CMainMenuMusic::IsPlaying()
{
	if ( !HasSound() )
		return false;
	if ( m_nGuid <= 0 )
		return false;
	return enginesound->IsSoundStillPlaying( m_nGuid );
}

void CMainMenuMusic::SetVolume( float flVolume )
{
	if ( !IsPlaying() )
		return;

	m_bFading = false;
	enginesound->SetVolumeByGuid( m_nGuid, flVolume );
}

void CMainMenuMusic::FadeVolume( float flStartVolume, float flTargetVolume, float flFadeTime )
{
	if ( IsPlaying() )
	{
		m_bFading = true;
		m_flStartVolume = flStartVolume;
		m_flTargetVolume = flTargetVolume;
		m_flFadeTime = flFadeTime;
		m_flFadeElapsed = 0.0f;
	}
	else
	{
		m_bFading = false;
	}
}

bool CMainMenuMusic::Play( float flStartVolume, float flTargetVolume, float flFadeTime )
{
	if ( IsPlaying() )
		return true;

	if ( m_strSound.IsEmpty() )
		return false;

	Stop();

	m_nGuid = enginesound->EmitAmbientSound( m_strSound.Get(), 0.0f );
	if ( m_nGuid <= 0 )
	{
		m_strSound = "";
		return false;
	}

	FadeVolume( flStartVolume, flTargetVolume, flFadeTime );
	return true;
}

void CMainMenuMusic::Stop()
{
	m_bFading = false;
	if ( !m_strSound.IsEmpty() && m_nGuid > 0 )
	{
		enginesound->StopSoundByGuid( m_nGuid );
		m_nGuid = 0;
	}
}

void CMainMenuMusic::Update( float flFrameTime )
{
	if ( !m_bFading )
		return;

	m_flFadeElapsed = std::min( m_flFadeElapsed + flFrameTime, m_flFadeTime );

	float flVolume = RemapValClamped( m_flFadeElapsed, 0.0f, m_flFadeTime, m_flStartVolume, m_flTargetVolume );

	enginesound->SetVolumeByGuid( m_nGuid, flVolume );

	if ( flVolume >= m_flTargetVolume )
	{
		m_bFading = false;
		if ( flVolume <= FLT_EPSILON )
		{
			Stop();
		}
	}
}

bool CMainMenuMusic::HasSound()
{
	return !m_strSound.IsEmpty();
}

void CMainMenuMusic::SetSound( const char *pszSound )
{
	// "*#" streams the file and puts it under snd_musicvolume
	m_strSound = ( pszSound && pszSound[0] ) ? CFmtStr( "*#%s", pszSound ).Get() : "";

	Stop();
	m_nGuid = 0;
}
