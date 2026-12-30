//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The On A Rail trams: prop_train_awesome and prop_train_apprehension (the yellow one with a
//			control screen). The prop must be parented to a func_tracktrain or it is removed after 1 s.
//			It overrides that train's velocity type, acceleration and sounds. Its light is red when
//			disabled, yellow when standing still, green when moving.
//
//=============================================================================//

#include "cbase.h"
#include "props.h"
#include "trains.h"
#include "Sprite.h"
#include "newlights.h"
#include "particle_parse.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Singleplayer only, and the driver has to be more than 128 units away.
ConVar bm_sv_train_stop_owner_falloff( "sv_train_stop_owner_falloff", "1", FCVAR_DEVELOPMENTONLY, "Stops the train if the player jumps off" );
ConVar bm_sv_train_light_intensity( "bm_sv_train_light_intensity", "2000", 0, "" );	// shipped: 32 (skill.cfg)
ConVar bm_sv_train_light_radius( "bm_sv_train_light_radius", "128", 0, "" );	// shipped: 64 units

//-----------------------------------------------------------------------------
// Purpose: Base train prop
//-----------------------------------------------------------------------------
class CBasePropTrain : public CDynamicProp
{
public:
	DECLARE_CLASS( CBasePropTrain, CDynamicProp );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CBasePropTrain()
	{
		m_pPointL = NULL;
		m_bTrainDisabled = false;
	}

	virtual void Spawn()
	{
		Precache();

		m_hTrain = NULL;

		BaseClass::Spawn();

		SetThink( &CBasePropTrain::TrainThink );
		SetNextThink( gpGlobals->curtime + 1.0f );

		if ( !m_pPointL )
		{
			m_pPointL = (CNewLightPoint *)CreateEntityByName( "newlight_point" );
			m_pPointL->SetParent( this, LookupAttachment( "light" ) );
			m_pPointL->SetLocalOrigin( vec3_origin );
			m_pPointL->m_tLightType = 2;
			m_pPointL->m_iStyle = 6;
			m_pPointL->m_tColor.SetR( 255 );
			m_pPointL->m_tColor.SetG( 255 );
			m_pPointL->m_tColor.SetB( 255 );
			m_pPointL->m_tColor.SetA( 255 );
			m_pPointL->m_fRange = bm_sv_train_light_radius.GetFloat();
			m_pPointL->m_fIntensity = bm_sv_train_light_intensity.GetFloat();
			m_pPointL->m_bEnabled = false;
		}
	}

	virtual void Precache()
	{
		PrecacheMaterial( "sprites/glow1.vmt" );
		PrecacheParticleSystem( "TramSparks" );

		PrecacheScriptSound( "OarTram.PowerLoop" );
		PrecacheScriptSound( "OarTram.PowerDown" );
		PrecacheScriptSound( "OarTram.Move" );
		PrecacheScriptSound( "OarTram.Stop" );
		PrecacheScriptSound( "OarTram.EmergencyStop" );

		BaseClass::Precache();
	}

	virtual int ObjectCaps()
	{
		int caps = BaseClass::ObjectCaps() & ~FCAP_DIRECTIONAL_USE;
		return caps | FCAP_IMPULSE_USE;
	}

	virtual void UpdateOnRemove()
	{
		UTIL_Remove( m_hNotificationLight );

		BaseClass::UpdateOnRemove();
	}

	virtual void PopulatePoseParameters()
	{
		const char *pszAttachment = NotificationLightAttachment();
		if ( pszAttachment && pszAttachment[0] )
		{
			m_iNotificationLightAttachment = LookupAttachment( pszAttachment );
		}
		else
		{
			m_iNotificationLightAttachment = -1;
		}

		if ( m_pPointL )
		{
			m_pPointL->SetParent( this, LookupAttachment( "light" ) );
			m_pPointL->SetLocalOrigin( vec3_origin );
		}

		BaseClass::PopulatePoseParameters();
	}

	virtual bool OverridePropdata();

	virtual void NotifyPositionChanged( CBaseEntity *pEntity )
	{
		CBaseAnimating *pAnimating = dynamic_cast< CBaseAnimating * >( pEntity );
		if ( pAnimating )
		{
			m_BoneFollowerManager.UpdateBoneFollowers( pAnimating );
		}
	}

	virtual const char *NotificationLightAttachment();
	virtual void TrainRestored();

