//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Owns an info_particle_system that an entity can attach and toggle
//
//=============================================================================//

#ifndef PARTICLEEMITTERHELPER_H
#define PARTICLEEMITTERHELPER_H
#ifdef _WIN32
#pragma once
#endif

class CBaseAnimating;

class CParticleEmitterHelper
{
public:
	DECLARE_SIMPLE_DATADESC();

	CParticleEmitterHelper( const char *pszParticleName );

	void AttachTo( CBaseAnimating *pParent, const char *pszAttachment );
	void Precache();
	void TurnOn();
	void TurnOff( float flDelay );

private:
	void CreateEmitter();

	string_t m_strParticleName;
	EHANDLE m_hEmitter;
};

#endif // PARTICLEEMITTERHELPER_H
