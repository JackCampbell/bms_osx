//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: long jump module boot-up sequence (scrolling text and activation lists shown when the
//			player picks up the long jump module). Single player only, and only on the two maps named in
//			FireGameEvent(). Laid out by the CLongJumpSequence* blocks of scripts/hudlayout.res, text from
//			resource/longjump_seq_<language>.txt.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "clientmode_shared.h"
#include "c_baseplayer.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/SectionedListPanel.h"
#include "vgui_controls/AnimationController.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "filesystem.h"
#include "clientmode_bmsnormal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Black Mesa: HUD elements hidden while a boot-up sequence runs
#define HIDEHUD_BOOTUP_TEXT			( 1<<12 )
#define HIDEHUD_BOOTUP				( 1<<13 )
#define HIDEHUD_BOOTUP_DONE			( 1<<14 )

extern ConVar hidehud;

// CHudLongJump's file: switches the long jump HUD element on.
void HudLongJumpBootUp();

using namespace vgui;

// A label that types its text one letter at a time, or shows it at once with bShowFullText. Times in seconds.
class ScrollTextLabelLJ : public vgui::Label
{
	DECLARE_CLASS_SIMPLE( ScrollTextLabelLJ, Label );
public:
	ScrollTextLabelLJ( vgui::Panel *parent, const char *pName, const wchar_t *pszText, vgui::HFont hFont, float flScrollStartTime, float flCharPeriod, bool bSelfFade, float flFadeDelay, float flFadeDuration, bool bShowFullText ) :
		BaseClass( parent, pName, L"" ), m_nCurChar( 0 ), m_bShowFullText( false ), m_bLayoutApplied( false ), m_flScrollStartTime( flScrollStartTime ), m_flCharPeriod( flCharPeriod )
	{
		m_flScrollStartTime = flScrollStartTime;
		if ( wcslen( pszText ) + 1 < ARRAYSIZE( m_szFullText ) )
		{
			wcscpy( m_szFullText, pszText );
		}
		else
		{
			Msg( "Failed to fill Scroll Text: String too long." );
			for ( int i = 0; i < ARRAYSIZE( m_szFullText ); i++ )
				m_szFullText[i] = 0;
		}
		m_pCurChar = m_szFullText;
		m_nLength = wcslen( pszText );
		m_flStartTime = gpGlobals->curtime + flScrollStartTime;
		m_flNextCharTime = gpGlobals->curtime + 1.0f;
		for ( int i = 0; i < ARRAYSIZE( m_szText ); i++ )
			m_szText[i] = 0;

		SetFont( hFont );
		SetContentAlignment( a_center );
		SetPaintBackgroundEnabled( false );
		SetPaintBackgroundEnabled( false );
		SizeToContents();

		m_flFadeDelay = flFadeDelay;
		m_flFadeDuration = flFadeDuration;
		m_bSelfFade = bSelfFade;
		if ( m_bSelfFade )
		{
			AnimationController *pController = GetAnimationController();
			pController->RunAnimationCommand( this, "Alpha", 0.0f, flFadeDelay + flScrollStartTime, flFadeDuration, AnimationController::INTERPOLATOR_DEACCEL );
		}
		m_bShowFullText = bShowFullText;
	}

	virtual void ApplySettings( KeyValues *inResourceData );
	virtual void OnThink();
	virtual void SizeToContents()
	{
		SetText( m_szFullText );
		BaseClass::SizeToContents();
		SetText( m_szText );
	}

	void ApplyLayout( KeyValues *inResourceData, float flDelay )
	{
		BaseClass::ApplySettings( inResourceData );
		SizeToContents();
		m_flStartTime = gpGlobals->curtime + flDelay;
		m_bLayoutApplied = true;
		if ( m_bSelfFade )
		{
			AnimationController *pController = GetAnimationController();
			pController->RunAnimationCommand( this, "Alpha", 0.0f, flDelay + m_flFadeDelay, m_flFadeDuration, AnimationController::INTERPOLATOR_DEACCEL );
		}
	}

private:
	wchar_t m_szText[1024];
	wchar_t m_szFullText[1024];
	const wchar_t *m_pCurChar;
	float m_flNextCharTime;
	float m_flStartTime;
	int m_nCurChar;
	int m_nLength;
	bool m_bShowFullText;
	bool m_bLayoutApplied;

