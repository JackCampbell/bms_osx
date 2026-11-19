//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: HEV suit boot-up sequence (scrolling text, file list and activation lists)
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "clientmode_shared.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/SectionedListPanel.h"
#include "vgui_controls/AnimationController.h"
#include "vgui/ISurface.h"
#include "vgui/ILocalize.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Black Mesa: HUD elements hidden while the HEV boot-up sequence runs
#define HIDEHUD_BOOTUP_TEXT			( 1<<12 )
#define HIDEHUD_BOOTUP				( 1<<13 )
#define HIDEHUD_BOOTUP_DONE			( 1<<14 )

extern ConVar hidehud;

// Boot-up hooks of the HUD elements the activation lists switch on
void HudArmorBootUp();
void HudBootUpPhase1();
void HudHealthBootUp();
void HudPlayerInformationBootUp();
void HudWeaponSelectionBootUp();

using namespace vgui;

namespace vgui
{
// Crowbar's vgui_controls panel that shows queued child panels one after another
class QueuePanel : public Panel
{
	DECLARE_CLASS_SIMPLE( QueuePanel, Panel );
public:
	QueuePanel( Panel *parent, const char *panelName );
	~QueuePanel();

	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void ApplySettings( KeyValues *inResourceData );
	virtual void GetSettings( KeyValues *outResourceData );
	virtual void OnThink();
	virtual void Paint();
	virtual void LayoutPanels();
	virtual void AddPanel( Panel *pPanel );

protected:
	unsigned char m_QueueData[0x18c - sizeof( Panel )];
	float m_flAddDelay;
	float m_flNextAddTime;
};
}

class ScrollTextLabel : public vgui::Label
{
	DECLARE_CLASS_SIMPLE( ScrollTextLabel, vgui::Label );
public:
	ScrollTextLabel( vgui::Panel *parent, const wchar_t *pszText, vgui::HFont hFont, float flScrollStartDelay, float flFadeDelay, float flFadeDuration, bool bSelfFade ) :
		BaseClass( parent, "", L"" ), m_nCurChar( 0 ), m_flScrollStartTime( flScrollStartDelay ), m_flCharPeriod( 0.02f )
	{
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
		m_flStartTime = gpGlobals->curtime + flScrollStartDelay;
		m_flNextCharTime = gpGlobals->curtime + 1.0f;
		for ( int i = 0; i < ARRAYSIZE( m_szText ); i++ )
			m_szText[i] = 0;

		SetFont( hFont );
		SetContentAlignment( a_center );
		SetPaintBackgroundEnabled( false );
		SetPaintBackgroundEnabled( false );
		SizeToContents();
		SetFade( flFadeDelay, flFadeDuration, bSelfFade );
	}

	virtual void ApplySettings( KeyValues *inResourceData );
	virtual void OnThink();
	virtual void SizeToContents()
	{
		SetText( m_szFullText );
		BaseClass::SizeToContents();
		SetText( m_szText );
	}

	void SetFade( float flDelay, float flDuration, bool bSelfFade )
	{
		m_flFadeDelay = flDelay;
		m_flFadeDuration = flDuration;
		m_bSelfFade = bSelfFade;
		if ( m_bSelfFade )
			GetAnimationController()->RunAnimationCommand( this, "Alpha", 0.0f, m_flFadeDelay, m_flFadeDuration, AnimationController::INTERPOLATOR_DEACCEL );
	}

private:
	wchar_t m_szText[1024];
	wchar_t m_szFullText[1024];
	const wchar_t *m_pCurChar;
	float m_flNextCharTime;
	float m_flStartTime;
	int m_nCurChar;
	int m_nLength;

	CPanelAnimationVar( float, m_flScrollStartTime, "scrollstartdelay", "0" );
	CPanelAnimationVar( float, m_flCharPeriod, "scrollspeed", "0.02" );
	CPanelAnimationVar( float, m_flFadeDelay, "fadeDelay", "-1" );
	CPanelAnimationVar( float, m_flFadeDuration, "fadeDuration", "-1" );
	CPanelAnimationVar( bool, m_bSelfFade, "selffade", "0" );
};

