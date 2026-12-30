//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client music track manager: plays the music_track entities' script sounds on
//			measure boundaries and fades them through the engine mixer. The length of a measure comes from
//			"bpm" and "signature" in the sound script, the length of a fade from "fadetime". A track asked
//			for while another plays waits for the end of the measure of the oldest playing track.
//			cl_dbg_music_tracks 1 prints what it does.
//
//=============================================================================//

#include "cbase.h"
#include "igamesystem.h"
#include "engine/IEngineMixer.h"
#include "GameEventListener.h"
#include "c_baseplayer.h"
#include "tier1/utlmap.h"
#include "tier1/utlqueue.h"
#include "tier1/utlstring.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

extern IEngineMixerClient *enginemixer;

ConVar cl_dbg_music_tracks( "cl_dbg_music_tracks", "0", 0 );

struct MusicTrack_t
{
	MusicTrack_t()
	{
		m_flMeasureLength = 0.0f;
		m_flDuration = FLT_MAX;
		m_hSoundScript = SOUNDEMITTER_INVALID_HANDLE;
	}

	MusicTrack_t( const MusicTrack_t &other )
	{
		m_hSoundScript = other.m_hSoundScript;
		m_flMeasureLength = other.m_flMeasureLength;
		m_flDuration = other.m_flDuration;
#ifdef _MSC_VER
		memmove( &m_Params, &other.m_Params, sizeof( m_Params ) );
#else
		memcpy( &m_Params, &other.m_Params, sizeof( m_Params ) );
#endif
	}

	HSOUNDSCRIPTHANDLE	m_hSoundScript;
	CSoundParameters	m_Params;
	float				m_flMeasureLength;
	float				m_flDuration;
};

struct ActiveMusicTrack_t
{
	ActiveMusicTrack_t() : m_flStartTime( FLT_MAX )
	{
	}

	ActiveMusicTrack_t( const ActiveMusicTrack_t &other ) :
		m_nTrack( other.m_nTrack ),
		m_pChannel( other.m_pChannel ),
		m_hSoundScript( other.m_hSoundScript ),
		m_flStartTime( other.m_flStartTime )
	{
	}

	unsigned int		m_nTrack;
	IEngineMixerChannel	*m_pChannel;
	HSOUNDSCRIPTHANDLE	m_hSoundScript;
	float				m_flStartTime;
};

enum MusicTrackRequestType_t
{
	MUSIC_TRACK_REQUEST_PLAY = 0,
	MUSIC_TRACK_REQUEST_FADE,
	MUSIC_TRACK_REQUEST_STOP,
};

struct MusicTrackRequest_t
{
	MusicTrackRequest_t()
	{
		m_nType = -1;
		m_flTime = FLT_MAX;
		m_strTrack = NULL;
	}

	MusicTrackRequest_t( const MusicTrackRequest_t &other )
	{
		m_nType = other.m_nType;
		m_flTime = other.m_flTime;
		m_strTrack = other.m_strTrack;
	}

	int			m_nType;
	float		m_flTime;
	CUtlString	m_strTrack;
};

class CMusicTrackOperator
{
public:
	CMusicTrackOperator( MusicTrack_t *pTrack, ActiveMusicTrack_t *pActiveTrack, float flDuration );
	CMusicTrackOperator( const CMusicTrackOperator &other );
	virtual ~CMusicTrackOperator() {}

	virtual bool IsDone();
	virtual void Update( float flFrameTime ) {}
	virtual void OnDone() {}

protected:
	MusicTrack_t		*m_pTrack;
	ActiveMusicTrack_t	*m_pActiveTrack;
	float				m_flStartTime;
	float				m_flDuration;
};

class CMusicTrackOperator_FadeOut : public CMusicTrackOperator
{
	typedef CMusicTrackOperator BaseClass;
public:
	CMusicTrackOperator_FadeOut( MusicTrack_t *pTrack, ActiveMusicTrack_t *pActiveTrack, float flDuration );

	virtual void Update( float flFrameTime );
	virtual void OnDone();

private:
	float	m_flVolume;
	float	m_flStartVolume;
	float	m_flElapsed;
};