	CPanelAnimationVar( float, m_flScrollStartTime, "scrollstartdelay", "0" );
	CPanelAnimationVar( float, m_flCharPeriod, "scrollspeed", "0.02" );
	CPanelAnimationVar( float, m_flFadeDelay, "fadeDelay", "-1" );
	CPanelAnimationVar( float, m_flFadeDuration, "fadeDuration", "-1" );
	CPanelAnimationVar( bool, m_bSelfFade, "selffade", "0" );
};

// A list whose rows turn red one after the other, then change to their "ready" text in yellow
class CLJBootUpSequenceActivation : public vgui::SectionedListPanel
{
	DECLARE_CLASS_SIMPLE( CLJBootUpSequenceActivation, SectionedListPanel );
public:
	CLJBootUpSequenceActivation( vgui::Panel *parent, const char *pName, int nPhase ) : BaseClass( parent, pName )
	{
		m_nCurRow = 0;
		m_bActive = false;
		m_flNextChange = 0.0f;
		m_nPhase = nPhase;
		m_nState = 0;
	}

	virtual void OnThink();

	void SetActive( bool bActive ) { m_bActive = bActive; }

private:
	int m_nState;
	bool m_bActive;
	float m_flNextChange;
	int m_nCurRow;
	int m_nPhase;
};

class CLJHudBootUpSequence : public CHudElement, public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CLJHudBootUpSequence, EditablePanel );
public:
	CLJHudBootUpSequence( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( GetClientModeBlackMesaNormal()->GetViewport(), pElementName ),
		m_bCompleteSoundPlayed( false ), m_bTextOffSoundPlayed( false )
	{
		UnregisterForRenderGroup( "nopostprocess" );
		m_pPhase = NULL;
	}

	~CLJHudBootUpSequence()
	{
		ClearPanels();
	}

	virtual void Init();
	virtual void LevelShutdown();
	virtual bool ShouldDraw() { return !m_bFinished; }
	virtual bool WantsHudLayoutEntry() const { return false; }
	virtual void FireGameEvent( IGameEvent *event );

	virtual void Paint() { BaseClass::Paint(); }
	virtual void OnThink();
	virtual bool IsVisible() { return !m_bFinished; }

private:
	void ClearPanels()
	{
		while ( m_Panels.Count() )
		{
			m_Panels[0]->MarkForDeletion();
			m_Panels.Remove( 0 );
		}
	}

	void CreateTextPanels();
	void CreateActivationPanels();
	void Start();

	CPanelAnimationVar( Color, m_cSuitColor, "SuitColor", "0 0 0 0" );
	CPanelAnimationVar( Color, m_cNormalTextFGColor, "NormalTextFGColor", "Orange" );
	CPanelAnimationVar( Color, m_cNormalBrightTextFGColor, "NormalBrightTextFGColor", "OrangeBright" );
	CPanelAnimationVar( Color, m_cNormalTextBGColor, "NormalTextBGColor", "OrangeDark" );
	CPanelAnimationVar( Color, m_cWarnTextFGColor, "NormalTextFGColor", "Red" );
	CPanelAnimationVar( Color, m_cWarnBrightTextFGColor, "NormalBrightTextFGColor", "RedBright" );
	CPanelAnimationVar( Color, m_cWarnTextBGColor, "WarnTextBGColor", "RedDark" );

	bool m_bCompleteSoundPlayed;
	bool m_bTextOffSoundPlayed;
	int m_nTextureId;
	bool m_bStarted;
	bool m_bFinished;
	float m_flStartTime;
	int m_nSuitTall;
	int m_nSuitWide;
	int m_nSuitX;
	int m_nSuitY;
	CUtlVector< vgui::Panel * > m_Panels;
	KeyValues *m_pPhase;
};

