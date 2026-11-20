//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's client mode and mode manager.
//
//=============================================================================//
#include "cbase.h"
#include "ivmodemanager.h"
#include "clientmode_bmsnormal.h"
#include "panelmetaclassmgr.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iinput.h"
#include "ienginevgui.h"
#include "baseviewport.h"
#include "spectatorgui.h"
#include "viewport_panel_names.h"
#include "c_bms_player.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include <vgui/IInput.h>
#include <vgui_controls/AnimationController.h>
#include <vgui_controls/EditablePanel.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SCREEN_FILE		"scripts/vgui_screens.txt"

// TU 210 (bms-ccl-shared)
extern C_BlackMesaPlayer *GetLocalBlackMesaPlayer();

// TU 282 (scoreboard) and TU 285 (spectator panel): only what this file uses
class CBlackMesaScoreboardDialog : public vgui::EditablePanel, public IViewPortPanel, public CGameEventListener
{
public:
	CBlackMesaScoreboardDialog( IViewPort *pViewPort );
	bool OnMouseWheel( int delta );

	virtual const char *GetName( void );
	virtual void SetData( KeyValues *data );
	virtual void Reset();
	virtual void Update();
	virtual bool NeedsUpdate( void );
	virtual bool HasInputElements( void );
	virtual void ShowPanel( bool bShow );
	virtual vgui::VPANEL GetVPanel( void );
	virtual bool IsVisible();
	virtual void SetParent( vgui::VPANEL parent );
	virtual GameActionSet_t GetPreferredActionSet();
	virtual void FireGameEvent( IGameEvent *event );

private:
	byte	m_Data[0x550 - 0x19c];
};

class CBlackMesaSpectatorGUI : public CSpectatorGUI
{
public:
	CBlackMesaSpectatorGUI( IViewPort *pViewPort );

private:
	byte	m_Data[0x200 - 0x1b0];
};

// game rules state reset on level change (owner unknown)
extern int g_nBmsLevelChangeCount;
extern bool g_bBmsLevelChangeFlag;

// C_BaseCombatWeapon::GetWeaponFov() (retail vtable slot 413) is missing from our headers
FORCEINLINE float BmsGetWeaponFov( C_BlackMesaBaseWeapon *pWeapon )
{
	typedef float ( *GetWeaponFovFn_t )( C_BlackMesaBaseWeapon * );
	return ( *(GetWeaponFovFn_t **)pWeapon )[413]( pWeapon );
}

//-----------------------------------------------------------------------------
// Purpose: this is the viewport that contains all the hud elements
//-----------------------------------------------------------------------------
class CHudViewport : public CBaseViewport
{
private:
	DECLARE_CLASS_SIMPLE( CHudViewport, CBaseViewport );

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );

		gHUD.InitColors( pScheme );

		SetPaintBackgroundEnabled( false );
	}

	virtual IViewPortPanel *CreatePanelByName( const char *szPanelName )
	{
		IViewPortPanel* newpanel = NULL;

		if ( Q_strcmp( PANEL_SCOREBOARD, szPanelName ) == 0 )
		{
			newpanel = new CBlackMesaScoreboardDialog( this );
			return newpanel;
		}
		else if ( Q_strcmp( PANEL_SPECGUI, szPanelName ) == 0 )
		{
			newpanel = new CBlackMesaSpectatorGUI( this );
			return newpanel;
		}

		return BaseClass::CreatePanelByName( szPanelName ); 
	}
};

int ClientModeBlackMesaNormal::HudElementKeyInput( int down, ButtonCode_t keynum, const char *pszCurrentBinding )
{
	return 1;
}

void ClientModeBlackMesaNormal::UnknownVirtual56()
{
}

void ClientModeBlackMesaNormal::SetServerName( wchar_t *name )
{
	V_wcsncpy( m_wszServerName, name, sizeof( m_wszServerName ) );
}

void ClientModeBlackMesaNormal::SetMapName( wchar_t *name )
{
	V_wcsncpy( m_wszMapName, name, sizeof( m_wszMapName ) );
}

void ClientModeBlackMesaNormal::InitViewport()
{
	m_pViewport = new CHudViewport();
	m_pViewport->Start( gameuifuncs, gameeventmanager );
}