class CMusicTrackOperator_PitchUp : public CMusicTrackOperator	// not used
{
	typedef CMusicTrackOperator BaseClass;
public:
	CMusicTrackOperator_PitchUp( MusicTrack_t *pTrack, ActiveMusicTrack_t *pActiveTrack, float flDuration ) : BaseClass( pTrack, pActiveTrack, flDuration ) {}

	virtual void Update( float flFrameTime );
	virtual void OnDone();
};

class CBlackMesaMusicTrackManager : public CAutoGameSystemPerFrame, public CGameEventListener
{
public:
	CBlackMesaMusicTrackManager( const char *pszName );

	virtual char const *Name();
	virtual bool Init();
	virtual void LevelShutdownPostEntity();
	virtual void Update( float frametime );

	virtual void FireGameEvent( IGameEvent *event );

	void UpdateOperators( float flFrameTime );
	float ComputeTimeToNextMeasure( ActiveMusicTrack_t *pActiveTrack );
	CUtlString GetTrackName( unsigned short iTrack );

	void StopTrack( const char *pszTrack );
	void RequestPlay( const char *pszTrack );
	void RequestFade( const char *pszTrack );
	void RequestNext( const char *pszTrack );
	void RequestStopSound( const char *pszTrack );
	void PlayTrack( const char *pszTrack );
	void RestoreTrack( const char *pszTrack );
	void FadeOutTrack( const char *pszTrack );
	void ProcessRequests();
	void RegisterTrack( const char *pszTrack );

private:
	int FindActiveTrack( unsigned short iTrack )
	{
		int iFound = -1;
		for ( int i = 0; i < m_ActiveTracks.Count(); i++ )
		{
			if ( m_ActiveTracks[i].m_nTrack == iTrack )
			{
				iFound = i;
				break;
			}
		}
		return iFound;
	}

	CUtlMap< CUtlString, MusicTrack_t, unsigned short > m_Tracks;
	CUtlQueue< MusicTrackRequest_t > m_Requests;
	CUtlVector< ActiveMusicTrack_t > m_ActiveTracks;
	CUtlVector< CMusicTrackOperator * > m_Operators;
};

static CBlackMesaMusicTrackManager g_MusicTrackManager( "BlackMesaMusicManager" );

bool CMusicTrackOperator::IsDone()
{
	return gpGlobals->curtime >= m_flStartTime + m_flDuration;
}

void CMusicTrackOperator_PitchUp::OnDone()
{
}

char const *CBlackMesaMusicTrackManager::Name()
{
	return "BlackMesaMusicManager";
}

bool CBlackMesaMusicTrackManager::Init()
{
	ListenForGameEvent( "music_track_register" );
	ListenForGameEvent( "music_track_play" );
	ListenForGameEvent( "music_track_next" );
	ListenForGameEvent( "music_track_fade" );

	if ( cl_dbg_music_tracks.GetBool() )
	{
		ConColorMsg( Color( 255, 255, 255, 255 ), "CBlackMesaMusicTrackManager initialized.\n" );
	}

	return true;
}

CBlackMesaMusicTrackManager *GetMusicTrackManager()
{
	return &g_MusicTrackManager;
}

CMusicTrackOperator::CMusicTrackOperator( MusicTrack_t *pTrack, ActiveMusicTrack_t *pActiveTrack, float flDuration )
{
	m_pTrack = pTrack;
	m_pActiveTrack = pActiveTrack;
	m_flDuration = flDuration;
	m_flStartTime = gpGlobals->curtime;
}

CMusicTrackOperator::CMusicTrackOperator( const CMusicTrackOperator &other ) :
	m_pTrack( other.m_pTrack ),
	m_pActiveTrack( other.m_pActiveTrack ),
	m_flStartTime( other.m_flStartTime ),
	m_flDuration( other.m_flDuration )
{
}

CMusicTrackOperator_FadeOut::CMusicTrackOperator_FadeOut( MusicTrack_t *pTrack, ActiveMusicTrack_t *pActiveTrack, float flDuration ) :
	BaseClass( pTrack, pActiveTrack, flDuration )
{
	m_flStartVolume = m_flVolume = pTrack->m_Params.volume;
	m_flElapsed = 0.0f;
}

void CBlackMesaMusicTrackManager::UpdateOperators( float flFrameTime )
{
	for ( int i = m_Operators.Count() - 1; i >= 0; i-- )
	{
		if ( m_Operators[i]->IsDone() )
		{
			m_Operators[i]->OnDone();
			delete m_Operators[i];
			m_Operators.Remove( i );
		}
		else
		{
			m_Operators[i]->Update( flFrameTime );
		}
	}
}