class CBootUpSequenceFiles : public vgui::QueuePanel
{
	DECLARE_CLASS_SIMPLE( CBootUpSequenceFiles, vgui::QueuePanel );
public:
	CBootUpSequenceFiles( vgui::Panel *parent ) : BaseClass( parent, "CBootUpSequenceFiles" )
	{
		m_flNextAddTime = -1.0f;
	}

	~CBootUpSequenceFiles()
	{
		while ( m_PendingPanels.Count() )
		{
			m_PendingPanels[0]->MarkForDeletion();
			m_PendingPanels.Remove( 0 );
		}
	}

	virtual void MarkForDeletion()
	{
		BaseClass::MarkForDeletion();
	}

	virtual void OnThink();
	virtual void AddPanel( vgui::Panel *pPanel );

	void Start()
	{
		m_flAddDelay = m_flAddDelayVar;
		m_flNextAddTime = gpGlobals->curtime + m_flDelayStart;
	}

	int GetFilesToShow() const { return m_iFilesToShow; }

private:
	CPanelAnimationVar( int, m_iFilesToShow, "filestoshow", "10" );
	CPanelAnimationVar( float, m_flAddDelayVar, "adddelay", "0.35" );
	CPanelAnimationVar( float, m_flDelayStart, "delaystart", "5.0" );

	CUtlVector< vgui::Panel * > m_PendingPanels;
};

class CBootUpSequenceActivation : public vgui::SectionedListPanel
{
	DECLARE_CLASS_SIMPLE( CBootUpSequenceActivation, vgui::SectionedListPanel );
public:
	CBootUpSequenceActivation( vgui::Panel *parent, int nPhase ) : BaseClass( parent, "CBootUpSequenceActivation" )
	{
		m_flLastChange = -1.0f;
		m_nPhase = nPhase;
		m_nCurRow = 0;
		m_bActivated = false;
	}

	virtual void OnThink();

	using BaseClass::ApplySettings;

private:
	bool m_bActivated;
	float m_flLastChange;
	int m_nCurRow;
	int m_nPhase;
};

class CHudBootUpSequence : public CHudElement, public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHudBootUpSequence, vgui::EditablePanel );
public:
	CHudBootUpSequence( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( GetClientModeNormal()->GetViewport(), "CHudBootUpSequence" )
	{
		UnregisterForRenderGroup( "nopostprocess" );
		m_pPhase = NULL;
	}

	virtual void Init();
	virtual void LevelShutdown();
	virtual bool ShouldDraw() { return !m_bFinished; }
	virtual bool WantsHudLayoutEntry() const { return false; }
	virtual void FireGameEvent( IGameEvent *event );

	virtual void Paint();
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

	void Start();
	void CreateTextPanels();
	void CreateActivationPanels();

	CPanelAnimationVar( Color, m_cSuitColor, "SuitColor", "0 0 0 0" );
	CPanelAnimationVar( Color, m_cNormalTextFGColor, "NormalTextFGColor", "Orange" );
	CPanelAnimationVar( Color, m_cNormalBrightTextFGColor, "NormalBrightTextFGColor", "OrangeBright" );
	CPanelAnimationVar( Color, m_cNormalTextBGColor, "NormalTextBGColor", "OrangeDark" );
	CPanelAnimationVar( Color, m_cWarnTextFGColor, "NormalTextFGColor", "Red" );
	CPanelAnimationVar( Color, m_cWarnBrightTextFGColor, "NormalBrightTextFGColor", "RedBright" );
	CPanelAnimationVar( Color, m_cWarnTextBGColor, "WarnTextBGColor", "RedDark" );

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

DECLARE_HUDELEMENT( CHudBootUpSequence );

void ScrollTextLabel::OnThink()
{
	if ( m_nCurChar < m_nLength && gpGlobals->curtime > m_flStartTime && gpGlobals->curtime > m_flNextCharTime )
	{
		m_flNextCharTime = gpGlobals->curtime + m_flCharPeriod;
		m_szText[m_nCurChar] = *m_pCurChar;
		m_nCurChar++;
		m_pCurChar++;
		SetText( m_szText );
	}
}

void CBootUpSequenceFiles::OnThink()
{
	BaseClass::OnThink();

	if ( m_flAddDelay + m_flNextAddTime < gpGlobals->curtime && m_PendingPanels.Count() )
	{
		m_PendingPanels[0]->SetEnabled( true );
		m_PendingPanels[0]->SetParent( this );
		if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( "CHudBootUpSequencePathLine" ) )
			m_PendingPanels[0]->ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudBootUpSequencePathLine" ) );
		BaseClass::AddPanel( m_PendingPanels[0] );
		m_PendingPanels.Remove( 0 );
		m_flNextAddTime = gpGlobals->curtime;
	}
}

