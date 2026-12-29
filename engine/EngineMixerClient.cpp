//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client-side engine mixer channel access (IEngineMixerClient001)
//
//=============================================================================//

#include "mathlib/mathlib.h"
#include "tier1/strtools.h"
#include "sound.h"
#include "sound_private.h"
#include "snd_audio_source.h"
#include "snd_channels.h"
#include "snd_sfx.h"
#include "engine/IEngineMixer.h"
#include "tier1/interface.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern channel_t channels[MAX_CHANNELS];

class CEngineMixerChannel : public IEngineMixerChannel
{
public:
	CEngineMixerChannel( channel_t *pChannel );
	virtual ~CEngineMixerChannel();

#ifdef BMS_WIN32
	virtual int GetPosition();
	virtual int GetSampleCount();
	virtual float GetDuration();
	virtual int GetSampleRate();
#elif defined( LINUX ) && !defined( PLATFORM_64BITS )
	virtual int GetSamplePosition();
	virtual int GetSampleCount();
	virtual float GetPlaybackRate();
	virtual int GetSampleRate();
#else
	virtual int GetSamplePosition();
	virtual int GetSampleRate();
	virtual float GetPlaybackRate();
	virtual int GetSampleCount();
#endif
	virtual bool IsValid();

private:
	channel_t *m_pChannel;
};

CEngineMixerChannel::CEngineMixerChannel( channel_t *pChannel )
	: m_pChannel( pChannel )
{
}

CEngineMixerChannel::~CEngineMixerChannel()
{
}

#ifdef BMS_WIN32
int CEngineMixerChannel::GetPosition()
#else
int CEngineMixerChannel::GetSamplePosition()
#endif
{
	return m_pChannel->pMixer->GetSamplePosition();
}

int CEngineMixerChannel::GetSampleRate()
{
	return m_pChannel->sfx->pSource->SampleRate();
}

#ifdef BMS_WIN32
float CEngineMixerChannel::GetDuration()
#else
float CEngineMixerChannel::GetPlaybackRate()
#endif
{
	return AudioSource_GetSoundDuration( m_pChannel->sfx );
}

int CEngineMixerChannel::GetSampleCount()
{
	return m_pChannel->sfx->pSource->SampleCount();
}

bool CEngineMixerChannel::IsValid()
{
	return ( m_pChannel->sfx && m_pChannel->sfx->pSource );
}

class CEngineMixerClient : public IEngineMixerClient
{
public:
	CEngineMixerClient();
	virtual ~CEngineMixerClient();

	virtual IEngineMixerChannel *GetChannel( int nChannel );
#ifdef BMS_WIN32
	virtual IEngineMixerChannel *GetChannelByName( const char *pszSound, int nStartChannel );
	virtual void FreeChannel( IEngineMixerChannel *pChannel );
#else
	virtual IEngineMixerChannel *FindChannel( const char *pszSound, int nStartChannel );
	virtual void ReleaseChannel( IEngineMixerChannel *pChannel );
#endif
};

static CEngineMixerClient g_EngineMixerClient;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CEngineMixerClient, IEngineMixerClient, ENGINEMIXER_CLIENT_INTERFACE_VERSION, g_EngineMixerClient );

IEngineMixerClient *EngineMixerClient()
{
	return &g_EngineMixerClient;
}

CEngineMixerClient::CEngineMixerClient()
{
}

CEngineMixerClient::~CEngineMixerClient()
{
}

IEngineMixerChannel *CEngineMixerClient::GetChannel( int nChannel )
{
	if ( nChannel < 0 || nChannel >= MAX_CHANNELS )
		return NULL;

	return new CEngineMixerChannel( &channels[nChannel] );
}

#ifdef BMS_WIN32
IEngineMixerChannel *CEngineMixerClient::GetChannelByName( const char *pszSound, int nStartChannel )
#else
IEngineMixerChannel *CEngineMixerClient::FindChannel( const char *pszSound, int nStartChannel )
#endif
{
	char szSound[MAX_PATH];
	V_strncpy( szSound, pszSound, sizeof( szSound ) );
#ifdef BMS_WIN32
	V_FixSlashes( szSound );
#else
	V_FixSlashes( szSound, '/' );
#endif

	CChannelList list;
	g_ActiveChannels.GetActiveChannels( list );
	for ( int i = 0; i < list.Count(); ++i )
	{
		channel_t *pChannel = list.GetChannel( i );
#ifdef BMS_WIN32
		if ( !pChannel || !pChannel->sfx )
#else
		if ( !pChannel->sfx )
#endif
			continue;
		if ( Q_strcmp( pChannel->sfx->getname(), szSound ) != 0 )
			continue;
		if ( pChannel->soundsource == nStartChannel )
		{
			return new CEngineMixerChannel( pChannel );
		}
	}

	return NULL;
}

#ifdef BMS_WIN32
void CEngineMixerClient::FreeChannel( IEngineMixerChannel *pChannel )
#else
void CEngineMixerClient::ReleaseChannel( IEngineMixerChannel *pChannel )
#endif
{
	if ( pChannel )
	{
		delete pChannel;
	}
}
