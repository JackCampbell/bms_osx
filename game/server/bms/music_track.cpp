//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: music_track: plays one script sound as music. This side only keeps track of the state; the client
//			does the playing and lines tracks up to the beat (init_0240_cl_dbg_music_tracks.cpp).
//			The events are sent inside the server's own process, so remote players hear nothing.
//
//=============================================================================//

#include "cbase.h"
#include "SoundEmitterSystem/isoundemittersystembase.h"
#include "engine/IEngineSound.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static ConVar sv_dbg_music_tracks( "sv_dbg_music_tracks", "0", 0 );

enum MusicTrackState_t
{
	TRACK_STOPPED = 0,
	TRACK_PLAYING,
	TRACK_FADING,
};

class CMusicTrack : public CBaseEntity
{
public:
	DECLARE_CLASS( CMusicTrack, CBaseEntity );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CMusicTrack() :
		m_nTrackState( TRACK_STOPPED ),
		m_flStateEntered( FLT_MAX ),
		m_flStateDone( FLT_MAX ),
		m_flTrackDuration( FLT_MAX ),
		m_bRegistered( false )
	{
	}

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual void Activate( void );
	virtual void OnSave( IEntitySaveUtils *pUtils );
	virtual void OnRestore( void );

	void InputPlay( inputdata_t &inputdata );
	void InputNext( inputdata_t &inputdata );
	void InputFade( inputdata_t &inputdata );

	void TrackThink( void );

private:
	int m_nTrackState;
	float m_flStateEntered;
	float m_flStateDone;
	float m_flTrackDuration;
	string_t m_strNextTrackEntity;
	string_t m_TrackScriptSound;
	EHANDLE m_hNextTrack;
	bool m_bRegistered;
};

BEGIN_DATADESC( CMusicTrack )
	DEFINE_KEYFIELD( m_TrackScriptSound, FIELD_SOUNDNAME, "track_script_sound" ),
	DEFINE_KEYFIELD( m_strNextTrackEntity, FIELD_STRING, "next_track_entity" ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Play", InputPlay ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Next", InputNext ),
	DEFINE_INPUTFUNC( FIELD_VOID, "Fade", InputFade ),
	DEFINE_FIELD( m_nTrackState, FIELD_INTEGER ),
	DEFINE_FIELD( m_flStateEntered, FIELD_TIME ),
	DEFINE_FIELD( m_flStateDone, FIELD_TIME ),
	DEFINE_FUNCTION( TrackThink ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CMusicTrack, DT_MusicTrack )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( music_track, CMusicTrack );

void CMusicTrack::InputFade( inputdata_t &inputdata )
{
	if ( sv_dbg_music_tracks.GetBool() )
	{
		ConColorMsg( Color( 255, 255, 255, 255 ), "Fading out music track %s\n", STRING( GetEntityName() ) );
	}

	if ( m_TrackScriptSound == NULL_STRING )
		return;

	CSoundParameters params;
	GetParametersForSound( STRING( m_TrackScriptSound ), params, NULL );

	m_nTrackState = TRACK_FADING;
	m_flStateEntered = gpGlobals->curtime;
	m_flStateDone = m_flStateEntered + params.fadetime;	// "fadetime" in the sound script

	IGameEvent *event = gameeventmanager->CreateEvent( "music_track_fade" );
	event->SetString( "soundscriptname", STRING( m_TrackScriptSound ) );
	gameeventmanager->FireEventClientSide( event );
}

void CMusicTrack::Precache( void )
{
	PrecacheScriptSound( STRING( m_TrackScriptSound ) );
}

void CMusicTrack::Spawn( void )
{
	Precache();
	BaseClass::Spawn();

	SetThink( &CMusicTrack::TrackThink );
	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
}

void CMusicTrack::OnSave( IEntitySaveUtils *pUtils )
{
	m_strNextTrackEntity = m_hNextTrack ? m_hNextTrack->GetEntityName() : NULL_STRING;

	BaseClass::OnSave( pUtils );
}

