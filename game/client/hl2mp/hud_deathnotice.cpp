// integration 9: bms-win-r3 (MSVC 2013) and bms-ccl-hud (Linux GCC) matched different source forms of this TU; keep both measured results.
#ifdef _MSC_VER
//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Draws the multiplayer death notices: a queue of "X killed Y" entries with the
//			weapon icon, plus domination and revenge notices
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "c_playerresource.h"
#include "gamerules.h"
#include "bms_shareddefs.h"
#include "hud_imagecache.h"
#include "hud_bms_player.h"
#include <vgui_controls/Controls.h>
#include <vgui_controls/Panel.h>
#include <vgui_controls/Label.h>
#include <vgui/ISurface.h>
#include <KeyValues.h>
#include "vgui_controls/QueuePanel.h"
#include <sstream>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

// Builds a wide string out of narrow pieces.
class CWideStringBuilder
{
public:
#ifdef _MSC_VER
	FORCEINLINE CWideStringBuilder &operator<<( const char *value )
	{
		m_Stream << value;
		return *this;
	}
#else
	template < typename T >
	CWideStringBuilder &operator<<( const T &value )
	{
		m_Stream << value;
		return *this;
	}
#endif

	std::wstring Get() const
	{
		return m_Stream.str();
	}

private:
	std::wstringstream m_Stream;
};

class CBaseDeathNoticeLabel : public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CBaseDeathNoticeLabel, Panel );
public:
	CBaseDeathNoticeLabel( Panel *parent, const char *panelName, bool bSelf ) : BaseClass( parent, panelName )
	{
		m_bSelf = bSelf;
	}

	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );

		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clr = m_cDefText;
		if ( pPlayer && g_pGameRules && g_pGameRules->IsTeamplay() )
			pPlayer->GetTeamColor( clr );

		m_cDefTextOpaque = Color( clr.r(), clr.g(), clr.b(), 255 );
		m_cSelfBackground = Color( clr.r(), clr.g(), clr.b(), m_cBackgroundSelfAlpha );
	}

	virtual void Paint()
	{
		surface()->DrawSetColor( m_bSelf ? m_cSelfBackground : m_cBackground );
		surface()->DrawFilledRect( m_iBackgroundX0, m_iBackgroundY0, m_iBackgroundX1, m_iBackgroundY1 );
	}

protected:
#ifdef _MSC_VER
	FORCEINLINE
#endif
	void SetBackgroundLeft( int x )
	{
		int x0 = x - m_iPadding * 2;
		int x1 = GetWide();
		int y1 = GetTall();
		m_iBackgroundX0 = x0;
		m_iBackgroundX1 = x1;
		m_iBackgroundY0 = 0;
		m_iBackgroundY1 = y1;
	}

	CPanelAnimationVar( Color, m_cBackground, "BackgroundColor", "0 0 0 127" );
	CPanelAnimationVar( Color, m_cDefText, "DefaultTextColor", "0 0 0 255" );
	CPanelAnimationVar( int, m_cBackgroundSelfAlpha, "BackgroundSelfAlpha", "25" );
	CPanelAnimationVar( Color, m_cTextSelf, "TextColorSelf", "255 0 0 255" );
	CPanelAnimationVar( int, m_iPadding, "Padding", "5" );

	bool	m_bSelf;
	Color	m_cSelfBackground;
	Color	m_cDefTextOpaque;
	int		m_iBackgroundX0;
	int		m_iBackgroundX1;
	int		m_iBackgroundY0;
	int		m_iBackgroundY1;
};

class CHudDominationNoticeLabel : public CBaseDeathNoticeLabel
{
	DECLARE_CLASS_SIMPLE( CHudDominationNoticeLabel, CBaseDeathNoticeLabel );
public:
	CHudDominationNoticeLabel( Panel *parent, bool bSelf, const char *pszAttacker, const char *pszAction, const char *pszVictim ) :
		BaseClass( parent, "CHudDominationNoticeLabel", bSelf )
	{
		V_snprintf( m_szText, sizeof( m_szText ) - 1, "%s %s %s", pszAttacker, pszAction, pszVictim );
		m_pLabel = NULL;
	}

	~CHudDominationNoticeLabel()
	{
		if ( m_pLabel )
		{
			delete m_pLabel;
			m_pLabel = NULL;
		}
	}

	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );
		SetPaintBackgroundEnabled( false );

		m_pLabel = new Label( this, "", m_szText );
		m_pLabel->SetContentAlignment( Label::a_east );

		int wide, tall;
		m_pLabel->GetContentSize( wide, tall );
		m_pLabel->SetSize( wide, tall );
		int x = GetWide() - wide - m_iPadding;
		m_pLabel->SetPos( x, ( GetTall() - tall ) / 2 );