void CHudBootUpSequence::Paint()
{
	BaseClass::Paint();

	int nTall = ScreenHeight();
	m_nSuitTall = nTall / 2;
	m_nSuitWide = m_nSuitTall / 2;
	m_nSuitX = ScreenWidth() - m_nSuitWide * 1.5f;
	m_nSuitY = m_nSuitTall - m_nSuitTall / 2;

	surface()->DrawSetTexture( m_nTextureId );
	surface()->DrawSetColor( m_cSuitColor );
	surface()->DrawTexturedRect( m_nSuitX, m_nSuitY, m_nSuitX + m_nSuitWide, m_nSuitY + m_nSuitTall );
}

void CHudBootUpSequence::Init()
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

	m_nTextureId = surface()->CreateNewTextureID();
	surface()->DrawSetTextureFile( m_nTextureId, "vgui/hud/hud_widget01", true, false );
}

void ScrollTextLabel::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	SizeToContents();
	m_flStartTime = gpGlobals->curtime + m_flScrollStartTime;
	if ( m_bSelfFade )
		GetAnimationController()->RunAnimationCommand( this, "Alpha", 0.0f, m_flFadeDelay, m_flFadeDuration, AnimationController::INTERPOLATOR_DEACCEL );
}

void CBootUpSequenceActivation::OnThink()
{
	BaseClass::OnThink();

	C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
	if ( !pPlayer || !( m_flLastChange + 1.0 < gpGlobals->curtime ) || GetAlpha() <= 128 || m_nCurRow >= GetItemCount() )
		return;

	KeyValues *pData = GetItemData( GetItemIDFromRow( m_nCurRow ) );
	if ( pData->GetBool( "changeready", true ) )
	{
		pData->SetWString( "status", pData->GetWString( "readystring", L"" ) );
		pPlayer->EmitSound( "Player.WeaponSelectionMoveSlot" );
		InvalidateItem( GetItemIDFromRow( m_nCurRow ) );
		m_flLastChange = gpGlobals->curtime;
	}

	if ( !m_bActivated )
	{
		m_bActivated = true;
		switch ( m_nPhase )
		{
		case 0:
			HudArmorBootUp();
			break;
		case 1:
			HudBootUpPhase1();
			break;
		case 2:
			HudHealthBootUp();
			break;
		case 3:
			HudPlayerInformationBootUp();
			break;
		case 4:
			HudWeaponSelectionBootUp();
			break;
		}
	}

	m_nCurRow++;
}

void CBootUpSequenceFiles::AddPanel( vgui::Panel *pPanel )
{
	pPanel->SetEnabled( false );
	m_PendingPanels.AddToTail( pPanel );
}