void CMusicTrack::Activate( void )
{
	BaseClass::Activate();

	if ( m_TrackScriptSound != NULL_STRING )
	{
		CSoundParameters params;
		GetParametersForSound( STRING( m_TrackScriptSound ), params, NULL );
		m_flTrackDuration = enginesound->GetSoundDuration( params.soundname );
	}

	if ( m_strNextTrackEntity != NULL_STRING )
	{
		m_hNextTrack = gEntList.FindEntityByName( NULL, m_strNextTrackEntity );
	}
}

void CMusicTrack::InputPlay( inputdata_t &inputdata )
{
	if ( sv_dbg_music_tracks.GetBool() )
	{
		ConColorMsg( Color( 255, 255, 255, 255 ), "Playing music track %s\n", STRING( GetEntityName() ) );
	}

	if ( m_nTrackState == TRACK_PLAYING )
		return;

	IGameEvent *event = gameeventmanager->CreateEvent( "music_track_play" );
	event->SetString( "soundscriptname", STRING( m_TrackScriptSound ) );
	gameeventmanager->FireEventClientSide( event );

	m_nTrackState = TRACK_PLAYING;
	m_flStateEntered = gpGlobals->curtime;

	if ( !m_hNextTrack.IsValid() )
	{
		m_flStateDone = gpGlobals->curtime + m_flTrackDuration;
	}
	else
	{
		// A track with a "next_track_entity" never counts as finished, so Play does nothing until it is faded.
		m_flStateDone = FLT_MAX;
	}
}

void CMusicTrack::TrackThink( void )
{
	if ( !m_bRegistered )
	{
		IGameEvent *event = gameeventmanager->CreateEvent( "music_track_register" );
		event->SetString( "soundscriptname", STRING( m_TrackScriptSound ) );
		gameeventmanager->FireEventClientSide( event );

		inputdata_t inputdata;
		switch ( m_nTrackState )
		{
		case TRACK_PLAYING:
			InputPlay( inputdata );
			break;
		case TRACK_FADING:
			InputFade( inputdata );
			break;
		}

		m_bRegistered = true;
	}

	switch ( m_nTrackState )
	{
	case TRACK_FADING:
		if ( gpGlobals->curtime >= m_flStateDone )
		{
			m_nTrackState = TRACK_STOPPED;
			m_flStateEntered = gpGlobals->curtime;
			m_flStateDone = FLT_MAX;
		}
		break;

	case TRACK_PLAYING:
		if ( gpGlobals->curtime >= m_flStateDone )
		{
			m_nTrackState = TRACK_STOPPED;
			m_flStateEntered = gpGlobals->curtime;
			m_flStateDone = FLT_MAX;
		}
		break;
	}

	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
}

// Starts next_track_entity and fades this one. It has to be sent; nothing moves on by itself.
void CMusicTrack::InputNext( inputdata_t &inputdata )
{
	inputdata_t data;

	if ( m_hNextTrack.IsValid() )
	{
		if ( sv_dbg_music_tracks.GetBool() )
		{
			ConColorMsg( Color( 255, 255, 255, 255 ), "Moving on to next track %s\n", m_hNextTrack->GetEntityName() );
		}

		static_cast< CMusicTrack * >( m_hNextTrack.Get() )->InputPlay( data );
	}
	else
	{
		Warning( "Next() called on music track %s which has no next entity defined.\n", GetEntityName() );
	}

	InputFade( data );
}

void CMusicTrack::OnRestore( void )
{
	BaseClass::OnRestore();

	if ( m_strNextTrackEntity != NULL_STRING )
	{
		m_hNextTrack = gEntList.FindEntityByName( NULL, m_strNextTrackEntity );
	}
	else
	{
		m_hNextTrack = NULL;
	}

	if ( !m_hNextTrack.IsValid() && gpGlobals->curtime >= m_flStateDone )
	{
		m_nTrackState = TRACK_STOPPED;
		m_flStateEntered = gpGlobals->curtime;
		m_flStateDone = FLT_MAX;
	}

	SetThink( &CMusicTrack::TrackThink );
	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
}
