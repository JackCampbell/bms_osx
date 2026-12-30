//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The tram's control screen: a vgui screen attached to the tram prop
//			that drives the func_tracktrain from "tram_accelerate" events.
//
//=============================================================================//

#include "cbase.h"
#include "vguiscreen.h"
#include "trains.h"
#include "GameEventListener.h"
#include "particle_parse.h"
#include "eventqueue.h"
#include "func_bm_tracktrain.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar sv_tram_allow_mouse_input( "sv_tram_allow_mouse_input", "0", FCVAR_ARCHIVE );	// 0 = the screen is display only

//-----------------------------------------------------------------------------
// Purpose: Spawned by prop_train_apprehension (prop_trains.cpp), not placed by mappers.
//-----------------------------------------------------------------------------
class CTramScreen : public CVGuiScreen, public CGameEventListener, public CTramScreenListener
{
public:
	DECLARE_CLASS( CTramScreen, CVGuiScreen );
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CTramScreen()
	{
		SetPanelName( "TramPanel" );
		ListenForGameEvent( "tram_accelerate" );
	}

	virtual bool KeyValue( const char *szKeyName, const char *szValue )
	{
		if ( FStrEq( szKeyName, "functrainname" ) )
		{
			m_strFuncTrain = AllocPooledString( szValue );
			return true;
		}

		if ( FStrEq( szKeyName, "propname" ) )
		{
			m_strPropName = AllocPooledString( szValue );
			return true;
		}

		return BaseClass::KeyValue( szKeyName, szValue );
	}

	virtual void Precache()
	{
		PrecacheParticleSystem( "flashlight_particles" );
		PrecacheParticleSystem( "tram_light_particles" );

		BaseClass::Precache();
	}

	virtual void Spawn()
	{
		Precache();

		BaseClass::Spawn();

		g_EventQueue.AddEvent( this, "attachscreen", max( gpGlobals->frametime, 1.0f ), this, this );
	}

	virtual void UpdateOnRemove()
	{
		BaseClass::UpdateOnRemove();
	}

	// 1 stop, 2 to 4 forward at 33, 66 and 100 percent, 5 reverse at 33 percent.
	float GetSpeedForLevel( int nLevel )
	{
		switch ( nLevel )
		{
		case 5:
			if ( !m_pFuncTrain.Get()->HasSpawnFlags( SF_TRACKTRAIN_FORWARDONLY ) )
				return -m_pFuncTrain.Get()->GetMaxSpeed() * 0.33;
			break;
		case 2:
			return m_pFuncTrain.Get()->GetMaxSpeed() * 0.33;
		case 3:
			return m_pFuncTrain.Get()->GetMaxSpeed() * 0.66;
		case 4:
			return m_pFuncTrain.Get()->GetMaxSpeed();
		}

		return 0.0f;
	}

	virtual void FireGameEvent( IGameEvent *event )
	{
		if ( !m_pFuncTrain.Get() )
			return;

		if ( !strcmp( "tram_accelerate", event->GetName() ) )
		{
			if ( entindex() == event->GetInt( "entindex", -1 ) )
			{
				variant_t value;
				value.SetFloat( GetSpeedForLevel( event->GetInt( "level", 1 ) ) / m_pFuncTrain.Get()->GetMaxSpeed() );

				if ( m_pFuncTrain.Get()->GetTrainVelocityType() == TrainVelocity_LinearBlend )
				{
					m_pFuncTrain.Get()->AcceptInput( "SetSpeedDirAccel", this, this, value, 0 );
				}
				else
				{
					m_pFuncTrain.Get()->AcceptInput( "SetSpeedDir", this, this, value, 0 );
				}
			}
		}
	}

	virtual void OnControlChangeState( bool bEnabled )
	{
		SetAcceptsInput( bEnabled && sv_tram_allow_mouse_input.GetBool() );
	}

	virtual bool OnTramControls( CBaseEntity *pActivator )
	{
		CBasePlayer *pPlayer = dynamic_cast< CBasePlayer * >( pActivator );
		if ( pPlayer && m_hTrainProp )
		{
			Vector vecLight;
			m_hTrainProp->GetAttachment( m_hTrainProp->LookupAttachment( "light" ), vecLight );

			// At the controls = feet within 56 units of the "light" attachment.
			if ( ( vecLight - pPlayer->GetAbsOrigin() ).Length() >= 56.0f )
				return false;

			return true;
		}

		return false;
	}