float CBlackMesaMusicTrackManager::ComputeTimeToNextMeasure( ActiveMusicTrack_t *pActiveTrack )
{
	MusicTrack_t &track = m_Tracks[ pActiveTrack->m_nTrack ];
#if defined( _MSC_VER ) || defined( BMS_WIN32 )
	if ( pActiveTrack->m_pChannel && pActiveTrack->m_pChannel->IsValid() )
	{
#ifdef BMS_WIN32
		int nSampleCount = pActiveTrack->m_pChannel->GetSampleCount();
		int nPosition = abs( pActiveTrack->m_pChannel->GetPosition() );
		float flSecondsPlayed = ( (float)nPosition / (float)nSampleCount ) * pActiveTrack->m_pChannel->GetDuration();
#else
		int nSampleCount = pActiveTrack->m_pChannel->GetSampleCount();
		int nPosition = abs( pActiveTrack->m_pChannel->GetSamplePosition() );
		float flSecondsPlayed = ( (float)nPosition / (float)nSampleCount ) * pActiveTrack->m_pChannel->GetPlaybackRate();
#endif
		float flMeasures = ceil( flSecondsPlayed / track.m_flMeasureLength );
		return ( flMeasures * track.m_flMeasureLength ) - flSecondsPlayed;
	}
	else
	{
		Warning( "Failed to compute measure time for track: %s\n", track.m_Params.soundname );
		return FLT_MAX;
	}
#else
	float flTimeToNextMeasure = FLT_MAX;

	if ( pActiveTrack->m_pChannel && pActiveTrack->m_pChannel->IsValid() )
	{
		int nSampleCount = pActiveTrack->m_pChannel->GetSampleCount();
		int nPosition = pActiveTrack->m_pChannel->GetSamplePosition();
		float flPlaybackRate = pActiveTrack->m_pChannel->GetPlaybackRate();
		float flSecondsPlayed = ( (float)abs( nPosition ) / (float)nSampleCount ) * flPlaybackRate;
		float flMeasures = ceil( flSecondsPlayed / track.m_flMeasureLength );
		flTimeToNextMeasure = ( flMeasures * track.m_flMeasureLength ) - flSecondsPlayed;
	}
	else
	{
		Warning( "Failed to compute measure time for track: %s\n", track.m_Params.soundname );
	}

	return flTimeToNextMeasure;
#endif
}

CUtlString CBlackMesaMusicTrackManager::GetTrackName( unsigned short iTrack )
{
	return m_Tracks.Key( iTrack );
}

void CMusicTrackOperator_FadeOut::Update( float flFrameTime )
{
	m_flElapsed += flFrameTime;
	m_flVolume = m_flStartVolume - ( m_flElapsed / m_flDuration ) * m_flStartVolume;

	EmitSound_t params;

	params.m_nChannel = 0;
	params.m_hSoundScriptHandle = m_pActiveTrack->m_hSoundScript;
	params.m_flVolume = m_flVolume;
	params.m_SoundLevel = m_pTrack->m_Params.soundlevel;
	params.m_nFlags = SND_CHANGE_VOL;

	CLocalPlayerFilter filter;
	C_BaseEntity::EmitSound( filter, 0, params, params.m_hSoundScriptHandle );
}

void CMusicTrackOperator_PitchUp::Update( float flFrameTime )
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	int iHealth = pPlayer->GetHealth();
	int iMaxHealth = pPlayer->GetMaxHealth();

	EmitSound_t params;
	params.m_hSoundScriptHandle = m_pActiveTrack->m_hSoundScript;
	params.m_nFlags = SND_CHANGE_PITCH;
	params.m_flVolume = (float)( iHealth / iMaxHealth ) * 255.0f;
	params.m_SoundLevel = m_pTrack->m_Params.soundlevel;

	CLocalPlayerFilter filter;
	C_BaseEntity::EmitSound( filter, 0, params, params.m_hSoundScriptHandle );
}