void CHudBootUpSequence::CreateActivationPanels()
{
	if ( !m_pPhase )
		return;

	HScheme hScheme = scheme()->GetScheme( "ClientScheme" );
	HFont hHeaderFont = scheme()->GetIScheme( hScheme )->GetFont( gHUD.m_pHudLayout->FindKey( "CBootUpSequenceActivation" )->GetString( "headerfont", "" ) );
	HFont hItemFont = scheme()->GetIScheme( hScheme )->GetFont( gHUD.m_pHudLayout->FindKey( "CBootUpSequenceActivation" )->GetString( "itemfont", "" ) );
	AnimationController *pController = GetAnimationController();

	int nPhase = 0;
	for ( m_pPhase = m_pPhase->GetFirstSubKey(); m_pPhase; m_pPhase = m_pPhase->GetNextKey() )
	{
		float flStartTime = m_pPhase->GetFloat( "starttime" );
		float flDuration = m_pPhase->GetFloat( "panelduration", 5.0f );

		CBootUpSequenceActivation *pPanel = new CBootUpSequenceActivation( this, nPhase );
		pPanel->ApplySettings( gHUD.m_pHudLayout->FindKey( "CBootUpSequenceActivation" ) );
		pPanel->SetHeaderFont( hHeaderFont );
		pPanel->AddSection( 0, "" );
		pPanel->SetSectionFgColor( 0, Color( 255, 0, 0, 255 ) );
		pPanel->SetSectionDividerColor( 0, Color( 255, 0, 0, 0 ) );
		pPanel->AddColumnToSection( 0, "title", g_pVGuiLocalize->Find( m_pPhase->GetName() ), 0, pPanel->GetWide() * 0.75 );
		pPanel->AddColumnToSection( 0, "status", "", 0, pPanel->GetWide() * 0.25 );
		pPanel->AddColumnToSection( 0, "changeready", "", 0, 0 );
		pPanel->SetSectionAlwaysVisible( 0, true );
		pPanel->SetPaintBorderEnabled( false );

		KeyValues *pSubPhases = m_pPhase->FindKey( "SubPhases" );
		if ( pSubPhases )
		{
			KeyValues *pSubPhase = pSubPhases->GetFirstSubKey();
			while ( pSubPhase )
			{
				KeyValues *pData = new KeyValues( "data" );
				pData->SetWString( "title", g_pVGuiLocalize->Find( pSubPhase->GetName() ) );
				pData->SetWString( "status", g_pVGuiLocalize->Find( pSubPhase->GetString( "notreadystring", "NOTREADY" ) ) );
				pData->SetInt( "changeready", pSubPhase->GetBool( "changeready", true ) );
				pData->SetWString( "readystring", g_pVGuiLocalize->Find( pSubPhase->GetString( "readystring", "READY" ) ) );
				pPanel->SetItemFont( pPanel->AddItem( 0, pData ), hItemFont );
				pSubPhase = pSubPhase->GetNextKey();
				pData->deleteThis();
			}
		}

		pPanel->SetAlpha( 0 );
		pController->RunAnimationCommand( pPanel, "Alpha", 255.0f, flStartTime, 1.0f, AnimationController::INTERPOLATOR_DEACCEL );
		pController->RunAnimationCommand( pPanel, "Alpha", 0.0f, flStartTime + flDuration, 0.25f, AnimationController::INTERPOLATOR_DEACCEL );
		m_Panels.AddToTail( pPanel );
		nPhase++;
	}
}