DECLARE_HUDELEMENT( CLJHudBootUpSequence );

void CLJHudBootUpSequence::Init()
{
	ListenForGameEvent( "item_pickup" );

	m_flStartTime = -1.0f;
	m_bStarted = false;
	m_bFinished = false;

	SetProportional( false );
	SetVisible( true );
	SetPaintBackgroundEnabled( false );
	SetPaintBorderEnabled( false );
	SetTall( ScreenHeight() );
	SetWide( ScreenWidth() );
	SetPos( 0, 0 );

	// Never drawn: Paint() only calls the base class. The SuitColor animations below have no effect either.
	m_nTextureId = surface()->CreateNewTextureID();
	surface()->DrawSetTextureFile( m_nTextureId, "vgui/hud/hud_widget_long_jump_seq", true, false );
}

void ScrollTextLabelLJ::OnThink()
{
	if ( m_nCurChar < m_nLength && gpGlobals->curtime > m_flStartTime && gpGlobals->curtime > m_flNextCharTime )
	{
		m_flNextCharTime = gpGlobals->curtime + m_flCharPeriod;
		if ( m_bShowFullText )
		{
			SetText( m_szFullText );
		}
		else
		{
#ifdef _MSC_VER
			m_szText[m_nCurChar] = *m_pCurChar++;
			m_nCurChar++;
#else
			m_szText[m_nCurChar] = *m_pCurChar;
			m_nCurChar++;
			m_pCurChar++;
#endif
			SetText( m_szText );
		}
	}
}

void ScrollTextLabelLJ::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	SizeToContents();
	m_flStartTime = m_flScrollStartTime + gpGlobals->curtime;
	if ( m_bSelfFade )
	{
		AnimationController *pController = GetAnimationController();
		pController->RunAnimationCommand( this, "Alpha", 0.0f, m_flStartTime + m_flFadeDelay, m_flFadeDuration, AnimationController::INTERPOLATOR_DEACCEL );
	}
}

void CLJBootUpSequenceActivation::OnThink()
{
	BaseClass::OnThink();

	if ( !m_bActive )
		return;

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	switch ( m_nState )
	{
	case 0:
		if ( gpGlobals->curtime > m_flNextChange && GetAlpha() > 128 && m_nCurRow < GetItemCount() )
		{
			SetItemFgColor( GetItemIDFromRow( m_nCurRow ), Color( 255, 0, 0, 255 ) );
			pPlayer->EmitSound( "LongJump.Bootup.blip1" );
			InvalidateItem( GetItemIDFromRow( m_nCurRow ) );
			m_flNextChange = gpGlobals->curtime + 0.1;
			m_nCurRow++;
		}

		if ( m_nCurRow >= GetItemCount() )
		{
			m_nState = 1;
			m_nCurRow = 0;
			m_flNextChange = gpGlobals->curtime + 1.15;
			pPlayer->EmitSound( "LongJump.Bootup.ModuleAqcuired_s2" );
		}
		break;

	case 1:
		if ( gpGlobals->curtime > m_flNextChange && GetAlpha() > 128 && m_nCurRow < GetItemCount() )
		{
			KeyValues *pData = GetItemData( GetItemIDFromRow( m_nCurRow ) );
			if ( pData->GetBool( "changeready", true ) )
			{
				pData->SetWString( "status", pData->GetWString( "readystring", L"" ) );
				pPlayer->EmitSound( "LongJump.Bootup.blip2" );
				SetItemFgColor( GetItemIDFromRow( m_nCurRow ), Color( 255, 255, 0, 255 ) );
				InvalidateItem( GetItemIDFromRow( m_nCurRow ) );
				m_flNextChange = gpGlobals->curtime + 0.22;
			}
			m_nCurRow++;
		}

		if ( m_nCurRow >= GetItemCount() )
		{
			m_bActive = false;
			m_nState = 2;
		}
		break;
	}
}