#ifdef _MSC_VER
		int x0 = GetWide() - m_iPadding * 2 - wide;
		int x1 = GetWide();
		int y1 = GetTall();
		m_iBackgroundX0 = x0;
		m_iBackgroundX1 = x1;
		m_iBackgroundY0 = 0;
		m_iBackgroundY1 = y1;
#else
		SetBackgroundLeft( GetWide() - wide );
#endif
	}

	virtual void Paint()
	{
		m_pLabel->SetFgColor( m_bSelf ? m_cTextSelf : m_cDefTextOpaque );
		BaseClass::Paint();
	}

private:
	char	m_szText[256];
	Label	*m_pLabel;
};

class CHudDeathNoticeLabel : public CBaseDeathNoticeLabel
{
	DECLARE_CLASS_SIMPLE( CHudDeathNoticeLabel, CBaseDeathNoticeLabel );
public:
	CHudDeathNoticeLabel( Panel *parent, bool bSelf, const char *pszAttacker, const char *pszWeapon, const char *pszVictim, Color clrAttacker, Color clrVictim ) :
		BaseClass( parent, "CHudDeathNoticeLabel", bSelf )
	{
		m_pLabels[0] = NULL;
		m_pLabels[1] = NULL;
		m_bHasIcon = false;
		m_iIconTexture = -1;
		m_szWeapon[0] = 0;
		m_szAttacker[0] = 0;
		m_szVictim[0] = 0;
		m_cAttacker = clrAttacker;
		m_cVictim = clrVictim;

		if ( pszWeapon )
			Q_strcpy( m_szWeapon, pszWeapon );
		if ( pszAttacker )
			Q_strcpy( m_szAttacker, pszAttacker );
		if ( pszVictim )
			Q_strcpy( m_szVictim, pszVictim );
	}

	virtual ~CHudDeathNoticeLabel();

	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );
		SetPaintBackgroundEnabled( false );

		if ( strcmp( m_szAttacker, m_szVictim ) != 0 )
		{
			if ( m_szWeapon[0] && m_szAttacker[0] )
			{
				CreateWeaponDeathNotice( m_szAttacker, m_szWeapon, m_szVictim );
			}
			else if ( !m_szWeapon[0] && m_szAttacker[0] )
			{
				CreateTextDeathNotice( m_szAttacker, m_szVictim );
			}
			else
			{
				CreateSuicideDeathNotice( m_szVictim );
			}
		}
		else
		{
			CreateSuicideDeathNotice( m_szVictim );
		}
	}

	virtual void Paint()
	{
		if ( m_pLabels[1] )
			m_pLabels[1]->SetFgColor( m_cVictim );
		if ( m_pLabels[0] )
			m_pLabels[0]->SetFgColor( m_cAttacker );

		BaseClass::Paint();

		if ( m_bHasIcon )
		{
			surface()->DrawSetTexture( m_iIconTexture );
			surface()->DrawSetColor( m_cDefTextOpaque );
			surface()->DrawTexturedRect( m_iIconX0, m_iIconY0, m_iIconX1, m_iIconY1 );
		}
	}

private:
#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void GetWeaponClassname( const char *pszWeapon, char *pszOut, int nLen )
	{
		if ( !strcmp( pszWeapon, "bolt" ) )
		{
			const char *pSrc = "weapon_crossbow";
			char *pDst = pszOut;
			while ( ( *pDst++ = *pSrc++ ) != 0 ) {}
		}
		else if ( !strcmp( pszWeapon, "hornet" ) )
		{
			const char *pSrc = "weapon_hivehand";
			char *pDst = pszOut;
			while ( ( *pDst++ = *pSrc++ ) != 0 ) {}
		}
		else if ( !strcmp( pszWeapon, "mp5_contact" ) )
		{
			const char *pSrc = "weapon_mp5";
			char *pDst = pszOut;
			while ( ( *pDst++ = *pSrc++ ) != 0 ) {}
		}
		else
		{
			const char *pSrc = "weapon_";
			char *pDst = pszOut;
			while ( ( *pDst++ = *pSrc++ ) != 0 ) {}
			V_strncat( pszOut, pszWeapon, nLen, COPY_ALL_CHARACTERS );
		}
	}

#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void CreateTextDeathNotice( const char *pszAttacker, const char *pszVictim )
	{
#ifdef _MSC_VER
		std::wstring text = std::move( ( CWideStringBuilder() << pszAttacker << " killed " << pszVictim ).Get() );
#else
		std::wstring text = ( CWideStringBuilder() << pszAttacker << " killed " << pszVictim ).Get();
#endif
		CreateEntryLabel( text.c_str() );
	}