void CBlackMesaMusicTrackManager::StopTrack( const char *pszTrack )
{
	if ( cl_dbg_music_tracks.GetBool() )
	{
		ConColorMsg( Color( 255, 255, 255, 255 ), "Stopping track %s\n", pszTrack );
	}

	unsigned short iTrack = m_Tracks.Find( pszTrack );
	int iActive = -1;
	for ( int i = 0; i < m_ActiveTracks.Count(); i++ )
	{
		if ( m_ActiveTracks[i].m_nTrack == iTrack )
		{
			iActive = i;
			break;
		}
	}

#ifdef BMS_WIN32
	enginemixer->FreeChannel( m_ActiveTracks[iActive].m_pChannel );
#else
	enginemixer->ReleaseChannel( m_ActiveTracks[iActive].m_pChannel );
#endif
	m_ActiveTracks[iActive].m_pChannel = NULL;

	EmitSound_t params;
	params.m_nChannel = CHAN_AUTO;
	params.m_hSoundScriptHandle = m_ActiveTracks[iActive].m_hSoundScript;
	params.m_flVolume = 0.0f;
	params.m_SoundLevel = SNDLVL_NONE;
	params.m_nFlags = SND_STOP | SND_CHANGE_VOL;

	CLocalPlayerFilter filter;
	C_BaseEntity::EmitSound( filter, 0, params, params.m_hSoundScriptHandle );

	m_ActiveTracks.Remove( iActive );
}

void CBlackMesaMusicTrackManager::RequestPlay( const char *pszTrack )
{
	if ( cl_dbg_music_tracks.GetBool() )
	{
		ConColorMsg( Color( 255, 255, 255, 255 ), "Requesting that %s is played..\n", pszTrack );
	}

	unsigned short iTrack = m_Tracks.Find( pszTrack );
	if ( !m_Tracks.IsValidIndex( iTrack ) )
	{
		Warning( "Invalid track %s received for RequestPlay.\n", pszTrack );
		return;
	}

	MusicTrackRequest_t request;
	request.m_nType = MUSIC_TRACK_REQUEST_PLAY;
	request.m_strTrack = pszTrack;

	if ( m_ActiveTracks.Count() > 0 )
	{
		request.m_flTime = gpGlobals->curtime + ComputeTimeToNextMeasure( &m_ActiveTracks[0] );	// next start of a measure
	}
	else
	{
		request.m_flTime = gpGlobals->curtime;
	}

	m_Requests.Insert( request );
}

void CBlackMesaMusicTrackManager::RequestFade( const char *pszTrack )
{
	unsigned short iTrack = m_Tracks.Find( pszTrack );
	if ( !m_Tracks.IsValidIndex( iTrack ) )
	{
		Warning( "Invalid track %s received for RequestFade.\n", pszTrack );
		return;
	}

	int iActive = FindActiveTrack( iTrack );
	if ( iActive == -1 )
	{
		Warning( "Attempted to fade non active track %s\n", pszTrack );
		return;
	}

	MusicTrackRequest_t request;
	request.m_nType = MUSIC_TRACK_REQUEST_FADE;
	request.m_strTrack = pszTrack;
	request.m_flTime = gpGlobals->curtime + ComputeTimeToNextMeasure( &m_ActiveTracks[iActive] );

	m_Requests.Insert( request );
}

void CBlackMesaMusicTrackManager::RequestNext( const char *pszTrack )
{
	if ( m_ActiveTracks.Count() > 0 )
	{
		RequestFade( m_Tracks.Key( m_ActiveTracks[0].m_nTrack ).Get() );
	}
	else
	{
		Warning( "Attempting to request next track when no active tracks are playing!\n" );
	}

	RequestPlay( pszTrack );
}

void CBlackMesaMusicTrackManager::RequestStopSound( const char *pszTrack )
{
	unsigned short iTrack = m_Tracks.Find( pszTrack );
	if ( !m_Tracks.IsValidIndex( iTrack ) )
	{
		Warning( "Invalid track %s received for RequestStopSound.\n", pszTrack );
		return;
	}

	if ( FindActiveTrack( iTrack ) == -1 )
	{
		Warning( "Attempted to stop non active track %s\n", pszTrack );
		return;
	}

	MusicTrackRequest_t request;
	request.m_nType = MUSIC_TRACK_REQUEST_STOP;
	request.m_strTrack = pszTrack;
	request.m_flTime = gpGlobals->curtime;

	m_Requests.Insert( request );
}

