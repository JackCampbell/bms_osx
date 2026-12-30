//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: env_doppler_emitter: looping sound whose pitch follows the doppler shift towards the player.
//			It starts silent: send TurnOn. In multiplayer the pitch and volume never change.
//
//=============================================================================//

#include "cbase.h"
#include "soundenvelope.h"
#include "ai_utils.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define DOPPLER_SPEED_OF_SOUND	13049.0f				// units per second

class CEnv_Doppler_Emitter : public CBaseEntity
{
public:
	DECLARE_CLASS( CEnv_Doppler_Emitter, CBaseEntity );
	DECLARE_DATADESC();

	CEnv_Doppler_Emitter() : m_flPitch( 100.0f ), m_flVolume( 1.0f ), m_flDistance( 8016.0f ) { }

	virtual void Spawn( void );
	virtual void Precache( void );
	virtual void UpdateOnRemove( void );

	void InputTurnOn( inputdata_t &inputdata );
	void InputTurnOff( inputdata_t &inputdata );

	void UpdateDopplerEffect( void );

private:
	float m_flPitch;
	float m_flVolume;
	float m_flDistance;
	string_t m_iszSoundName;
	CSoundPatch *m_pSoundPatch;
};

BEGIN_DATADESC( CEnv_Doppler_Emitter )
	DEFINE_KEYFIELD( m_iszSoundName, FIELD_STRING, "soundname" ),
	// In singleplayer "pitch" and "volume" are replaced by the first update right after TurnOn.
	DEFINE_KEYFIELD( m_flPitch, FIELD_FLOAT, "pitch" ),
	DEFINE_KEYFIELD( m_flVolume, FIELD_FLOAT, "volume" ),
	DEFINE_KEYFIELD( m_flDistance, FIELD_FLOAT, "distance" ),	// units at which it is silent, default 8016
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOn", InputTurnOn ),
	DEFINE_INPUTFUNC( FIELD_VOID, "TurnOff", InputTurnOff ),
	DEFINE_FUNCTION( UpdateDopplerEffect ),
	DEFINE_SOUNDPATCH( m_pSoundPatch ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_doppler_emitter, CEnv_Doppler_Emitter );

void CEnv_Doppler_Emitter::Precache( void )
{
	PrecacheScriptSound( STRING( m_iszSoundName ) );
}

void CEnv_Doppler_Emitter::InputTurnOff( inputdata_t &inputdata )
{
	if ( m_pSoundPatch )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pSoundPatch );
		m_pSoundPatch = NULL;
	}
}

void CEnv_Doppler_Emitter::UpdateDopplerEffect( void )
{
	if ( !m_pSoundPatch )
		return;

	CBasePlayer *pPlayer = AI_GetSinglePlayer();
	if ( pPlayer )
	{
		Vector vecToPlayer = pPlayer->GetAbsOrigin() - GetAbsOrigin();
		float flDistance = VectorNormalize( vecToPlayer );

		// Full volume at the emitter, falling in a straight line to nothing at "distance".
		float flVolume = 1.0f - clamp( flDistance / m_flDistance, 0.0f, 1.0f );

#ifdef BMS_WIN32_SERVER
		float flListener = DotProduct( vecToPlayer, pPlayer->GetAbsVelocity() );
		float flSource = DotProduct( GetAbsVelocity(), vecToPlayer );
		float flPitch = clamp( (float)( (double)( DOPPLER_SPEED_OF_SOUND - flListener ) / ( DOPPLER_SPEED_OF_SOUND - flSource ) ) * 100.0f, 50.0f, 250.0f );
#else
		float flListener = DOPPLER_SPEED_OF_SOUND - DotProduct( pPlayer->GetAbsVelocity(), vecToPlayer );
		float flSource = DOPPLER_SPEED_OF_SOUND - DotProduct( vecToPlayer, GetAbsVelocity() );
		float flPitch = clamp( flListener / flSource * 100.0f, 50.0f, 250.0f );
#endif

		CSoundEnvelopeController::GetController().SoundChangePitch( m_pSoundPatch, flPitch, 0 );
		CSoundEnvelopeController::GetController().SoundChangeVolume( m_pSoundPatch, flVolume, 0 );
	}

	SetNextThink( gpGlobals->curtime + TICK_INTERVAL );
}

void CEnv_Doppler_Emitter::Spawn( void )
{
	BaseClass::Spawn();

	SetSolid( SOLID_NONE );
	SetCollisionGroup( COLLISION_GROUP_NONE );
	SetSolidFlags( FSOLID_NOT_SOLID );
	SetMoveType( MOVETYPE_NONE );
	AddEFlags( EFL_FORCE_CHECK_TRANSMIT | EFL_DIRTY_ABSTRANSFORM );
	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );

	SetThink( &CEnv_Doppler_Emitter::UpdateDopplerEffect );
}

void CEnv_Doppler_Emitter::InputTurnOn( inputdata_t &inputdata )
{
	if ( !m_pSoundPatch )
	{
		CPASAttenuationFilter filter( this, STRING( m_iszSoundName ) );
		m_pSoundPatch = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), STRING( m_iszSoundName ) );
		if ( m_pSoundPatch )
		{
			CSoundEnvelopeController::GetController().Play( m_pSoundPatch, m_flVolume, m_flPitch );
			SetNextThink( gpGlobals->curtime );
		}
	}
}

void CEnv_Doppler_Emitter::UpdateOnRemove( void )
{
	if ( m_pSoundPatch )
	{
		CSoundEnvelopeController::GetController().SoundDestroy( m_pSoundPatch );
		m_pSoundPatch = NULL;
	}

	BaseClass::UpdateOnRemove();
}