#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void CreateSuicideDeathNotice( const char *pszVictim )
	{
		const char *pszVerb = " suicided";
		if ( !strcmp( m_szWeapon, "frag" ) || !strcmp( m_szWeapon, "rpg" ) || !strcmp( m_szWeapon, "satchel" ) || !strcmp( m_szWeapon, "tripmine" ) )
			pszVerb = " exploded";
#ifdef _MSC_VER
		std::wstring text = std::move( ( CWideStringBuilder() << pszVictim << pszVerb ).Get() );
#else
		std::wstring text = ( CWideStringBuilder() << pszVictim << pszVerb ).Get();
#endif
		CreateEntryLabel( text.c_str() );
	}

#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void CreateWeaponDeathNotice( const char *pszAttacker, const char *pszWeapon, const char *pszVictim )
	{
		char szClassname[128];
		GetWeaponClassname( pszWeapon, szClassname, sizeof( szClassname ) );

		int iWeaponID = ClassnameToWeaponID( szClassname );
		if ( iWeaponID == -1 )
		{
			Msg( "Failed to find weapon ID for class \"%s\"\n", pszWeapon );
			iWeaponID = -1;
		}

		m_iIconTexture = ( iWeaponID != -1 ) ? GetHudImageTextureID( HUDIMAGE_WEAPON, iWeaponID ) : -1;
		if ( m_iIconTexture == -1 )
		{
			Msg( "Failed to find texture for weapon class \"%s\" (id %d)\n", pszWeapon, iWeaponID );
			CreateTextDeathNotice( pszAttacker, pszVictim );
			return;
		}

		int x = GetWide() - m_iPadding;
		m_bHasIcon = true;

		{
			int labelTall, labelWide;
			m_pLabels[1] = new Label( this, "VictimLabel", pszVictim );
			m_pLabels[1]->SetContentAlignment( Label::a_east );
			m_pLabels[1]->GetContentSize( labelWide, labelTall );
			m_pLabels[1]->SetSize( labelWide, labelTall );
			x -= labelWide;
			m_pLabels[1]->SetPos( x, ( GetTall() - labelTall ) / 2 );
		}

		{
			float flScaleX = 1.0f;
			float flScaleY = 1.0f;
			GetHudImageScale( HUDIMAGE_WEAPON, iWeaponID, &flScaleX, &flScaleY );
			int iconTall = RoundFloatToInt( GetTall() * flScaleY );
			int iconWide = RoundFloatToInt( flScaleX * 2.857143f * iconTall );
			x -= iconWide + m_iPadding;
			m_iIconX0 = x;
			m_iIconY0 = ( GetTall() - iconTall ) / 2;
			m_iIconX1 = m_iIconX0 + iconWide;
			m_iIconY1 = m_iIconY0 + iconTall;
		}

		x -= m_iPadding;
		{
			int labelWide, labelTall;
			m_pLabels[0] = new Label( this, "AttackerLabel", pszAttacker );
			m_pLabels[0]->SetContentAlignment( Label::a_east );
			m_pLabels[0]->GetContentSize( labelWide, labelTall );
			m_pLabels[0]->SetSize( labelWide, labelTall );
			x -= labelWide;
			m_pLabels[0]->SetPos( x, ( GetTall() - labelTall ) / 2 );
		}

		SetBackgroundLeft( x );
	}

#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void CreateEntryLabel( const wchar_t *pszText )
	{
		m_pLabels[0] = new Label( this, "CHudDeathNoticeEntry", pszText );
		m_pLabels[0]->SetContentAlignment( Label::a_east );

		int wide, tall;
		m_pLabels[0]->GetContentSize( wide, tall );
		m_pLabels[0]->SetSize( wide, tall );
		m_pLabels[0]->SetPos( GetWide() - wide - m_iPadding, ( GetTall() - tall ) / 2 );

		int x0 = GetWide() - m_iPadding * 2 - wide;
		int x1 = GetWide();
		int y1 = GetTall();
		m_iBackgroundX0 = x0;
		m_iBackgroundX1 = x1;
		m_iBackgroundY0 = 0;
		m_iBackgroundY1 = y1;

		m_pLabels[0]->SetFgColor( m_cDefTextOpaque );
	}

	char	m_szWeapon[128];
	char	m_szAttacker[128];
	char	m_szVictim[128];
	Color	m_cAttacker;
	Color	m_cVictim;
	Label	*m_pLabels[2];
	bool	m_bHasIcon;
	int		m_iIconTexture;
	int		m_iIconX0;
	int		m_iIconX1;
	int		m_iIconY0;
	int		m_iIconY1;
};