void CHudBootUpSequence::CreateTextPanels()
{
	ScrollTextLabel *pTitle = new ScrollTextLabel( this, g_pVGuiLocalize->Find( "#TITLE" ), 0, 0.0f, 12.0f, 1.0f, true );
	ScrollTextLabel *pVersion = new ScrollTextLabel( this, g_pVGuiLocalize->Find( "#VERSION" ), 0, 0.0f, 12.0f, 1.0f, true );
	ScrollTextLabel *pStandby = new ScrollTextLabel( this, g_pVGuiLocalize->Find( "#STANDBY" ), 0, 0.0f, 12.0f, 1.0f, true );
	CBootUpSequenceFiles *pFiles = new CBootUpSequenceFiles( this );

	AnimationController *pController = GetAnimationController();
	if ( gHUD.m_pHudLayout )
	{
		if ( gHUD.m_pHudLayout->FindKey( "CBootUpSequenceTitle" ) )
			pTitle->ApplySettings( gHUD.m_pHudLayout->FindKey( "CBootUpSequenceTitle" ) );
		if ( gHUD.m_pHudLayout->FindKey( "CBootUpSequenceVersion" ) )
			pVersion->ApplySettings( gHUD.m_pHudLayout->FindKey( "CBootUpSequenceVersion" ) );
		if ( gHUD.m_pHudLayout->FindKey( "CBootUpSequenceStandby" ) )
			pStandby->ApplySettings( gHUD.m_pHudLayout->FindKey( "CBootUpSequenceStandby" ) );
	}

	pTitle->SetPos( ( ScreenWidth() - pTitle->GetWide() ) * 0.5, ScreenHeight() * 0.25 );
	pVersion->SetPos( ( ScreenWidth() - pVersion->GetWide() ) * 0.5, ScreenHeight() * 0.25 + pTitle->GetTall() );
	pStandby->SetPos( ( ScreenWidth() - pStandby->GetWide() ) * 0.5, ( ScreenHeight() - pStandby->GetTall() ) * 0.5 );

	m_Panels.AddToTail( pTitle );
	m_Panels.AddToTail( pVersion );
	m_Panels.AddToTail( pStandby );
	m_Panels.AddToTail( pFiles );

	pController->RunAnimationCommand( this, "SuitColor", m_cWarnBrightTextFGColor, 12.5f, 1.0f, AnimationController::INTERPOLATOR_LINEAR );
	pController->RunAnimationCommand( this, "SuitColor", m_cWarnTextFGColor, 13.6f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
	pController->RunAnimationCommand( this, "SuitColor", m_cNormalBrightTextFGColor, 15.0f, 1.0f, AnimationController::INTERPOLATOR_BOUNCE );
	pController->RunAnimationCommand( this, "SuitColor", Color( 0, 0, 0, 0 ), 45.0f, 1.0f, AnimationController::INTERPOLATOR_LINEAR );

	g_pVGuiLocalize->AddFile( "resource/bootup_%language%.txt", "GAME", true );

	if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( "CBootUpSequenceFiles" ) )
		pFiles->ApplySettings( gHUD.m_pHudLayout->FindKey( "CBootUpSequenceFiles" ) );
	pFiles->Start();

	for ( int i = 0; i < pFiles->GetFilesToShow(); i++ )
	{
		char szPath[8];
		V_snprintf( szPath, sizeof( szPath ), "#PATH%1i", i );
		if ( g_pVGuiLocalize->Find( szPath ) )
			pFiles->AddPanel( new ScrollTextLabel( NULL, g_pVGuiLocalize->Find( szPath ), 0, 0.0f, 10.0f, 1.0f, false ) );
	}
}