void CMusicTrackOperator_FadeOut::OnDone()
{
	CUtlString strTrack = g_MusicTrackManager.GetTrackName( m_pActiveTrack->m_nTrack );
	g_MusicTrackManager.RequestStopSound( strTrack.Get() );
}

void CBlackMesaMusicTrackManager::PlayTrack( const char *pszTrack )
{
	if ( cl_dbg_music_tracks.GetBool() )
	{
		ConColorMsg( Color( 255, 255, 255, 255 ), "Playing music track %s\n", pszTrack );
	}

	unsigned short iTrack = m_Tracks.Find( pszTrack );
	MusicTrack_t &track = m_Tracks[iTrack];

	ActiveMusicTrack_t activeTrack;
	activeTrack.m_nTrack = iTrack;
	activeTrack.m_pChannel = NULL;
	activeTrack.m_flStartTime = gpGlobals->curtime;
	activeTrack.m_hSoundScript = track.m_hSoundScript;

	EmitSound_t params;
	params.m_nChannel = track.m_Params.channel;
	params.m_pSoundName = track.m_Params.soundname;
	params.m_flVolume = track.m_Params.volume;
	params.m_SoundLevel = track.m_Params.soundlevel;
	params.m_nPitch = track.m_Params.pitch;
	params.m_hSoundScriptHandle = track.m_hSoundScript;

	CLocalPlayerFilter filter;
	C_BaseEntity::EmitSound( filter, 0, params, track.m_hSoundScript );

#ifdef BMS_WIN32
	activeTrack.m_pChannel = enginemixer->GetChannelByName( track.m_Params.soundname, 0 );
#else
	activeTrack.m_pChannel = enginemixer->FindChannel( track.m_Params.soundname, 0 );
#endif
	if ( !activeTrack.m_pChannel )
	{
		Warning( "No mixer channel found for requested track %s\n", pszTrack );
		return;
	}

	m_ActiveTracks.AddToTail( activeTrack );
}

void CBlackMesaMusicTrackManager::RestoreTrack( const char *pszTrack )
{
	unsigned short iTrack = m_Tracks.Find( pszTrack );
	MusicTrack_t &track = m_Tracks[iTrack];

#ifdef BMS_WIN32
	IEngineMixerChannel *pChannel = enginemixer->GetChannelByName( track.m_Params.soundname, 0 );
#else
	IEngineMixerChannel *pChannel = enginemixer->FindChannel( track.m_Params.soundname, 0 );
#endif
	if ( pChannel )
	{
		if ( cl_dbg_music_tracks.GetBool() )
		{
			ConColorMsg( Color( 255, 255, 255, 255 ), "Restoring active track %s\n", pszTrack );
		}

		ActiveMusicTrack_t activeTrack;
		activeTrack.m_nTrack = iTrack;
		activeTrack.m_hSoundScript = track.m_hSoundScript;
		activeTrack.m_pChannel = pChannel;

		float flTimeToNextMeasure = ComputeTimeToNextMeasure( &activeTrack );
		float flSecondsActive = track.m_flMeasureLength - flTimeToNextMeasure;
		activeTrack.m_flStartTime = gpGlobals->curtime - flSecondsActive;

		if ( cl_dbg_music_tracks.GetBool() )
		{
			ConColorMsg( Color( 255, 255, 255, 255 ), "\tflSecondsActive: %f\n", flSecondsActive );
		}

		m_ActiveTracks.AddToTail( activeTrack );
	}
}

CBlackMesaMusicTrackManager::CBlackMesaMusicTrackManager( const char *pszName ) :
	CAutoGameSystemPerFrame( pszName ),
	m_Tracks( UtlStringLessFunc )
{
}

void CBlackMesaMusicTrackManager::LevelShutdownPostEntity()
{
	for ( int i = 0; i < m_ActiveTracks.Count(); i++ )
	{
		C_BaseEntity::StopSound( 0, m_Tracks[ m_ActiveTracks[i].m_nTrack ].m_Params.soundname );

		if ( m_ActiveTracks[i].m_pChannel )
		{
#ifdef BMS_WIN32
			enginemixer->FreeChannel( m_ActiveTracks[i].m_pChannel );
#else
			enginemixer->ReleaseChannel( m_ActiveTracks[i].m_pChannel );
#endif
		}
	}

#ifdef _MSC_VER
	for ( int i = 0; i < m_Operators.Count(); i++ )
	{
		delete m_Operators[i];
	}
	m_Operators.Purge();
#else
	m_Operators.PurgeAndDeleteElements();
#endif
	m_ActiveTracks.Purge();
	m_Tracks.Purge();
	m_Requests.Purge();
}