	void InputAttachScreenToPropTrain( inputdata_t &inputdata )
	{
		CBaseEntity *pPropEnt = gEntList.FindEntityByName( NULL, STRING( m_strPropName ), this );
		m_hTrainProp = dynamic_cast< CBaseAnimating * >( pPropEnt );
		CBaseEntity *pTrainEnt = gEntList.FindEntityByName( NULL, STRING( m_strFuncTrain ), this );
		m_pFuncTrain = dynamic_cast< CBMS_FuncTrackTrain * >( pTrainEnt );

		if ( !m_hTrainProp || !m_pFuncTrain.Get() )
			return;

		int nLLAttachmentIndex = m_hTrainProp->LookupAttachment( "vgui_ll" );
		int nURAttachmentIndex = m_hTrainProp->LookupAttachment( "vgui_ur" );
		if ( nLLAttachmentIndex <= 0 || nURAttachmentIndex <= 0 )
		{
			Warning( "WARNING:: Could not create tram screen as %s does not have proper attachments\n", STRING( m_hTrainProp->GetModelName() ) );
			return;
		}

		matrix3x4_t	panelToWorld;
#ifdef BMS_WIN32_SERVER
		// Use the same CHandle::Get helper for both attachments and the ownership calls.
		m_hTrainProp.Get()->GetAttachment( nLLAttachmentIndex, panelToWorld );
#else
		m_hTrainProp->GetAttachment( nLLAttachmentIndex, panelToWorld );
#endif

		matrix3x4_t	worldToPanel;
		MatrixInvert( panelToWorld, worldToPanel );

		// Now get the upper right position + transform into panel space
		Vector ur;
#ifdef BMS_WIN32_SERVER
		m_hTrainProp.Get()->GetAttachment( nURAttachmentIndex, panelToWorld );
#else
		m_hTrainProp->GetAttachment( nURAttachmentIndex, panelToWorld );
#endif
		MatrixGetColumn( panelToWorld, 3, ur );

		Vector urlocal;
		VectorTransform( ur, worldToPanel, urlocal );

		SetActualSize( urlocal.x, urlocal.y );
		SetActive( true );
		SetTransparency( true );
		SetOverlayMaterial( "engine/writez" );
		SetPanelName( "tram_control_screen" );

#ifdef BMS_WIN32_SERVER
		FollowEntity( m_hTrainProp.Get() );
		SetOwnerEntity( m_hTrainProp.Get() );
#else
		FollowEntity( m_hTrainProp );
		SetOwnerEntity( m_hTrainProp );
#endif
		SetAttachmentIndex( nLLAttachmentIndex );

		OnControlChangeState( !m_pFuncTrain.Get()->HasSpawnFlags( SF_TRACKTRAIN_NOCONTROL ) );

		m_pFuncTrain.Get()->m_hTramScreenListener = this;
#ifdef BMS_WIN32_SERVER
		m_hTrainProp.Get()->SetCollisionGroup( COLLISION_GROUP_PASSABLE_DOOR );
#else
		m_hTrainProp->SetCollisionGroup( COLLISION_GROUP_PASSABLE_DOOR );
#endif
	}

private:
	string_t							m_strFuncTrain;
	string_t							m_strPropName;
	CHandle< CBaseAnimating >			m_hTrainProp;
	CNetworkVar( CHandle< CBMS_FuncTrackTrain >, m_pFuncTrain );
};

BEGIN_DATADESC( CTramScreen )
	DEFINE_FIELD( m_strFuncTrain, FIELD_STRING ),
	DEFINE_FIELD( m_strPropName, FIELD_STRING ),
	DEFINE_FIELD( m_pFuncTrain, FIELD_EHANDLE ),
	DEFINE_FIELD( m_hTrainProp, FIELD_EHANDLE ),
	DEFINE_INPUTFUNC( FIELD_VOID, "attachscreen", InputAttachScreenToPropTrain ),
END_DATADESC()

LINK_ENTITY_TO_CLASS( env_tram_screen, CTramScreen );

IMPLEMENT_SERVERCLASS_ST( CTramScreen, DT_TramScreen )
	SendPropEHandle( SENDINFO( m_pFuncTrain ) ),
END_SEND_TABLE()

// 32-bit Linux layout check
class CTramScreenLayoutCheck
{
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	static_assert( sizeof( CTramScreen ) == 0x3a8, "" );
#endif
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	static_assert( offsetof( CBMS_FuncTrackTrain, m_hTramScreenListener ) == 0x440, "" );
#endif
};