ConVar default_fov( "default_fov", "75", FCVAR_DEVELOPMENTONLY|FCVAR_CHEAT );
ConVar fov_desired( "fov_desired", "90", FCVAR_ARCHIVE|FCVAR_USERINFO, "Sets the base field-of-view.", true, 20.0f, true, 120.0f );
ConVar viewmodel_fov_override( "viewmodel_fov_override", "-1", FCVAR_DEVELOPMENTONLY|FCVAR_CHEAT );
ConVar cl_pickup_colorcorrection( "cl_pickup_colorcorrection", "1", FCVAR_ARCHIVE, "If enabled, performs color correction effects on item pickup." );
ConVar mat_geiger_noise_enable( "mat_geiger_noise_enable", "1", FCVAR_ARCHIVE );
ConVar mat_chromatic_damage_enable( "mat_chromatic_damage_enable", "1", FCVAR_ARCHIVE );
ConVar mat_dof_near_blur_depth( "mat_dof_near_blur_depth", "0.1", FCVAR_CHEAT );
ConVar mat_dof_focal_plane_depth( "mat_dof_focal_plane_depth", "0.2", FCVAR_CHEAT );
ConVar mat_dof_far_blur_depth( "mat_dof_far_blur_depth", "0.5", FCVAR_CHEAT );
ConVar mat_dof_blur_cutoff_depth( "mat_dof_blur_cutoff_depth", "0.9", FCVAR_CHEAT );

IClientMode *g_pClientMode = NULL;

static CDllDemandLoader g_GameUI( "gameui" );

ConVar cl_viewmodelfov( "cl_viewmodelfov", "50", FCVAR_DEVELOPMENTONLY );

static ClientModeBlackMesaNormal g_ClientModeNormal;

float ClientModeBlackMesaNormal::GetViewModelFOV( void )
{
	if ( viewmodel_fov_override.GetFloat() < 0.0f )
	{
		C_BlackMesaPlayer *pPlayer = GetLocalBlackMesaPlayer();
		C_BlackMesaBaseWeapon *pWeapon = pPlayer ? pPlayer->GetActiveBlackMesaWeapon() : NULL;
		if ( !pWeapon )
			return 75.0f;

		return BmsGetWeaponFov( pWeapon );
	}

	return viewmodel_fov_override.GetFloat();
}

void __MsgFunc_Geiger( bf_read &msg )
{
	g_ClientModeNormal.m_flGeigerRange = msg.ReadByte() << 2;
}

IClientMode *GetClientModeNormal()
{
	return &g_ClientModeNormal;
}

ClientModeBlackMesaNormal *GetClientModeBlackMesaNormal()
{
	return &g_ClientModeNormal;
}

void ClientModeBlackMesaNormal::UpdatePickupFades( void )
{
	if ( !GetLocalOrObservedPlayer() )
	{
		m_flMedkitCCWeight = 0.0f;
		m_flBatteryCCWeight = 0.0f;
		return;
	}

	m_flMedkitCCWeight = m_MedkitCCInterp.Interp( gpGlobals->curtime );
	m_flBatteryCCWeight = m_BatteryCCInterp.Interp( gpGlobals->curtime );
}

void ClientModeBlackMesaNormal::UpdatePickupColorCorrection( void )
{
	if ( !cl_pickup_colorcorrection.GetBool() )
		return;

	if ( m_hMedkitCC )
	{
		g_pColorCorrectionMgr->SetColorCorrectionWeight( m_hMedkitCC, m_flMedkitCCWeight );
	}

	if ( m_hBatteryCC )
	{
		g_pColorCorrectionMgr->SetColorCorrectionWeight( m_hBatteryCC, m_flBatteryCCWeight );
	}
}

void ClientModeBlackMesaNormal::SetGeigerRange( float flRange )
{
	m_flGeigerRange = flRange;
}

bool ClientModeBlackMesaNormal::IsPostProcessActive( void )
{
	for ( int i = BMS_POSTPROCESS_COUNT - 1; i >= 0; i-- )
	{
		if ( fabs( m_PostProcess[i].m_flValue ) > FLT_EPSILON )
			return true;
	}

	return false;
}

