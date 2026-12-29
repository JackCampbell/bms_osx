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

#ifdef BMS_WIN32
	// The client scales position / sample count by the duration in seconds.
	virtual int GetPosition() = 0;
	virtual int GetSampleCount() = 0;
	virtual float GetDuration() = 0;
	virtual int GetSampleRate() = 0;
#elif defined( LINUX ) && !defined( PLATFORM_64BITS )
	virtual int GetSamplePosition() = 0;
	virtual int GetSampleCount() = 0;
	virtual float GetPlaybackRate() = 0;
	virtual int GetSampleRate() = 0;
#else
	virtual int GetSamplePosition() = 0;
	virtual int GetSampleRate() = 0;
	virtual float GetPlaybackRate() = 0;
	virtual int GetSampleCount() = 0;
#endif
	virtual bool IsValid() = 0;
};

abstract_class IEngineMixerClient
{
public:
	virtual ~IEngineMixerClient() {}

	virtual IEngineMixerChannel *GetChannel( int nChannel ) = 0;
#ifdef BMS_WIN32
	virtual IEngineMixerChannel *GetChannelByName( const char *pszSound, int nStartChannel ) = 0;
	virtual void FreeChannel( IEngineMixerChannel *pChannel ) = 0;
#else
	virtual IEngineMixerChannel *FindChannel( const char *pszSound, int nStartChannel ) = 0;
	virtual void ReleaseChannel( IEngineMixerChannel *pChannel ) = 0;
#endif
};

#define ENGINEMIXER_CLIENT_INTERFACE_VERSION "IEngineMixerClient001"

#endif // IENGINEMIXER_H
