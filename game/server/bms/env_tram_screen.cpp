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
#include "env_tram_screen.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// func_bm_tracktrain.cpp (bms-cb-weapons3) has no header yet.
class CBMS_FuncTrackTrain : public CFuncTrackTrain
{
public:
	DECLARE_CLASS( CBMS_FuncTrackTrain, CFuncTrackTrain );

	virtual bool OnControls( CBaseEntity *pControls );

	EHANDLE m_hTramScreenListener;
};

ConVar sv_tram_allow_mouse_input( "sv_tram_allow_mouse_input", "0", FCVAR_ARCHIVE );

//-----------------------------------------------------------------------------
// Purpose: 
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

		g_EventQueue.AddEvent( this, "attachscreen", Max( gpGlobals->frametime, 1.0f ), this, this );
	}

	virtual void UpdateOnRemove()
	{
		BaseClass::UpdateOnRemove();
	}

	virtual void FireGameEvent( IGameEvent *event )
	{
		if ( !m_pFuncTrain )
			return;

		if ( strcmp( event->GetName(), "tram_accelerate" ) )
			return;

		if ( event->GetInt( "entindex", -1 ) != entindex() )
			return;

		float flSpeed;
		switch ( event->GetInt( "level", 1 ) )
		{
		case 2:
			flSpeed = m_pFuncTrain->GetMaxSpeed() * 0.33;
			break;
		case 3:
			flSpeed = m_pFuncTrain->GetMaxSpeed() * 0.66;
			break;
		case 4:
			flSpeed = m_pFuncTrain->GetMaxSpeed();
			break;
		case 5:
			if ( m_pFuncTrain->HasSpawnFlags( SF_TRACKTRAIN_FORWARDONLY ) )
				flSpeed = 0.0f;
			else
				flSpeed = -m_pFuncTrain->GetMaxSpeed() * 0.33;
			break;
		default:
			flSpeed = 0.0f;
			break;
		}

		variant_t value;
		value.SetFloat( flSpeed / m_pFuncTrain->GetMaxSpeed() );

		CBMS_FuncTrackTrain *pTrain = NULL;
		if ( pTrain->GetTrainVelocityType() == TrainVelocity_LinearBlend )
		{
			m_pFuncTrain->AcceptInput( "SetSpeedDirAccel", this, this, value, 0 );
		}
		else
		{
			m_pFuncTrain->AcceptInput( "SetSpeedDir", this, this, value, 0 );
		}
	}

	virtual void OnControlChangeState( bool bEnabled )
	{
		SetAcceptsInput( bEnabled && sv_tram_allow_mouse_input.GetBool() );
	}

	virtual bool OnTramControls( CBaseEntity *pActivator )
	{
		if ( !pActivator )
			return false;

		CBasePlayer *pPlayer = dynamic_cast< CBasePlayer * >( pActivator );
		if ( !pPlayer )
			return false;

		if ( !m_hTrainProp )
			return false;

		int nAttachment = m_hTrainProp->LookupAttachment( "light" );

		Vector vecLight;
		m_hTrainProp->GetAttachment( nAttachment, vecLight );

		return ( vecLight - pPlayer->GetAbsOrigin() ).Length() < 56.0f;
	}

	void InputAttachScreenToPropTrain( inputdata_t &inputdata )
	{
		m_hTrainProp = dynamic_cast< CBaseAnimating * >( gEntList.FindEntityByName( NULL, STRING( m_strPropName ), this ) );
		m_pFuncTrain = dynamic_cast< CBMS_FuncTrackTrain * >( gEntList.FindEntityByName( NULL, STRING( m_strFuncTrain ), this ) );

		if ( !m_hTrainProp || !m_pFuncTrain )
			return;

		int nLLAttachmentIndex = m_hTrainProp->LookupAttachment( "vgui_ll" );
		int nURAttachmentIndex = m_hTrainProp->LookupAttachment( "vgui_ur" );
		if ( nURAttachmentIndex <= 0 || nLLAttachmentIndex <= 0 )
		{
			AssertMsg1( false, "Tram prop %s has no vgui_ll/vgui_ur attachments!\n", STRING( m_hTrainProp->GetModelName() ) );
			return;
		}

		matrix3x4_t	panelToWorld;
		m_hTrainProp->GetAttachment( nLLAttachmentIndex, panelToWorld );

		matrix3x4_t	worldToPanel;
		MatrixInvert( panelToWorld, worldToPanel );

		// Now get the upper right position + transform into panel space
		Vector ur;
		m_hTrainProp->GetAttachment( nURAttachmentIndex, panelToWorld );
		MatrixGetColumn( panelToWorld, 3, ur );

		Vector urlocal;
		VectorTransform( ur, worldToPanel, urlocal );

		SetActualSize( urlocal.x, urlocal.y );
		SetActive( true );
		SetTransparency( true );
		SetOverlayMaterial( "engine/writez" );
		SetPanelName( "tram_control_screen" );

		FollowEntity( m_hTrainProp );
		SetOwnerEntity( m_hTrainProp );
		SetAttachmentIndex( nLLAttachmentIndex );

		OnControlChangeState( !m_pFuncTrain->HasSpawnFlags( SF_TRACKTRAIN_NOCONTROL ) );

		m_pFuncTrain->m_hTramScreenListener = this;
		m_hTrainProp->SetCollisionGroup( COLLISION_GROUP_PASSABLE_DOOR );
	}

private:
	string_t							m_strFuncTrain;
	string_t							m_strPropName;
	CHandle< CBaseAnimating >			m_hTrainProp;
	CNetworkHandle( CBMS_FuncTrackTrain, m_pFuncTrain );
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

// Retail layout (server_srv.so 26713286: factory, KeyValue, InputAttachScreenToPropTrain)
class CTramScreenLayoutCheck
{
	static_assert( sizeof( CTramScreen ) == 0x3a8, "" );
	static_assert( offsetof( CBMS_FuncTrackTrain, m_hTramScreenListener ) == 0x440, "" );
};
