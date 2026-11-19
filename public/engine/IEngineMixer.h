//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Engine mixer channel access for the client (IEngineMixerClient001)
//
//=============================================================================//

#ifndef IENGINEMIXER_H
#define IENGINEMIXER_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/platform.h"

abstract_class IEngineMixerChannel
{
public:
	virtual ~IEngineMixerChannel() {}

	virtual int GetSamplePosition() = 0;
	virtual int GetSampleRate() = 0;
	virtual float GetPlaybackRate() = 0;
	virtual int GetSampleCount() = 0;
	virtual bool IsValid() = 0;
};

abstract_class IEngineMixerClient
{
public:
	virtual ~IEngineMixerClient() {}

	virtual IEngineMixerChannel *GetChannel( int nChannel ) = 0;
	virtual IEngineMixerChannel *FindChannel( const char *pszSound, int nStartChannel ) = 0;
	virtual void ReleaseChannel( IEngineMixerChannel *pChannel ) = 0;
};

#define ENGINEMIXER_CLIENT_INTERFACE_VERSION "IEngineMixerClient001"

#endif // IENGINEMIXER_H