	void TrainThink()
	{
		SetNextThink( gpGlobals->curtime + gpGlobals->interval_per_tick );

		NewUpdateOnlyColors();

		if ( m_hTrain && !m_hTrain->m_pDriver )
		{
			return;
		}

		if ( !m_hTrain )
		{
			m_hTrain = dynamic_cast< CFuncTrackTrain * >( GetParent() );
			if ( !m_hTrain )
			{
				SetThink( &CBaseEntity::SUB_Remove );
				return;
			}

			TrainRestored();
		}

		UpdateNotificationLight();

		NotifyPositionChanged( GetParent() );

		UpdateEmergencyStop();
	}

	void UpdateEmergencyStop()
	{
		if ( bm_sv_train_stop_owner_falloff.GetBool() && !g_pGameRules->IsMultiplayer() )
		{
			if ( !m_hTrain->m_pDriver )
				return;

			if ( m_hTrain->HasSpawnFlags( SF_TRACKTRAIN_NOCONTROL ) || fabs( m_hTrain->GetCurrentSpeed() ) <= 0.001f )
			{
				m_bEmergencyStopActive = false;
				return;
			}

			if ( fabs( m_hTrain->GetDesiredSpeed() ) <= 0.001f )
				return;

			m_bEmergencyStopActive = false;

			CBaseEntity *pDriver = m_hTrain->m_pDriver;
			if ( pDriver->GetGroundEntity() == m_hTrain )
				return;

			if ( m_hTrain->m_pDriver->GetGroundEntity() == this )
				return;

			const Vector &vecDriverPos = m_hTrain->m_pDriver->GetAbsOrigin();
			if ( vecDriverPos.DistToSqr( GetAbsOrigin() ) <= 128.0f * 128.0f )
				return;

			if ( m_hTrain->GetTrainVelocityType() == TrainVelocity_LinearBlend )
			{
				DispatchParticleEffect( "TramSparks", PATTACH_ABSORIGIN, this );
				m_hTrain->EmitSound( "OarTram.EmergencyStop" );
				m_hTrain->AcceptInput( "SetEmergencyStop", this, this, variant_t(), 0 );
			}
			else
			{
				variant_t value;
				value.SetFloat( 0.0f );
				m_hTrain->AcceptInput( "SetSpeedDir", this, this, value, 0 );
			}

			m_bEmergencyStopActive = true;
		}
	}

	void NewUpdateOnlyColors()
	{
		static Color colorRed( 255, 32, 0, 255 );
		static Color colorGreen( 16, 255, 16, 255 );
		static Color colorYellow( 255, 179, 0, 255 );

		Color color;
		if ( m_bTrainDisabled )
		{
			color = colorRed;
		}
		else if ( m_hTrain && m_hTrain->GetCurrentSpeed() < FLT_EPSILON )
		{
			color = colorYellow;
		}
		else
		{
			color = colorGreen;
		}

		if ( m_hNotificationLight )
		{
			m_hNotificationLight->SetColor( color.r(), color.g(), color.b() );
		}

		if ( m_pPointL )
		{
			m_pPointL->m_tColor.SetR( color.r() );
			m_pPointL->m_tColor.SetG( color.g() );
			m_pPointL->m_tColor.SetB( color.b() );
#ifdef _MSC_VER
			m_pPointL->m_bEnabled = true;
#else
			if ( !m_pPointL->m_bEnabled )
				m_pPointL->m_bEnabled.GetForModify() = true;
#endif
		}
	}

