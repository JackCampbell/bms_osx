//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client-side engine mixer channel access (IEngineMixerClient001)
//
//=============================================================================//

#include "audio_pch.h"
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

	virtual int GetSamplePosition();
	virtual int GetSampleRate();
	virtual float GetPlaybackRate();
	virtual int GetSampleCount();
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

int CEngineMixerChannel::GetSamplePosition()
{
	return m_pChannel->pMixer->GetSamplePosition();
}

int CEngineMixerChannel::GetSampleRate()
{
	return m_pChannel->sfx->pSource->SampleRate();
}

float CEngineMixerChannel::GetPlaybackRate()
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
	virtual IEngineMixerChannel *FindChannel( const char *pszSound, int nStartChannel );
	virtual void ReleaseChannel( IEngineMixerChannel *pChannel );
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

IEngineMixerChannel *CEngineMixerClient::FindChannel( const char *pszSound, int nStartChannel )
{
	char szSound[MAX_PATH];
	V_strncpy( szSound, pszSound, sizeof( szSound ) );
	V_FixSlashes( szSound, '/' );

	CChannelList list;
	g_ActiveChannels.GetActiveChannels( list );
	for ( int i = 0; i < list.Count(); ++i )
	{
		channel_t *pChannel = list.GetChannel( i );
		if ( !pChannel->sfx )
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

void CEngineMixerClient::ReleaseChannel( IEngineMixerChannel *pChannel )
{
	if ( pChannel )
	{
		delete pChannel;
	}
}