void CHudBootUpSequence::Start()
{
	g_pVGuiLocalize->AddFile( "resource/bootup_%language%.txt", "GAME", true );

	m_flStartTime = gpGlobals->curtime;
	m_bStarted = true;
	hidehud.SetValue( hidehud.GetInt() | ( HIDEHUD_BOOTUP_TEXT | HIDEHUD_BOOTUP | HIDEHUD_BOOTUP_DONE ) );

	CreateTextPanels();

	HScheme hScheme = scheme()->GetScheme( "ClientScheme" );
	HFont hFont = scheme()->GetIScheme( hScheme )->GetFont( "SuitBootUpTextSmall" );
	ScrollTextLabel *pCalib = new ScrollTextLabel( this, g_pVGuiLocalize->Find( "#SUITCALIB" ), hFont, 15.0f, 35.0f, 1.0f, true );
	ScrollTextLabel *pDone = new ScrollTextLabel( this, g_pVGuiLocalize->Find( "#DONE" ), hFont, 20.0f, 35.0f, 1.0f, true );
	ScrollTextLabel *pUser = new ScrollTextLabel( this, g_pVGuiLocalize->Find( "#SUITUSER" ), hFont, 20.0f, 38.0f, 1.0f, true );
	ScrollTextLabel *pHeight = new ScrollTextLabel( this, g_pVGuiLocalize->Find( "#SUITHEIGHT" ), hFont, 20.0f, 38.0f, 1.0f, true );
	ScrollTextLabel *pWeight = new ScrollTextLabel( this, g_pVGuiLocalize->Find( "#SUITWEIGHT" ), hFont, 20.0f, 38.0f, 1.0f, true );
	ScrollTextLabel *pSafeDay = new ScrollTextLabel( this, g_pVGuiLocalize->Find( "#SAFEDAY" ), hFont, 40.0f, 45.0f, 1.0f, true );

	pCalib->SetPos( m_nSuitX + m_nSuitWide / 2 - pCalib->GetWide() / 2, m_nSuitY + m_nSuitTall + pCalib->GetTall() * 3 );
	pDone->SetPos( m_nSuitX + m_nSuitWide / 2 - pDone->GetWide() / 2, m_nSuitY + m_nSuitTall + pDone->GetTall() * 4 );
	pUser->SetPos( m_nSuitX + m_nSuitWide / 2 - pUser->GetWide() / 2, m_nSuitY - pUser->GetTall() * 2 );
	pHeight->SetPos( m_nSuitX + m_nSuitWide / 2 - pHeight->GetWide() / 2, m_nSuitY + m_nSuitTall + pHeight->GetTall() );
	pWeight->SetPos( m_nSuitX + m_nSuitWide / 2 - pWeight->GetWide() / 2, m_nSuitY + m_nSuitTall + pWeight->GetTall() * 2 );
	pSafeDay->SetPos( m_nSuitX + m_nSuitWide / 2 - pSafeDay->GetWide() / 2, m_nSuitY + m_nSuitTall + pSafeDay->GetTall() * 2 );

	m_Panels.AddToTail( pCalib );
	m_Panels.AddToTail( pDone );
	m_Panels.AddToTail( pUser );
	m_Panels.AddToTail( pHeight );
	m_Panels.AddToTail( pWeight );
	m_Panels.AddToTail( pSafeDay );

	engine->ServerCmd( "playbootupsound\n" );

	KeyValues *pKV = new KeyValues( "BootupSeqDataFile" );
	if ( pKV->LoadFromFile( g_pFullFileSystem, "scripts/HudLayout.res" ) )
	{
		KeyValues *pActivation = pKV->FindKey( "CBootUpSequenceActivation" );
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
	pKV->deleteThis();
}

void CHudBootUpSequence::FireGameEvent( IGameEvent *event )
{
	if ( event->GetInt( "itemid" ) != 25 )
		return;

	if ( g_pGameRules->IsMultiplayer() )
		return;

	if ( V_strcmp( engine->GetLevelName(), "maps/bm_c1a0a.bsp" ) )
		return;

	C_BaseEntity *pEntity = ClientEntityList().GetBaseEntity( engine->GetPlayerForUserID( event->GetInt( "userid" ) ) );
	if ( pEntity && pEntity->IsPlayer() && pEntity == C_BasePlayer::GetLocalPlayer() )
		Start();
}

void CHudBootUpSequence::LevelShutdown()
{
	if ( m_bStarted && !m_bFinished )
		hidehud.SetValue( hidehud.GetInt() & ~( HIDEHUD_BOOTUP_TEXT | HIDEHUD_BOOTUP | HIDEHUD_BOOTUP_DONE ) );

	m_flStartTime = -1.0f;
	m_bStarted = false;
	m_bFinished = false;
	ClearPanels();

	AnimationController *pController = GetAnimationController();
	if ( pController )
		pController->CancelAllAnimations();

	m_cSuitColor = Color( 0, 0, 0, 0 );
}

void CHudBootUpSequence::OnThink()
{
	if ( m_bStarted && m_flStartTime + 45.0 < gpGlobals->curtime )
	{
		m_bFinished = true;
		ClearPanels();
		hidehud.SetValue( hidehud.GetInt() & ~HIDEHUD_BOOTUP_DONE );
	}
}