CHudDeathNoticeLabel::~CHudDeathNoticeLabel()
{
	for ( int i = 0; i < 2; i++ )
	{
		if ( m_pLabels[i] )
		{
			delete m_pLabels[i];
			m_pLabels[i] = NULL;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CHudDeathNotice : public CHudElement, public vgui::QueuePanel
{
	DECLARE_CLASS_SIMPLE( CHudDeathNotice, Panel );
public:
	CHudDeathNotice( const char *pElementName ) : CHudElement( pElementName ), QueuePanel( g_pClientMode->GetViewport(), pElementName )
	{
		SetHiddenBits( HIDEHUD_MISCSTATUS );
		UnregisterForRenderGroup( "nopostprocess" );
	}

	virtual void Init()
	{
		ListenForGameEvent( "player_death" );
		ListenForGameEvent( "player_dominated" );
		ListenForGameEvent( "player_revenge" );
	}

	virtual void VidInit()
	{
		RemoveAllPanels();
	}

	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );
		SetPaintBackgroundEnabled( false );
	}

	virtual void FireGameEvent( IGameEvent *event )
	{
		if ( !Q_strcmp( event->GetName(), "player_death" ) )
		{
			OnPlayerDeath( event );
		}
		else if ( !Q_strcmp( event->GetName(), "player_dominated" ) )
		{
			OnPlayerDominated( event );
		}
		else if ( !Q_strcmp( event->GetName(), "player_revenge" ) )
		{
			OnPlayerRevenge( event );
		}
	}

private:
	void OnPlayerDeath( IGameEvent *event )
	{
		int iUserID = event->GetInt( "userid" );
		int iAttacker = event->GetInt( "attacker" );
		const char *pszVictim = GetPlayerNameForUserID( iUserID );
		if ( !pszVictim || !g_PR )
			return;

		const char *pszAttacker = GetPlayerNameForUserID( iAttacker );
		const char *pszWeapon = event->GetString( "weapon", "" );
		bool bSelf = IsLocalPlayer( iUserID ) || IsLocalPlayer( iAttacker );
		Color clrAttacker = g_PR->GetTeamColor( g_PR->GetTeam( engine->GetPlayerForUserID( iAttacker ) ) );
		Color clrVictim = g_PR->GetTeamColor( g_PR->GetTeam( engine->GetPlayerForUserID( iUserID ) ) );

		CHudDeathNoticeLabel *pLabel = new CHudDeathNoticeLabel( this, bSelf, pszAttacker, pszWeapon, pszVictim, clrAttacker, clrVictim );
		AddLabel( pLabel, "CHudDeathNoticeLabel" );
	}

	bool IsLocalPlayer( int iUserID )
	{
		return g_PR->IsLocalPlayer( engine->GetPlayerForUserID( iUserID ) );
	}

	void OnPlayerDominated( IGameEvent *event )
	{
		const char *pszAttacker = GetPlayerNameForUserID( event->GetInt( "attacker" ) );
		const char *pszVictim = GetPlayerNameForUserID( event->GetInt( "dominated" ) );
		if ( pszAttacker && pszVictim && g_PR )
		{
			bool bSelf = IsLocalPlayer( event->GetInt( "attacker" ) ) || IsLocalPlayer( event->GetInt( "dominated" ) );
			CHudDominationNoticeLabel *pLabel = new CHudDominationNoticeLabel( this, bSelf, pszAttacker, "IS DOMINATING", pszVictim );
			AddLabel( pLabel, "CHudDominationNoticeLabel" );
		}
	}

	void OnPlayerRevenge( IGameEvent *event )
	{
		const char *pszAttacker = GetPlayerNameForUserID( event->GetInt( "attacker" ) );
		const char *pszVictim = GetPlayerNameForUserID( event->GetInt( "victim" ) );
		if ( pszAttacker && pszVictim && g_PR )
		{
			bool bSelf = IsLocalPlayer( event->GetInt( "attacker" ) ) || IsLocalPlayer( event->GetInt( "dominated" ) );
			CHudDominationNoticeLabel *pLabel = new CHudDominationNoticeLabel( this, bSelf, pszAttacker, "GOT REVENGE ON", pszVictim );
			AddLabel( pLabel, "CHudDominationNoticeLabel" );
		}
	}

	static const char *GetPlayerNameForUserID( int iUserID )
	{
		if ( g_PR )
		{
			int iPlayer = engine->GetPlayerForUserID( iUserID );
			if ( iPlayer )
				return g_PR->GetPlayerName( iPlayer );
		}
		return NULL;
	}

	void AddDeathNotice( bool bSelf, const char *pszWeapon, const char *pszAttacker, const char *pszVictim, Color clrAttacker, Color clrVictim )
	{
		CHudDeathNoticeLabel *pLabel = new CHudDeathNoticeLabel( this, bSelf, pszAttacker, pszWeapon, pszVictim, clrAttacker, clrVictim );
		AddLabel( pLabel, "CHudDeathNoticeLabel" );
	}

	void AddLabel( Panel *pLabel, const char *pszLayoutName )
	{
		if ( gHUD.m_pHudLayout )
		{
			KeyValues *pSettings = gHUD.m_pHudLayout->FindKey( pszLayoutName );
			if ( pSettings )
				pLabel->ApplySettings( pSettings );
		}
		AddPanel( pLabel );
	}
};

DECLARE_HUDELEMENT( CHudDeathNotice );

#ifndef _WIN32
static_assert( sizeof( CBaseDeathNoticeLabel ) == 0x198, "retail layout" );
static_assert( sizeof( CHudDominationNoticeLabel ) == 0x2a0, "retail operator new size" );
static_assert( sizeof( CHudDeathNoticeLabel ) == 0x344, "retail operator new size" );
static_assert( sizeof( CHudDeathNotice ) == 0x1b8, "retail operator new size" );
#endif
#else // !_MSC_VER
//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Draws the multiplayer death notices: a queue of "X killed Y" entries with the
//			weapon icon, plus domination and revenge notices
//
// $NoKeywords: $
//=============================================================================//
#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "c_playerresource.h"
#include "gamerules.h"
#include "bms_shareddefs.h"
#include "hud_imagecache.h"
#include "hud_bms_player.h"
#include <vgui_controls/Controls.h>
#include <vgui_controls/Panel.h>
#include <vgui_controls/Label.h>
#include <vgui/ISurface.h>
#include <KeyValues.h>
#include "vgui_controls/QueuePanel.h"
#include <sstream>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

// Builds a wide string out of narrow pieces.
class CWideStringBuilder
{
public:
	template < typename T >
	CWideStringBuilder &operator<<( const T &value )
	{
		m_Stream << value;
		return *this;
	}

	std::wstring Get() const
	{
		return m_Stream.str();
	}

private:
	std::wstringstream m_Stream;
};

class CBaseDeathNoticeLabel : public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CBaseDeathNoticeLabel, Panel );
public:
	CBaseDeathNoticeLabel( Panel *parent, const char *panelName, bool bSelf ) : BaseClass( parent, panelName )
	{
		m_bSelf = bSelf;
	}

	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );

		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clr = m_cDefText;
		if ( pPlayer && g_pGameRules && g_pGameRules->IsTeamplay() )
			pPlayer->GetTeamColor( clr );

		m_cDefTextOpaque = Color( clr.r(), clr.g(), clr.b(), 255 );
		m_cSelfBackground = Color( clr.r(), clr.g(), clr.b(), m_cBackgroundSelfAlpha );
	}

	virtual void Paint()
	{
		surface()->DrawSetColor( m_bSelf ? m_cSelfBackground : m_cBackground );
		surface()->DrawFilledRect( m_iBackgroundX0, m_iBackgroundY0, m_iBackgroundX1, m_iBackgroundY1 );
	}

