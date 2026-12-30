//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Hornet on the client: trail, beam and buzz. Flight and damage are in the server's grenade_hornet.cpp.
//
//=============================================================================//

#include "cbase.h"
#include "bms_basedetenator.h"
#include "particles_new.h"
#include "soundenvelope.h"
#include "itempents.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_Grenade_Hornet : public C_BlackMesaBaseProjectile
{
public:
	DECLARE_CLASS( C_Grenade_Hornet, C_BlackMesaBaseProjectile );
	DECLARE_CLIENTCLASS();

	C_Grenade_Hornet()
	{
		m_pSound = NULL;
	}

	virtual ~C_Grenade_Hornet()
	{
		StopEffects();
	}

	virtual void ClientThink( void );
	virtual void OnDataChanged( DataUpdateType_t updateType );
	virtual void UpdateOnRemove( void );

private:
	const Vector &GetTrailColor( void ) const
	{
		// The server picks one of the two at random for each hornet. It has no other meaning.
		static Vector s_vecRedColor( 255.0f, 95.625f, 47.8125f );
		static Vector s_vecColor( 255.0f, 127.5f, 63.75f );
		return m_bRedHornet ? s_vecRedColor : s_vecColor;
	}

	void StartBuzzSound( void )
	{
		CPASAttenuationFilter filter( this );
		if ( !m_pSound )
		{
			m_pSound = CSoundEnvelopeController::GetController().SoundCreate( filter, entindex(), "weapon_hivehand.Buzz" );
			CSoundEnvelopeController::GetController().Play( m_pSound, 0.0f, 100 );
			CSoundEnvelopeController::GetController().SoundChangeVolume( m_pSound, 1.0f, 0.3f );
		}
	}

	FORCEINLINE void StopEffects( void )
	{
		if ( m_pSound )
		{
			CSoundEnvelopeController::GetController().SoundDestroy( m_pSound );
			m_pSound = NULL;
		}

		if ( m_pTrail )
		{
			m_pTrail->StopEmission();
			m_pTrail->SetControlPointEntity( 0, NULL );
			m_pTrail->SetControlPointEntity( 1, NULL );
			m_pTrail = NULL;
		}
	}

	CNewParticleEffect *m_pTrail;
	CSoundPatch *m_pSound;
	bool m_bRedHornet;
	Vector m_vecLastOrigin;
};

IMPLEMENT_CLIENTCLASS_DT( C_Grenade_Hornet, DT_Grenade_Hornet, CGrenade_Hornet )
	RecvPropBool( RECVINFO( m_bRedHornet ) ),
END_RECV_TABLE()

void C_Grenade_Hornet::ClientThink( void )
{
	// The server does not send its angles, so it is turned to face the way it moved
	Vector vecDir = GetAbsOrigin() - m_vecLastOrigin;
	if ( vecDir.NormalizeInPlace() > 0.01f )
	{
		vecDir.NormalizeInPlace();

		QAngle angles;
		VectorAngles( vecDir, angles );
		SetAbsAngles( angles );
		m_vecLastOrigin = GetAbsOrigin();
	}

	if ( m_pTrail )
	{
		Vector vecForward, vecRight, vecUp;
		AngleVectors( GetAbsAngles(), &vecForward, &vecRight, &vecUp );
		m_pTrail->SetControlPoint( 0, GetAbsOrigin() );
		m_pTrail->SetControlPointOrientation( 0, vecForward, vecRight, vecUp );
		m_pTrail->SetControlPoint( 1, GetTrailColor() );
	}
}

void C_Grenade_Hornet::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		if ( !m_pTrail )
		{
			m_pTrail = ParticleProp()->Create( "grenade_hornet_trail_secondary", PATTACH_ABSORIGIN_FOLLOW, 0 );
		}

		const Vector &vecColor = GetTrailColor();
		m_vecLastOrigin = GetAbsOrigin();

		CBroadcastRecipientFilter filter;
		te->BeamFollow( filter, 0.0f, entindex(), modelinfo->GetModelIndex( "sprites/hornettrail.vmt" ), 0, 0.5f, 1.25f, 0.0f, 0.5f, vecColor.x, vecColor.y, vecColor.z, 255.0f );

		StartBuzzSound();

		SetNextClientThink( CLIENT_THINK_ALWAYS );
	}
}

void C_Grenade_Hornet::UpdateOnRemove( void )
{
	C_BaseAnimating::UpdateOnRemove();

	StopEffects();
}