void CLJHudBootUpSequence::OnThink()
{
	if ( !m_bStarted )
		return;

	// The whole sequence lasts 8.5 seconds, whatever the start times in hudlayout.res say
	if ( m_flStartTime + 8.5 < gpGlobals->curtime )
	{
		if ( !m_bTextOffSoundPlayed )
		{
			C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
			if ( !pPlayer )
				return;

			pPlayer->EmitSound( "LongJump.Bootup.Text_Off" );
			m_bTextOffSoundPlayed = true;
		}

		m_bFinished = true;
		ClearPanels();
	}

	if ( !m_bCompleteSoundPlayed && m_flStartTime + 6.6f < gpGlobals->curtime )
	{
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		if ( pPlayer )
		{
			pPlayer->EmitSound( "LongJump.Bootup.Complete" );
			m_bCompleteSoundPlayed = true;
		}
	}
}

void CLJHudBootUpSequence::CreateActivationPanels()
{
	if ( !m_pPhase )
		return;

	int nPhase = 0;
	HScheme hScheme = scheme()->GetScheme( "ClientScheme" );
	HFont hHeaderFont = scheme()->GetIScheme( hScheme )->GetFont( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceActivation" )->GetString( "headerfont", "" ) );
	HFont hItemFont = scheme()->GetIScheme( hScheme )->GetFont( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceActivation" )->GetString( "itemfont", "" ) );

	AnimationController *pController = GetAnimationController();

	// One list per key under "ActivationPhases": starttime and panelduration in seconds, "SubPhases" are the rows
	for ( m_pPhase = m_pPhase->GetFirstSubKey(); m_pPhase; m_pPhase = m_pPhase->GetNextKey() )
	{
		float flStartTime = m_pPhase->GetFloat( "starttime" );
		float flDuration = m_pPhase->GetFloat( "panelduration", 5.0f );

		CLJBootUpSequenceActivation *pPanel = new CLJBootUpSequenceActivation( this, "CLongJumpSequenceActivation", nPhase );
		static_cast< vgui::Panel * >( pPanel )->ApplySettings( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceActivation" ) );
		pPanel->SetHeaderFont( hHeaderFont );
		pPanel->AddSection( 0, "" );
		pPanel->AddColumnToSection( 0, "title", g_pVGuiLocalize->Find( m_pPhase->GetName() ), 0, pPanel->GetWide() * 0.75 );
		pPanel->AddColumnToSection( 0, "status", "", 0, pPanel->GetWide() * 0.25 );
		pPanel->AddColumnToSection( 0, "changeready", "", 0, 0 );
		pPanel->SetSectionAlwaysVisible( 0 );
		pPanel->SetPaintBorderEnabled( false );

		KeyValues *pSubPhases = m_pPhase->FindKey( "SubPhases" );
		KeyValues *pSub = pSubPhases ? pSubPhases->GetFirstSubKey() : NULL;
		while ( pSub )
		{
			KeyValues *pData = new KeyValues( "data" );
			pData->SetWString( "title", g_pVGuiLocalize->Find( pSub->GetName() ) );
			pData->SetWString( "status", g_pVGuiLocalize->Find( pSub->GetString( "notreadystring", "NOTREADY" ) ) );
			pData->SetInt( "changeready", pSub->GetBool( "changeready", true ) ? 1 : 0 );
			pData->SetWString( "readystring", g_pVGuiLocalize->Find( pSub->GetString( "readystring", "READY" ) ) );
			int iItem = pPanel->AddItem( 0, pData );
			pPanel->SetItemFont( iItem, hItemFont );
			pPanel->SetItemFgColor( iItem, Color( 255, 0, 0, 0 ) );
			pSub = pSub->GetNextKey();
			pData->deleteThis();
		}

		pPanel->SetAlpha( 0 );
		pController->QueueAnimationCommand( pPanel, "Alpha", 255.0f, flStartTime, 1.0f, AnimationController::INTERPOLATOR_DEACCEL );
		pController->QueueAnimationCommand( pPanel, "Alpha", 0.0f, flDuration + flStartTime, 0.25f, AnimationController::INTERPOLATOR_DEACCEL );

		if ( pPanel->GetItemCount() > 0 )
			pPanel->SetActive( true );

		m_Panels.AddToTail( pPanel );
		nPhase++;
	}
}

void CLJHudBootUpSequence::CreateTextPanels()
{
	ScrollTextLabelLJ *pTitle = new ScrollTextLabelLJ( this, "", g_pVGuiLocalize->Find( "#TITLE" ), 0, 0.0f, 0.0f, true, 2.65f, 0.05f, true );
	ScrollTextLabelLJ *pStandby = new ScrollTextLabelLJ( this, "", g_pVGuiLocalize->Find( "#STANDBY" ), 0, 0.0f, 0.0f, true, 2.65f, 0.05f, true );
	ScrollTextLabelLJ *pSysCheck = new ScrollTextLabelLJ( this, "", g_pVGuiLocalize->Find( "#SYSCHECK" ), 0, 6.42f, 0.0f, true, 2.7f, 0.2f, false );
	ScrollTextLabelLJ *pSysCheck2 = new ScrollTextLabelLJ( this, "", g_pVGuiLocalize->Find( "#SYSCHECK2" ), 0, 6.42f, 10.0f, true, 2.7f, 0.2f, true );

	AnimationController *pController = GetAnimationController();

	if ( gHUD.m_pHudLayout )
	{
		if ( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceTitle" ) )
			pTitle->ApplyLayout( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceTitle" ), 0.0f );
		if ( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceStandby" ) )
			pStandby->ApplyLayout( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceStandby" ), 0.0f );
		// This and the next one test for the Standby block, not for their own
		if ( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceStandby" ) )
			pSysCheck->ApplyLayout( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceSysCheck" ), 6.42f );
		if ( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceStandby" ) )
			pSysCheck2->ApplyLayout( gHUD.m_pHudLayout->FindKey( "CLongJumpSequenceSysCheck2" ), 6.42f );
	}

	pTitle->SetPos( ( ScreenWidth() - pTitle->GetWide() ) * 0.5, ScreenHeight() * 0.5 );
	pStandby->SetPos( ( ScreenWidth() - pStandby->GetWide() ) * 0.5, ScreenHeight() * 0.5 + pTitle->GetTall() );
	pSysCheck->SetPos( ( ScreenWidth() - pTitle->GetWide() ) * 0.5, ScreenHeight() * 0.5 );
	pSysCheck2->SetPos( ( ScreenWidth() - pTitle->GetWide() ) * 0.5, ScreenHeight() * 0.5 + pSysCheck->GetTall() );

	m_Panels.AddToTail( pTitle );
	m_Panels.AddToTail( pStandby );
	m_Panels.AddToTail( pSysCheck );
	m_Panels.AddToTail( pSysCheck2 );

	pController->QueueAnimationCommand( this, "SuitColor", m_cWarnBrightTextFGColor, 12.5f, 1.0f, AnimationController::INTERPOLATOR_LINEAR );
	pController->QueueAnimationCommand( this, "SuitColor", m_cWarnTextFGColor, 13.6f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
	pController->QueueAnimationCommand( this, "SuitColor", m_cNormalBrightTextFGColor, 15.0f, 1.0f, AnimationController::INTERPOLATOR_BOUNCE );
	pController->QueueAnimationCommand( this, "SuitColor", Color( 0, 0, 0, 0 ), 45.0f, 1.0f, AnimationController::INTERPOLATOR_LINEAR );
}

#ifdef _MSC_VER
__declspec(noinline)
void CLJHudBootUpSequence::Start()
{
	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	g_pVGuiLocalize->AddFile( "resource/longjump_seq_%language%.txt", "GAME", true );

	m_flStartTime = gpGlobals->curtime;
	m_bStarted = true;
	CreateTextPanels();
	HudLongJumpBootUp();
	pPlayer->EmitSound( "LongJump.Bootup.Text_On" );

	KeyValues *pLayout = new KeyValues( "LongJumpSeqDataFile" );
	if ( pLayout->LoadFromFile( filesystem, "scripts/HudLayout.res" ) )
	{
		KeyValues *pActivation = pLayout->FindKey( "CLongJumpSequenceActivation" );
		if ( pActivation )
		{
			KeyValues *pPhases = pActivation->FindKey( "ActivationPhases" );
			if ( pPhases )
			{
				m_pPhase = pPhases;
				CreateActivationPanels();
			}
		}
	}
	pLayout->deleteThis();

	m_bTextOffSoundPlayed = false;
	m_bCompleteSoundPlayed = false;
}

void CLJHudBootUpSequence::FireGameEvent( IGameEvent *event )
{
	// 24 = item_longjump
	if ( event->GetInt( "itemid" ) == 24 &&
		!g_pGameRules->IsMultiplayer() &&
		( !V_strcmp( engine->GetLevelName(), "maps/test_map_portal_light.bsp" ) || !V_strcmp( engine->GetLevelName(), "maps/bm_c3a2h.bsp" ) ) )
	{
		C_BaseEntity *pEntity = ClientEntityList().GetBaseEntity( engine->GetPlayerForUserID( event->GetInt( "userid" ) ) );
		if ( pEntity && pEntity->IsPlayer() && pEntity == C_BasePlayer::GetLocalPlayer() )
		{
			Start();
		}
	}
}
#else
void CLJHudBootUpSequence::FireGameEvent( IGameEvent *event )
{
	// 24 = item_longjump
	if ( event->GetInt( "itemid" ) != 24 )
		return;

	if ( g_pGameRules->IsMultiplayer() )
		return;

	if ( strcmp( engine->GetLevelName(), "maps/test_map_portal_light.bsp" ) && strcmp( engine->GetLevelName(), "maps/bm_c3a2h.bsp" ) )
		return;

	C_BaseEntity *pEntity = cl_entitylist->GetBaseEntity( engine->GetPlayerForUserID( event->GetInt( "userid" ) ) );
	if ( !pEntity || !pEntity->IsPlayer() || pEntity != C_BasePlayer::GetLocalPlayer() )
		return;

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer )
		return;

	g_pVGuiLocalize->AddFile( "resource/longjump_seq_%language%.txt", "GAME", true );

	m_flStartTime = gpGlobals->curtime;
	m_bStarted = true;
	CreateTextPanels();
	HudLongJumpBootUp();
	pPlayer->EmitSound( "LongJump.Bootup.Text_On" );

	KeyValues *pLayout = new KeyValues( "LongJumpSeqDataFile" );
	if ( pLayout->LoadFromFile( filesystem, "scripts/HudLayout.res" ) )
	{
		KeyValues *pActivation = pLayout->FindKey( "CLongJumpSequenceActivation" );
		if ( pActivation )
		{
			KeyValues *pPhases = pActivation->FindKey( "ActivationPhases" );
			if ( pPhases )
			{
				m_pPhase = pPhases;
				CreateActivationPanels();
			}
		}
	}
	pLayout->deleteThis();

	m_bTextOffSoundPlayed = false;
	m_bCompleteSoundPlayed = false;
}
#endif

void CLJHudBootUpSequence::LevelShutdown()
{
	if ( m_bStarted && !m_bFinished )
		hidehud.SetValue( hidehud.GetInt() & ~( HIDEHUD_BOOTUP_TEXT | HIDEHUD_BOOTUP | HIDEHUD_BOOTUP_DONE ) );

	m_flStartTime = -1.0f;
	m_bStarted = false;
	m_bFinished = false;
	ClearPanels();

	AnimationController *pController = GetAnimationController();
	if ( pController )
		// Stops the animations of every HUD element, not only this one's
		pController->CancelAllAnimations();

	m_cSuitColor = Color( 0, 0, 0, 0 );
}