protected:
	void SetBackgroundLeft( int x )
	{
		int x0 = x - m_iPadding * 2;
		int x1 = GetWide();
		int y1 = GetTall();
		m_iBackgroundX0 = x0;
		m_iBackgroundX1 = x1;
		m_iBackgroundY0 = 0;
		m_iBackgroundY1 = y1;
	}

	CPanelAnimationVar( Color, m_cBackground, "BackgroundColor", "0 0 0 127" );
	CPanelAnimationVar( Color, m_cDefText, "DefaultTextColor", "0 0 0 255" );
	CPanelAnimationVar( int, m_cBackgroundSelfAlpha, "BackgroundSelfAlpha", "25" );
	CPanelAnimationVar( Color, m_cTextSelf, "TextColorSelf", "255 0 0 255" );
	CPanelAnimationVar( int, m_iPadding, "Padding", "5" );

	bool	m_bSelf;
	Color	m_cSelfBackground;
	Color	m_cDefTextOpaque;
	int		m_iBackgroundX0;
	int		m_iBackgroundX1;
	int		m_iBackgroundY0;
	int		m_iBackgroundY1;
};

class CHudDominationNoticeLabel : public CBaseDeathNoticeLabel
{
	DECLARE_CLASS_SIMPLE( CHudDominationNoticeLabel, CBaseDeathNoticeLabel );
public:
	CHudDominationNoticeLabel( Panel *parent, bool bSelf, const char *pszAttacker, const char *pszAction, const char *pszVictim ) :
		BaseClass( parent, "CHudDominationNoticeLabel", bSelf )
	{
		V_snprintf( m_szText, sizeof( m_szText ) - 1, "%s %s %s", pszAttacker, pszAction, pszVictim );
		m_pLabel = NULL;
	}