	void CreateNotificationLight()
	{
		m_hNotificationLight = CSprite::SpriteCreate( "sprites/glow1.vmt", vec3_origin, false );
		if ( m_hNotificationLight )
		{
			m_hNotificationLight->SetScale( 0.25f );
			m_hNotificationLight->SetRenderMode( kRenderTransAdd );
			m_hNotificationLight->SetBrightness( 255 );
			m_hNotificationLight->m_nRenderFX = kRenderFxNoDissipation;
			m_hNotificationLight->SetAttachment( this, m_iNotificationLightAttachment );
			m_hNotificationLight->SetGlowProxySize( 16.0f );
		}

		NewUpdateOnlyColors();
	}

#ifdef _MSC_VER
	void UpdateNotificationLightScale( const Vector &vecPos )
#else
	FORCEINLINE void UpdateNotificationLightScale( const Vector &vecPos )
#endif
	{
		Vector vecLight;
		QAngle angLight;
		GetAttachment( m_iNotificationLightAttachment, vecLight, angLight );

		float flScale = RemapValClamped( ( vecPos - vecLight ).LengthSqr(), 0.0f, 256.0f * 256.0f, 0.05f, 0.2f );
		m_hNotificationLight->SetScale( flScale );
	}

#ifdef _MSC_VER
	void UpdateNotificationLight()
#else
	FORCEINLINE void UpdateNotificationLight()
#endif
	{
		if ( m_iNotificationLightAttachment < 0 )
			return;

		if ( !m_hNotificationLight )
		{
			CreateNotificationLight();
			if ( !m_hNotificationLight )
			{
				m_iNotificationLightAttachment = -1;
				return;
			}
		}

		if ( !m_hTrain->m_pDriver )
		{
			if ( !g_pGameRules->IsMultiplayer() )
			{
				CBasePlayer *pPlayer = UTIL_GetLocalPlayer();
				if ( pPlayer )
				{
					UpdateNotificationLightScale( pPlayer->GetAbsOrigin() );
				}
			}
		}
		else
		{
			CBaseEntity *pDriver = m_hTrain->m_pDriver;
			UpdateNotificationLightScale( pDriver->GetAbsOrigin() );

			static Color colorRed( 255, 32, 0, 255 );
			static Color colorGreen( 16, 255, 16, 255 );
			static Color colorYellow( 255, 179, 0, 255 );

			Color color;
			if ( m_hTrain->HasSpawnFlags( SF_TRACKTRAIN_NOCONTROL ) || m_bTrainDisabled || m_hTrain->GetMaxSpeed() <= 0.0f )
			{
				color = colorRed;
			}
			else if ( m_bEmergencyStopActive || m_hTrain->GetCurrentSpeed() < FLT_EPSILON )
			{
				color = colorYellow;
			}
			else
			{
				color = colorGreen;
			}

			m_hNotificationLight->SetColor( color.r(), color.g(), color.b() );

			if ( m_pPointL )
			{
				m_pPointL->m_tColor.SetR( color.r() );
				m_pPointL->m_tColor.SetG( color.g() );
				m_pPointL->m_tColor.SetB( color.b() );
#ifdef _MSC_VER
				m_pPointL->m_bEnabled = true;
#else
				if ( !m_pPointL->m_bEnabled )
					m_pPointL->m_bEnabled.GetForModify() = true;
#endif
			}
		}
	}

	// Off its train it is swapped for a prop_physics that keeps the train's speed.
	void InputClearParent( inputdata_t &inputdata )
	{
		if ( GetParent() && m_hTrain == GetParent() )
		{
			CPhysicsProp *pProp = dynamic_cast< CPhysicsProp * >( CreateEntityByName( "prop_physics" ) );
			if ( pProp )
			{
				pProp->SetModelName( GetModelName() );
				pProp->SetAbsAngles( GetAbsAngles() );
				pProp->SetAbsOrigin( GetAbsOrigin() );
				pProp->Precache();
				DispatchSpawn( pProp );
				pProp->Activate();
				PhysDisableEntityCollisions( pProp, m_hTrain );
				pProp->SetAbsVelocity( m_hTrain->GetAbsVelocity() );
			}

			SetThink( NULL );
			UTIL_Remove( this );
		}

		BaseClass::InputClearParent( inputdata );
	}

	void InputMesaTrainOFF( inputdata_t &inputdata );
	void InputMesaTrainON( inputdata_t &inputdata );

	CHandle< CFuncTrackTrain >	m_hTrain;
	CHandle< CSprite >	m_hNotificationLight;
	int			m_iNotificationLightAttachment;
	bool		m_bEmergencyStopActive;
	bool		m_bTrainDisabled;
	CNewLightPoint	*m_pPointL;
};

//-----------------------------------------------------------------------------
// Purpose: The awesome tram
//-----------------------------------------------------------------------------
class COAR_Awesome_Train : public CBasePropTrain
{
public:
	DECLARE_CLASS( COAR_Awesome_Train, CBasePropTrain );
	DECLARE_SERVERCLASS();

	virtual void Spawn()
	{
		SetModelName( AllocPooledString( "models/props_vehicles/oar_awesome_tram.mdl" ) );

		BaseClass::Spawn();
	}

	virtual const char *NotificationLightAttachment();
};

//-----------------------------------------------------------------------------
// Purpose: The yellow tram with the screen
//-----------------------------------------------------------------------------
class COAR_Yellow_Apprehension : public CBasePropTrain
{
public:
	DECLARE_CLASS( COAR_Yellow_Apprehension, CBasePropTrain );
	DECLARE_DATADESC();