void CBlackMesaMusicTrackManager::FadeOutTrack( const char *pszTrack )
{
	if ( cl_dbg_music_tracks.GetBool() )
	{
		ConColorMsg( Color( 255, 255, 255, 255 ), "Fading out track %s\n", pszTrack );
	}

	unsigned short iTrack = m_Tracks.Find( pszTrack );
	int iActive = FindActiveTrack( iTrack );
	float flFadeTime = m_Tracks[iTrack].m_Params.fadetime;

	if ( cl_dbg_music_tracks.GetBool() )
	{
#ifdef PLATFORM_64BITS
		ConColorMsg( Color( 255, 255, 255, 255 ), "Fading out track %s over %f seconds", pszTrack, flFadeTime );
#else
		ConColorMsg( Color( 255, 255, 255, 255 ), "Fading out track %s over %f seconds" );
#endif
#line 613
	}

	// Trap: keeps a pointer into m_ActiveTracks, which can move when another track starts during the fade.
	m_Operators.AddToTail( new CMusicTrackOperator_FadeOut( &m_Tracks[iTrack], &m_ActiveTracks[iActive], flFadeTime ) );
}

void CBlackMesaMusicTrackManager::ProcessRequests()
{
	if ( m_Requests.Count() > 0 )
	{
		const MusicTrackRequest_t &request = m_Requests.Head();
		// Strictly in order, one per frame. If the track it waits for had lost its channel, the time is FLT_MAX: it never
		// runs and holds up all later music until the next map.
		if ( request.m_flTime <= gpGlobals->curtime )
		{
			switch ( request.m_nType )
			{
			case MUSIC_TRACK_REQUEST_FADE:
				FadeOutTrack( request.m_strTrack.Get() );
				m_Requests.RemoveAtHead();
				break;

			case MUSIC_TRACK_REQUEST_STOP:
				StopTrack( request.m_strTrack.Get() );
				m_Requests.RemoveAtHead();
				break;

			case MUSIC_TRACK_REQUEST_PLAY:
				PlayTrack( request.m_strTrack.Get() );
				m_Requests.RemoveAtHead();
				break;

			default:
				Warning( "Unknown music track request type.\n" );
				break;
			}
		}
	}
}

void CBlackMesaMusicTrackManager::Update( float frametime )
{
	ProcessRequests();
	UpdateOperators( frametime );
}

void CBlackMesaMusicTrackManager::RegisterTrack( const char *pszTrack )
{
	if ( cl_dbg_music_tracks.GetBool() )
	{
		ConColorMsg( Color( 255, 255, 255, 255 ), "Registering track: %s\n", pszTrack );
	}

	MusicTrack_t track;
	track.m_hSoundScript = C_BaseEntity::PrecacheScriptSound( pszTrack );
	if ( C_BaseEntity::GetParametersForSound( pszTrack, track.m_Params, NULL ) )
	{
		track.m_flMeasureLength = ( 60.0f / track.m_Params.bpm ) * track.m_Params.signature;
		m_Tracks.Insert( pszTrack, track );

		if ( cl_dbg_music_tracks.GetBool() )
		{
			ConColorMsg( Color( 255, 255, 255, 255 ), "Inserted sound script entry %s successfully.\n", pszTrack );
		}

		RestoreTrack( pszTrack );
	}
}

void CBlackMesaMusicTrackManager::FireGameEvent( IGameEvent *event )
{
	if ( FStrEq( event->GetName(), "music_track_register" ) )
	{
		RegisterTrack( event->GetString( "soundscriptname" ) );
	}
	else if ( FStrEq( event->GetName(), "music_track_play" ) )
	{
		RequestPlay( event->GetString( "soundscriptname" ) );
	}
	else if ( FStrEq( event->GetName(), "music_track_next" ) )
	{
		RequestNext( event->GetString( "soundscriptname" ) );
	}
	else if ( FStrEq( event->GetName(), "music_track_fade" ) )
	{
		RequestFade( event->GetString( "soundscriptname" ) );
	}
}