	~CHudDominationNoticeLabel()
	{
		if ( m_pLabel )
		{
			delete m_pLabel;
			m_pLabel = NULL;
		}
	}

	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );
		SetPaintBackgroundEnabled( false );

		m_pLabel = new Label( this, "", m_szText );
		m_pLabel->SetContentAlignment( Label::a_east );

		int wide, tall;
		m_pLabel->GetContentSize( wide, tall );
		m_pLabel->SetSize( wide, tall );
		int x = GetWide() - wide - m_iPadding;
		m_pLabel->SetPos( x, ( GetTall() - tall ) / 2 );

		SetBackgroundLeft( GetWide() - wide );
	}

	virtual void Paint()
	{
		m_pLabel->SetFgColor( m_bSelf ? m_cTextSelf : m_cDefTextOpaque );
		BaseClass::Paint();
	}

private:
	char	m_szText[256];
	Label	*m_pLabel;
};

class CHudDeathNoticeLabel : public CBaseDeathNoticeLabel
{
	DECLARE_CLASS_SIMPLE( CHudDeathNoticeLabel, CBaseDeathNoticeLabel );
public:
	CHudDeathNoticeLabel( Panel *parent, bool bSelf, const char *pszWeapon, const char *pszAttacker, const char *pszVictim, Color clrAttacker, Color clrVictim ) :
		BaseClass( parent, "CHudDeathNoticeLabel", bSelf ), m_cAttacker( clrAttacker ), m_cVictim( clrVictim ),
		m_pAttackerLabel( NULL ), m_pVictimLabel( NULL ), m_bHasIcon( false ), m_iIconTexture( -1 )
	{
		m_szWeapon[0] = 0;
		m_szAttacker[0] = 0;
		m_szVictim[0] = 0;

		if ( pszWeapon )
			strcpy( m_szWeapon, pszWeapon );
		if ( pszAttacker )
			strcpy( m_szAttacker, pszAttacker );
		strcpy( m_szVictim, pszVictim );
	}