	virtual void Spawn()
	{
		SetModelName( AllocPooledString( "models/props_vehicles/oar_tram.mdl" ) );

		BaseClass::Spawn();
	}

	virtual void TrainRestored()
	{
		inputdata_t inputdata;
		InputRestoreScreen( inputdata );

#ifdef _MSC_VER
		BaseClass::TrainRestored();
#else
		m_hTrain->KeyValue( "velocitytype", "1" );
		m_hTrain->KeyValue( "ManualAccelSpeed", "200" );
		m_hTrain->KeyValue( "ManualDecelSpeed", "200" );
		m_hTrain->KeyValue( "MoveSound", "OarTram.Move" );
		m_hTrain->KeyValue( "StopSound", "OarTram.Stop" );
#endif
	}

	void InputKillScreen( inputdata_t &inputdata )
	{
		if ( m_pScreen )
		{
			EmitSound( "OarTram.PowerDown" );
			UTIL_Remove( m_pScreen );
		}
	}

	void InputRestoreScreen( inputdata_t &inputdata )
	{
		if ( !m_pScreen )
		{
			EmitSound( "OarTram.PowerLoop" );

			m_pScreen = CBaseEntity::CreateNoSpawn( "env_tram_screen", GetAbsOrigin(), GetAbsAngles(), this );
			if ( m_pScreen )
			{
				m_pScreen->KeyValue( "functrainname", STRING( m_hTrain->GetEntityName() ) );
				m_pScreen->KeyValue( "propname", STRING( GetEntityName() ) );
				m_pScreen->Spawn();
			}
		}
	}

	EHANDLE		m_pScreen;
};

BEGIN_DATADESC( CBasePropTrain )
	DEFINE_FIELD( m_bEmergencyStopActive, FIELD_BOOLEAN ),
	// Only turns the light red. To stop the player driving, use DisableControls on the func_tracktrain.
	DEFINE_KEYFIELD( m_bTrainDisabled, FIELD_BOOLEAN, "bTrainDisabled" ),
	DEFINE_FIELD( m_hNotificationLight, FIELD_EHANDLE ),
	DEFINE_FIELD( m_pPointL, FIELD_CLASSPTR ),
	DEFINE_THINKFUNC( TrainThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ClearParent", InputClearParent ),
	// The inputs really are called "InputMesaTrainOFF" and "InputMesaTrainON". They set bTrainDisabled.
	DEFINE_INPUTFUNC( FIELD_VOID, "InputMesaTrainOFF", InputMesaTrainOFF ),
	DEFINE_INPUTFUNC( FIELD_VOID, "InputMesaTrainON", InputMesaTrainON ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CBasePropTrain, DT_BasePropTrain )
END_SEND_TABLE()

IMPLEMENT_SERVERCLASS_ST( COAR_Awesome_Train, DT_OAR_Awesome_Train )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( prop_train_awesome, COAR_Awesome_Train );

BEGIN_DATADESC( COAR_Yellow_Apprehension )
	DEFINE_FIELD( m_pScreen, FIELD_EHANDLE ),
	DEFINE_INPUTFUNC( FIELD_VOID, "KillScreen", InputKillScreen ),
	DEFINE_INPUTFUNC( FIELD_VOID, "RestoreScreen", InputRestoreScreen ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( prop_train_apprehension, COAR_Yellow_Apprehension );

bool CBasePropTrain::OverridePropdata()
{
	return true;
}

const char *CBasePropTrain::NotificationLightAttachment()
{
	return NULL;
}

void CBasePropTrain::TrainRestored()
{
	m_hTrain->KeyValue( "velocitytype", "1" );
	// units per second per second
	m_hTrain->KeyValue( "ManualAccelSpeed", "200" );
	m_hTrain->KeyValue( "ManualDecelSpeed", "200" );
	m_hTrain->KeyValue( "MoveSound", "OarTram.Move" );
	m_hTrain->KeyValue( "StopSound", "OarTram.Stop" );
}

void CBasePropTrain::InputMesaTrainOFF( inputdata_t &inputdata )
{
	m_bTrainDisabled = true;
}

void CBasePropTrain::InputMesaTrainON( inputdata_t &inputdata )
{
	m_bTrainDisabled = false;
}

const char *COAR_Awesome_Train::NotificationLightAttachment()
{
	return "light";
}