void ClientModeBlackMesaNormal::OnPlayerDamaged( void )
{
	PostProcessFade_t flash = { 0.3f, 0.3f, 1.0f, 0.0f };
	m_PostProcess[BMS_POSTPROCESS_DAMAGE_FLASH].m_Fades.AddToTail( flash );

	PostProcessFade_t shiftX = { 0.3f, 0.3f, RandomFloat( -0.15f, 0.15f ), 0.0f };
	m_PostProcess[BMS_POSTPROCESS_DAMAGE_SHIFT_X].m_Fades.AddToTail( shiftX );

	PostProcessFade_t shiftY = { 0.3f, 0.3f, RandomFloat( -0.15f, 0.15f ), 0.0f };
	m_PostProcess[BMS_POSTPROCESS_DAMAGE_SHIFT_Y].m_Fades.AddToTail( shiftY );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
ClientModeBlackMesaNormal::ClientModeBlackMesaNormal()
{
	m_bFading = false;
	m_wszServerName[0] = 0;
	m_wszMapName[0] = 0;
	m_flGeigerRange = 1000.0f;
	m_flGeigerRangeCurrent = 1000.0f;
}

//-----------------------------------------------------------------------------
// Purpose: If you don't know what a destructor is by now, you are probably going to get fired
//-----------------------------------------------------------------------------
ClientModeBlackMesaNormal::~ClientModeBlackMesaNormal()
{
}

void ClientModeBlackMesaNormal::UpdateGeiger( float flFrameTime )
{
	float flRate = ( m_flGeigerRangeCurrent <= m_flGeigerRange ? 800.0f : 2000.0f ) * flFrameTime;
	float flRange = m_flGeigerRange;
	float flDelta = flRange - m_flGeigerRangeCurrent;
	if ( fabs( flDelta ) > flRate )
	{
		flRange = m_flGeigerRangeCurrent + ( flDelta > 0.0f ? flRate : -flRate );
	}
	m_flGeigerRangeCurrent = flRange;

	float flAmount = clamp( ( m_flGeigerRangeCurrent - 1000.0f ) * -0.001f, 0.0f, 1.0f );

	CUtlMap< int, float > &noise = m_PostProcess[BMS_POSTPROCESS_GEIGER_NOISE].m_Values;
	int i = noise.Find( 1 );
	if ( noise.IsValidIndex( i ) )
	{
		noise[i] = flAmount * 2.0f;
	}
	else
	{
		noise.Insert( 1, flAmount * 2.0f );
	}

	CUtlMap< int, float > &grain = m_PostProcess[BMS_POSTPROCESS_GEIGER_GRAIN].m_Values;
	i = grain.Find( 1 );
	if ( grain.IsValidIndex( i ) )
	{
		grain[i] = Lerp( flAmount, 0.2f, 0.6f );
	}
	else
	{
		grain.Insert( 1, Lerp( flAmount, 0.2f, 0.6f ) );
	}
}

void ClientModeBlackMesaNormal::UpdatePostProcess( void )
{
	if ( g_pMaterialSystemHardwareConfig->GetDXSupportLevel() >= 90 && GetLocalOrObservedPlayer() )
	{
		float flFrameTime = MAX( gpGlobals->frametime, 1e-6f );
		UpdateGeiger( flFrameTime );

		for ( int i = BMS_POSTPROCESS_COUNT - 1; i >= 0; i-- )
		{
			PostProcessChannel_t &channel = m_PostProcess[i];

			channel.m_flValue = 0.0f;
			for ( int j = 0; j < channel.m_Values.Count(); j++ )
			{
				channel.m_flValue += channel.m_Values[j];
			}

			for ( int j = channel.m_Fades.Count() - 1; j >= 0; j-- )
			{
				PostProcessFade_t &fade = channel.m_Fades[j];
				fade.m_flTimeLeft -= flFrameTime;

				float flValue;
				if ( fade.m_flDuration == 0.0f )
				{
					flValue = fade.m_flTimeLeft < 0.0f ? fade.m_flEnd : fade.m_flStart;
				}
				else
				{
					flValue = Lerp( clamp( fade.m_flTimeLeft / fade.m_flDuration, 0.0f, 1.0f ), fade.m_flEnd, fade.m_flStart );
				}

				channel.m_flValue = MAX( flValue, channel.m_flValue );

				if ( fade.m_flTimeLeft <= 0.0f )
				{
					channel.m_Fades.FastRemove( j );
				}
			}
		}
		return;
	}

	for ( int i = BMS_POSTPROCESS_COUNT - 1; i >= 0; i-- )
	{
		m_PostProcess[i].m_Fades.RemoveAll();
		m_PostProcess[i].m_Values.RemoveAll();
	}
}

void ClientModeBlackMesaNormal::Init()
{
	HOOK_MESSAGE( Geiger );

	ListenForGameEvent( "item_pickup" );

	BaseClass::Init();
}

void ClientModeBlackMesaNormal::Shutdown()
{
	BaseClass::Shutdown();
}

void ClientModeBlackMesaNormal::LevelInit( const char *newmap )
{
	BaseClass::LevelInit( newmap );

	for ( int i = BMS_POSTPROCESS_COUNT - 1; i >= 0; i-- )
	{
		m_PostProcess[i].m_Fades.RemoveAll();
		m_PostProcess[i].m_Values.RemoveAll();
	}

	m_flGeigerRange = 1000.0f;
	m_flGeigerRangeCurrent = 1000.0f;

	if ( !m_hMedkitCC )
	{
		m_hMedkitCC = g_pColorCorrectionMgr->AddColorCorrection( "materials/colorcorrection/medkit.raw" );
		m_MedkitCCInterp.Init( 0.0f, 0.0f, 0.0f );
	}

	if ( !m_hBatteryCC )
	{
		m_hBatteryCC = g_pColorCorrectionMgr->AddColorCorrection( "materials/colorcorrection/battery.raw" );
		m_BatteryCCInterp.Init( 0.0f, 0.0f, 0.0f );
	}
}

void ClientModeBlackMesaNormal::LevelShutdown( void )
{
	BaseClass::LevelShutdown();

	for ( int i = BMS_POSTPROCESS_COUNT - 1; i >= 0; i-- )
	{
		m_PostProcess[i].m_Fades.RemoveAll();
		m_PostProcess[i].m_Values.RemoveAll();
	}

	if ( m_hMedkitCC )
	{
		g_pColorCorrectionMgr->RemoveColorCorrection( m_hMedkitCC );
		m_hMedkitCC = 0;
	}

	if ( m_hBatteryCC )
	{
		g_pColorCorrectionMgr->RemoveColorCorrection( m_hBatteryCC );
		m_hBatteryCC = 0;
	}

	m_BatteryCCInterp.Init( 0.0f, 0.0f, 0.0f );
	m_MedkitCCInterp.Init( 0.0f, 0.0f, 0.0f );
}

void ClientModeBlackMesaNormal::Update()
{
	UpdatePickupFades();
	UpdatePostProcess();

	BaseClass::Update();

	C_BlackMesaPlayer *pLocalPlayer = GetLocalBlackMesaPlayer();

	// Pick the Steam Controller action set from the visible UI
	if ( ::input->IsSteamControllerActive() )
	{
		bool bSpectatorActive = false;
		bool bMenuActive = false;
		bool bHudActive = false;

		for ( int i = 0; i < m_pViewport->GetPanels().Count(); ++i )
		{
			IViewPortPanel *pPanel = m_pViewport->GetPanels()[i];
			if ( pPanel && pPanel->IsVisible() )
			{
				GameActionSet_t actionSet = pPanel->GetPreferredActionSet();
				if ( actionSet == GAME_ACTION_SET_MENUCONTROLS )
					bMenuActive = true;
				else if ( actionSet == GAME_ACTION_SET_IN_GAME_HUD )
					bHudActive = true;
				else if ( actionSet == GAME_ACTION_SET_SPECTATOR )
					bSpectatorActive = true;
			}
		}

		for ( int i = 0; i < gHUD.m_HudList.Count(); ++i )
		{
			CHudElement *pElement = gHUD.m_HudList[i];
			if ( pElement && pElement->IsActive() )
			{
				GameActionSet_t actionSet = pElement->GetPreferredActionSet();
				if ( actionSet == GAME_ACTION_SET_MENUCONTROLS )
					bMenuActive = true;
				else if ( actionSet == GAME_ACTION_SET_IN_GAME_HUD )
					bHudActive = true;
				else if ( actionSet == GAME_ACTION_SET_SPECTATOR )
					bSpectatorActive = true;
			}
		}

		if ( !engine->IsInGame() || !engine->IsConnected() || enginevgui->IsGameUIVisible() || bMenuActive )
		{
			::input->SetPreferredGameActionSet( GAME_ACTION_SET_MENUCONTROLS );
		}
		else if ( bHudActive )
		{
			::input->SetPreferredGameActionSet( GAME_ACTION_SET_IN_GAME_HUD );
		}
		else if ( bSpectatorActive || ( pLocalPlayer && pLocalPlayer->GetTeamNumber() == TEAM_SPECTATOR ) )
		{
			::input->SetPreferredGameActionSet( GAME_ACTION_SET_SPECTATOR );
		}
		else
		{
			::input->SetPreferredGameActionSet( GAME_ACTION_SET_FPSCONTROLS );
		}

		::input->SetGameActionSetFlags( GAME_ACTION_SET_FLAGS_NONE );
	}

	if ( !engine->IsInGame() )
	{
		g_pClientMode->GetViewportAnimationController()->UpdateAnimations( gpGlobals->curtime );
	}
}

void ClientModeBlackMesaNormal::OverrideView( CViewSetup *pSetup )
{
	BaseClass::OverrideView( pSetup );
}

bool ClientModeBlackMesaNormal::CreateMove( float flInputSampleTime, CUserCmd *cmd )
{
	return BaseClass::CreateMove( flInputSampleTime, cmd );
}

bool ClientModeBlackMesaNormal::ShouldDrawCrosshair( void )
{
	return BaseClass::ShouldDrawCrosshair();
}

bool ClientModeBlackMesaNormal::ShouldDrawFog( void )
{
	return BaseClass::ShouldDrawFog();
}

void ClientModeBlackMesaNormal::FireGameEvent( IGameEvent *event )
{
	const char *eventname = event->GetName();
	if ( FStrEq( eventname, "item_pickup" ) )
	{
		int iUserID = event->GetInt( "userid", -1 );
		int iItemID = event->GetInt( "itemid", -1 );
		C_BasePlayer *pPlayer = UTIL_PlayerByUserId( iUserID );
		if ( pPlayer && pPlayer->IsPlayer() && pPlayer == GetLocalOrObservedPlayer() )
		{
			if ( iItemID == 26 || iItemID == 22 )
			{
				m_MedkitCCInterp.Init( 1.0f, 0.0f, 0.5f, INTERP_SPLINE );
			}
			else if ( iItemID == 23 )
			{
				m_BatteryCCInterp.Init( 1.0f, 0.0f, 0.5f, INTERP_SPLINE );
			}
		}
	}

	BaseClass::FireGameEvent( event );
}

void ClientModeBlackMesaNormal::ProcessInput( bool bActive )
{
	BaseClass::ProcessInput( bActive );
}

int ClientModeBlackMesaNormal::KeyInput( int down, ButtonCode_t keynum, const char *pszCurrentBinding )
{
	if ( down && ( keynum == MOUSE_WHEEL_UP || keynum == MOUSE_WHEEL_DOWN ) && gViewPortInterface )
	{
		CBlackMesaScoreboardDialog *pScoreboard = dynamic_cast< CBlackMesaScoreboardDialog * >( gViewPortInterface->FindPanelByName( PANEL_SCOREBOARD ) );
		if ( pScoreboard && pScoreboard->OnMouseWheel( keynum == MOUSE_WHEEL_UP ? 1 : -1 ) )
			return 0;
	}

	return BaseClass::KeyInput( down, keynum, pszCurrentBinding );
}

int ClientModeBlackMesaNormal::HandleSpectatorKeyInput( int down, ButtonCode_t keynum, const char *pszCurrentBinding )
{
	return BaseClass::HandleSpectatorKeyInput( down, keynum, pszCurrentBinding );
}

void ClientModeBlackMesaNormal::VGui_Shutdown()
{
	BaseClass::VGui_Shutdown();
}

void ClientModeBlackMesaNormal::ActivateInGameVGuiContext( vgui::Panel *pPanel )
{
	if ( !pPanel )
		return;

	BaseClass::ActivateInGameVGuiContext( pPanel );

	if ( pPanel->IsMouseInputEnabled() )
	{
		vgui::input()->SetMouseCapture( pPanel->GetVPanel() );
		vgui::input()->SetMouseFocus( pPanel->GetVPanel() );
	}
}

class CBlackMesaModeManager : public IVModeManager
{
public:
	virtual void	Init( void )
	{
		g_pClientMode = GetClientModeNormal();
		PanelMetaClassMgr()->LoadMetaClassDefinitionFile( SCREEN_FILE );
	}

	virtual void	SwitchMode( bool commander, bool force )
	{
	}

	virtual void	LevelInit( const char *newmap )
	{
		g_pClientMode->LevelInit( newmap );

		if ( g_nBmsLevelChangeCount > 0 )
		{
			g_bBmsLevelChangeFlag = false;
		}
		g_nBmsLevelChangeCount = 0;
	}

	virtual void	LevelShutdown( void )
	{
		g_pClientMode->LevelShutdown();
	}
};

static CBlackMesaModeManager g_HLModeManager;
IVModeManager *modemanager = &g_HLModeManager;