	~CHudDeathNoticeLabel()
	{
		if ( m_pAttackerLabel )
		{
			delete m_pAttackerLabel;
			m_pAttackerLabel = NULL;
		}
		if ( m_pVictimLabel )
		{
			delete m_pVictimLabel;
			m_pVictimLabel = NULL;
		}
	}

	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );
		SetPaintBackgroundEnabled( false );

		if ( !strcmp( m_szAttacker, m_szVictim ) )
		{
			std::wstring text = ( CWideStringBuilder() << m_szVictim << GetSuicideVerb() ).Get();
			CreateEntryLabel( text.c_str() );
		}
		else if ( m_szWeapon[0] && m_szAttacker[0] )
		{
			char szClassname[128];
			if ( !strcmp( m_szWeapon, "bolt" ) )
			{
				strcpy( szClassname, "weapon_crossbow" );
			}
			else if ( !strcmp( m_szWeapon, "hornet" ) )
			{
				strcpy( szClassname, "weapon_hivehand" );
			}
			else if ( !strcmp( m_szWeapon, "mp5_contact" ) )
			{
				strcpy( szClassname, "weapon_mp5" );
			}
			else
			{
				strcpy( szClassname, "weapon_" );
				V_strncat( szClassname, m_szWeapon, sizeof( szClassname ), COPY_ALL_CHARACTERS );
			}

			int iWeaponID = ClassnameToWeaponID( szClassname );
			if ( iWeaponID == -1 )
			{
				Msg( "Failed to find weapon ID for class \"%s\"\n", m_szWeapon );
				m_iIconTexture = -1;
			}
			else
			{
				m_iIconTexture = GetHudImageTextureID( HUDIMAGE_WEAPON, iWeaponID );
				if ( m_iIconTexture != -1 )
				{
					int x = GetWide() - m_iPadding;
					m_bHasIcon = true;

					m_pVictimLabel = new Label( this, "VictimLabel", m_szVictim );
					m_pVictimLabel->SetContentAlignment( Label::a_east );
					{
						int labelWide, labelTall;
						m_pVictimLabel->GetContentSize( labelWide, labelTall );
						m_pVictimLabel->SetSize( labelWide, labelTall );
						x -= labelWide;
						m_pVictimLabel->SetPos( x, ( GetTall() - labelTall ) / 2 );
					}

					{
						float flScaleX = 1.0f, flScaleY = 1.0f;
						GetHudImageScale( HUDIMAGE_WEAPON, iWeaponID, &flScaleX, &flScaleY );
						int iconTall = RoundFloatToInt( GetTall() * flScaleY );
						int iconWide = RoundFloatToInt( flScaleX * 2.857143f * iconTall );
						x -= iconWide + m_iPadding;
						m_iIconX0 = x;
						m_iIconY0 = ( GetTall() - iconTall ) / 2;
						m_iIconX1 = m_iIconX0 + iconWide;
						m_iIconY1 = m_iIconY0 + iconTall;
					}

					x -= m_iPadding;
					m_pAttackerLabel = new Label( this, "AttackerLabel", m_szAttacker );
					m_pAttackerLabel->SetContentAlignment( Label::a_east );
					{
						int labelWide, labelTall;
						m_pAttackerLabel->GetContentSize( labelWide, labelTall );
						m_pAttackerLabel->SetSize( labelWide, labelTall );
						x -= labelWide;
						m_pAttackerLabel->SetPos( x, ( GetTall() - labelTall ) / 2 );
					}

					SetBackgroundLeft( x );
					return;
				}
			}

			Msg( "Failed to find texture for weapon class \"%s\" (id %d)\n", m_szWeapon, iWeaponID );

			std::wstring text = ( CWideStringBuilder() << m_szAttacker << " killed " << m_szVictim ).Get();
			CreateEntryLabel( text.c_str() );
		}
		else if ( !m_szAttacker[0] )
		{
			std::wstring text = ( CWideStringBuilder() << m_szVictim << GetSuicideVerb() ).Get();
			CreateEntryLabel( text.c_str() );
		}
		else
		{
			std::wstring text = ( CWideStringBuilder() << m_szAttacker << " killed " << m_szVictim ).Get();
			CreateEntryLabel( text.c_str() );
		}
	}

	virtual void Paint()
	{
		if ( m_pVictimLabel )
			m_pVictimLabel->SetFgColor( m_cVictim );
		if ( m_pAttackerLabel )
			m_pAttackerLabel->SetFgColor( m_cAttacker );

		BaseClass::Paint();

		if ( m_bHasIcon )
		{
			surface()->DrawSetTexture( m_iIconTexture );
			surface()->DrawSetColor( m_cDefTextOpaque );
			surface()->DrawTexturedRect( m_iIconX0, m_iIconY0, m_iIconX1, m_iIconY1 );
		}
	}

private:
	const char *GetSuicideVerb()
	{
		if ( !strcmp( m_szWeapon, "frag" ) || !strcmp( m_szWeapon, "rpg" ) || !strcmp( m_szWeapon, "satchel" ) || !strcmp( m_szWeapon, "tripmine" ) )
			return " exploded";
		return " suicided";
	}

	FORCEINLINE void CreateEntryLabel( const wchar_t *pszText )
	{
		m_pAttackerLabel = new Label( this, "CHudDeathNoticeEntry", pszText );
		m_pAttackerLabel->SetContentAlignment( Label::a_east );

		int wide, tall;
		m_pAttackerLabel->GetContentSize( wide, tall );
		m_pAttackerLabel->SetSize( wide, tall );
		m_pAttackerLabel->SetPos( GetWide() - wide - m_iPadding, ( GetTall() - tall ) / 2 );

		SetBackgroundLeft( GetWide() - wide );

		m_pAttackerLabel->SetFgColor( m_cDefTextOpaque );
	}

	char	m_szWeapon[128];
	char	m_szAttacker[128];
	char	m_szVictim[128];
	Color	m_cAttacker;
	Color	m_cVictim;
	Label	*m_pAttackerLabel;
	Label	*m_pVictimLabel;
	bool	m_bHasIcon;
	int		m_iIconTexture;
	int		m_iIconX0;
	int		m_iIconX1;
	int		m_iIconY0;
	int		m_iIconY1;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CHudDeathNotice : public CHudElement, public vgui::QueuePanel
{
	DECLARE_CLASS_SIMPLE( CHudDeathNotice, Panel );
public:
	CHudDeathNotice( const char *pElementName ) : CHudElement( pElementName ), QueuePanel( g_pClientMode->GetViewport(), "CHudDeathNotice" )
	{
		SetHiddenBits( HIDEHUD_MISCSTATUS );
		UnregisterForRenderGroup( "nopostprocess" );
	}

	virtual void Init()
	{
		ListenForGameEvent( "player_death" );
		ListenForGameEvent( "player_dominated" );
		ListenForGameEvent( "player_revenge" );
	}

	virtual void VidInit()
	{
		RemoveAllPanels();
	}

	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );
		SetPaintBackgroundEnabled( false );
	}

	virtual void FireGameEvent( IGameEvent *event )
	{
		if ( !strcmp( event->GetName(), "player_death" ) )
		{
			OnPlayerDeath( event );
		}
		else if ( !strcmp( event->GetName(), "player_dominated" ) )
		{
			OnPlayerDominated( event );
		}
		else if ( !strcmp( event->GetName(), "player_revenge" ) )
		{
			OnPlayerRevenge( event );
		}
	}

