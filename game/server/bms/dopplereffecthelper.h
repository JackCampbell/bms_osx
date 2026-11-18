//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Owns an env_doppler_emitter that an entity can attach and toggle
//
//=============================================================================//

#ifndef DOPPLEREFFECTHELPER_H
#define DOPPLEREFFECTHELPER_H
#ifdef _WIN32
#pragma once
#endif

class CBaseAnimating;

class CDopplerEffectHelper
{
public:
	DECLARE_SIMPLE_DATADESC();

	CDopplerEffectHelper( const char *pszSoundName, float flVolume, float flPitch, float flDistance );

	void Precache();
	void TurnOn();
	void TurnOff( float flDelay );
	void AttachTo( CBaseEntity *pParent );
	void AttachTo( CBaseAnimating *pParent, const char *pszAttachment );

private:
	void CreateEntityIfRequired();

	float m_flVolume;
	float m_flPitch;
	float m_flDistance;
	const char *m_pszSoundName;
	EHANDLE m_hEntity;
};

#endif // DOPPLEREFFECTHELPER_H