private:
	void OnPlayerDeath( IGameEvent *event );

	static bool IsLocalPlayer( int iUserID )
	{
		return g_PR->IsLocalPlayer( engine->GetPlayerForUserID( iUserID ) );
	}

	void OnPlayerDominated( IGameEvent *event )
	{
		const char *pszAttacker = GetPlayerNameForUserID( event->GetInt( "attacker" ) );
		const char *pszVictim = GetPlayerNameForUserID( event->GetInt( "dominated" ) );
		if ( pszAttacker && pszVictim && g_PR )
		{
			bool bSelf = IsLocalPlayer( event->GetInt( "attacker" ) ) || IsLocalPlayer( event->GetInt( "dominated" ) );
			CHudDominationNoticeLabel *pLabel = new CHudDominationNoticeLabel( this, bSelf, pszAttacker, "IS DOMINATING", pszVictim );
			AddLabel( pLabel, "CHudDominationNoticeLabel" );
		}
	}

	void OnPlayerRevenge( IGameEvent *event )
	{
		const char *pszAttacker = GetPlayerNameForUserID( event->GetInt( "attacker" ) );
		const char *pszVictim = GetPlayerNameForUserID( event->GetInt( "victim" ) );
		if ( pszAttacker && pszVictim && g_PR )
		{
			bool bSelf = IsLocalPlayer( event->GetInt( "attacker" ) ) || IsLocalPlayer( event->GetInt( "dominated" ) );
			CHudDominationNoticeLabel *pLabel = new CHudDominationNoticeLabel( this, bSelf, pszAttacker, "GOT REVENGE ON", pszVictim );
			AddLabel( pLabel, "CHudDominationNoticeLabel" );
		}
	}

	static const char *GetPlayerNameForUserID( int iUserID )
	{
		if ( g_PR )
		{
			int iPlayer = engine->GetPlayerForUserID( iUserID );
			if ( iPlayer )
				return g_PR->GetPlayerName( iPlayer );
		}
		return NULL;
	}

	void AddLabel( Panel *pLabel, const char *pszLayoutName )
	{
		if ( gHUD.m_pHudLayout )
		{
			KeyValues *pSettings = gHUD.m_pHudLayout->FindKey( pszLayoutName );
			if ( pSettings )
				pLabel->ApplySettings( pSettings );
		}
		AddPanel( pLabel );
	}
};

DECLARE_HUDELEMENT( CHudDeathNotice );

void CHudDeathNotice::OnPlayerDeath( IGameEvent *event )
{
	int iUserID = event->GetInt( "userid" );
	int iAttacker = event->GetInt( "attacker" );
	const char *pszVictim = GetPlayerNameForUserID( iUserID );
	if ( !pszVictim || !g_PR )
		return;

	const char *pszAttacker = GetPlayerNameForUserID( iAttacker );
	const char *pszWeapon = event->GetString( "weapon", "" );
	bool bSelf = IsLocalPlayer( iUserID ) || IsLocalPlayer( iAttacker );
	Color clrAttacker = g_PR->GetTeamColor( g_PR->GetTeam( engine->GetPlayerForUserID( iAttacker ) ) );
	Color clrVictim = g_PR->GetTeamColor( g_PR->GetTeam( engine->GetPlayerForUserID( iUserID ) ) );

	CHudDeathNoticeLabel *pLabel = new CHudDeathNoticeLabel( this, bSelf, pszWeapon, pszAttacker, pszVictim, clrAttacker, clrVictim );
	AddLabel( pLabel, "CHudDeathNoticeLabel" );
}

#ifdef POSIX
static_assert( sizeof( CBaseDeathNoticeLabel ) == 0x198, "retail layout" );
#endif
#ifdef POSIX
static_assert( sizeof( CHudDominationNoticeLabel ) == 0x2a0, "retail operator new size" );
#endif
#ifdef POSIX
static_assert( sizeof( CHudDeathNoticeLabel ) == 0x344, "retail operator new size" );
#endif
#ifdef POSIX
static_assert( sizeof( CHudDeathNotice ) == 0x1b8, "retail operator new size" );
#endif
#endif // _MSC_VER
