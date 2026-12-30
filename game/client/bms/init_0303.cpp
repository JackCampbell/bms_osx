//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: long jump module HUD, both blocks in scripts/hudlayout.res. CHudLongJump: three charge bars and the
//			module icon, shown while the player has the module. CHudLongJumpImpactCompensation: the
//			"landing jets" hint (#BMS_Hint_LandingJets) shown when the module cancels fall damage. Colours are
//			"Red" and "OrangeBright" of the client scheme, or the team colour in team games.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "c_baseplayer.h"
#include "c_bms_player.h"
#include "bm_mp_teamplay_gamerules.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Panel.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui/ILocalize.h"
#include "mathlib/vector4d.h"
#include "clientmode_bmsnormal.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;


// Not used: the code below reads C_BlackMesaPlayer::m_JumpData.
// m_flLongJumpMana is the charge, 0 to 100.
struct BlackMesaPlayerJumpData_t
{
	byte	m_pad[0x1700];
	bool	m_bCanAirBoost;
	bool	m_bCanDoubleJump;
	bool	m_bHasJumpModule;
	float	m_flNextAirJump;
	float	m_flNextLongJump;
	float	m_flLongJumpMana;
};

static void __MsgFunc_TakeNoFallDamage( bf_read &msg );

class CHudLongJumpImpactCompensation : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudLongJumpImpactCompensation, CHudElement );

public:
	CHudLongJumpImpactCompensation( const char *pElementName ) : CHudElement( pElementName ), vgui::Panel( GetClientModeBlackMesaNormal()->GetViewport(), pElementName )
	{
		m_bTriggered = false;
		m_flDuration = 1.5f;							// seconds the hint takes to fade out
		UnregisterForRenderGroup( "nopostprocess" );
		SetHiddenBits( HIDEHUD_PLAYERDEAD | HIDEHUD_NEEDSUIT | HIDEHUD_INVEHICLE );
		usermessages->HookMessage( "TakeNoFallDamage", __MsgFunc_TakeNoFallDamage );
	}

	virtual void Reset()
	{
		m_flStartTime = 0.0f;
		m_bTriggered = false;
	}

	virtual void ApplySchemeSettings( IScheme *pScheme )
	{
		vgui::Panel::ApplySchemeSettings( pScheme );
		HScheme hClientScheme = scheme()->GetScheme( "ClientScheme" );
	IScheme *pClientScheme = scheme()->GetIScheme( hClientScheme );
		m_hFont = pClientScheme->GetFont( "Default" );
		m_clrText = GetSchemeColor( "OrangeBright", m_clrText, pClientScheme );
	}

	virtual void Paint()
	{
		int alpha = RemapVal( gpGlobals->curtime, m_flStartTime + m_flDuration, m_flStartTime, 0.0f, 255.0f );
		surface()->DrawSetTextFont( m_hFont );
		surface()->DrawSetTextColor( m_clrText.r(), m_clrText.g(), m_clrText.b(), alpha );
		surface()->DrawSetTextPos( 0, 0 );
		const wchar_t *pwszHint = g_pVGuiLocalize->Find( "#BMS_Hint_LandingJets" );
		if ( pwszHint )
			surface()->DrawUnicodeString( pwszHint );
	}

	virtual bool ShouldDraw()
	{
#ifdef _MSC_VER
		if ( m_bTriggered )
		{
			m_flStartTime = gpGlobals->curtime;
			m_bTriggered = false;
			C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
			pPlayer->EmitSound( "Player.LongJump.ImpactCompensation" );
		}

		return m_flDuration + m_flStartTime > gpGlobals->curtime;
#else
		if ( m_bTriggered )
		{
			float flCurTime = gpGlobals->curtime;
			m_bTriggered = false;
			m_flStartTime = flCurTime;
			C_BlackMesaPlayer::GetLocalBlackMesaPlayer()->EmitSound( "Player.LongJump.ImpactCompensation" );
		}

		return gpGlobals->curtime < m_flStartTime + m_flDuration;
#endif
	}

	vgui::HFont	m_hFont;
	float		m_flStartTime;
	Color		m_clrText;
	bool		m_bTriggered;
	float		m_flDuration;
};

class CHudLongJump : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudLongJump, CHudElement );

public:
	CHudLongJump( const char *pElementName );

	virtual bool ShouldDraw();
	virtual void ApplySchemeSettings( IScheme *pScheme );
	virtual void Paint();
	virtual void BootUp();

private:
	CPanelAnimationVar( int, m_iPadding, "padding", "3" );

	Color	m_clrDim;
	Color	m_clrBright;
	int		m_iIconTexture;
	bool	m_bDenied;
	float	m_flBootUpTime;
	float	m_flUnused1a0;
	int		m_nBootUpStage;
};

DECLARE_HUDELEMENT( CHudLongJump );
DECLARE_HUDELEMENT( CHudLongJumpImpactCompensation );

void CHudLongJump::ApplySchemeSettings( IScheme *pScheme )
{
	vgui::Panel::ApplySchemeSettings( pScheme );
	HScheme hClientScheme = scheme()->GetScheme( "ClientScheme" );
	IScheme *pClientScheme = scheme()->GetIScheme( hClientScheme );
	if ( pClientScheme )
	{
		m_clrDim = GetSchemeColor( "Red", m_clrDim, pClientScheme );
		m_clrBright = GetSchemeColor( "OrangeBright", m_clrBright, pClientScheme );
	}
}

void CHudLongJump::BootUp()
{
	if ( C_BlackMesaPlayer::GetLocalBlackMesaPlayer() )
	{
		m_flBootUpTime = gpGlobals->curtime + 0.7f;		// the fill starts then and takes 2.5 s
		m_nBootUpStage = 1;
	}
}

void CHudLongJump::Paint()
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( !pPlayer )
		return;

	Color clrTeam;
	if ( g_pGameRules->IsTeamplay() )
	{
		if ( !BlackMesaMPTeamplayGameRules()->GetTeamColor( pPlayer->GetTeamNumber(), clrTeam ) )
			clrTeam = m_clrBright;
	}
	else
	{
		clrTeam = m_clrBright;
	}

	int wide, tall;
	GetSize( wide, tall );

	float flCharge = pPlayer->m_JumpData.m_flLongJumpMana;
	if ( m_nBootUpStage > 0 )
	{
		if ( gpGlobals->curtime > m_flBootUpTime )
		{
			if ( m_nBootUpStage == 1 )
			{
				pPlayer->EmitSound( "LongJump.Bootup.Jet_Connects" );
				m_nBootUpStage = 2;
			}

			flCharge = ( ( gpGlobals->curtime - m_flBootUpTime ) / 2.5f ) * 100.0f;
			if ( flCharge > 100.0f )
			{
				flCharge = 100.0f;
				m_nBootUpStage = 0;
			}
		}
		else
		{
			flCharge = 0.0f;
		}
	}

	// Each bar holds a third of the charge and stays red until it is full. The bar next to the icon is the first
	// to fill and the last to empty.
	const float flThird = 100.0f / 3.0f;
	const float flFull = flThird - 0.01f;
	float flCharge3 = ( flCharge > 2.0f * flThird ) ? ( flCharge - 2.0f * flThird ) : 0.0f;
	float flCharge2 = ( flCharge > flThird ) ? ( ( flCharge < 2.0f * flThird ) ? ( flCharge - flThird ) : flThird ) : 0.0f;
	flCharge = MIN( flCharge, flThird );

	Color clr3 = flCharge3 >= flFull ? clrTeam : m_clrDim;
	Color clr2 = flCharge2 >= flFull ? clrTeam : m_clrDim;
	bool bReady = flCharge >= flFull;
	Color clr1 = bReady ? clrTeam : m_clrDim;
	// The sounds mark the first third filling up and running out
	if ( m_bDenied && bReady )
	{
		pPlayer->EmitSound( "Player.LongJump.Ready" );
		m_bDenied = false;
	}
	else if ( !m_bDenied && !bReady )
	{
		pPlayer->EmitSound( "Player.LongJump.Deny" );
		m_bDenied = true;
	}

	flCharge3 = ( flCharge3 / flThird ) * ( tall - m_iPadding );
	flCharge2 = ( flCharge2 / flThird ) * ( tall - m_iPadding );
	flCharge = ( flCharge / flThird ) * ( tall - m_iPadding );

	surface()->DrawSetColor( clr3 );
	// Bar widths and gaps are in pixels, so they do not grow with the resolution. Only the height does.
	surface()->DrawOutlinedRect( 0, 0, 15, tall );
	surface()->DrawFilledRect( m_iPadding, tall - (int)flCharge3, 15 - m_iPadding, tall - m_iPadding );

	surface()->DrawSetColor( clr2 );
	surface()->DrawOutlinedRect( 17, 0, 32, tall );
	surface()->DrawFilledRect( m_iPadding + 17, tall - (int)flCharge2, 32 - m_iPadding, tall - m_iPadding );

	surface()->DrawSetColor( clr1 );
	surface()->DrawOutlinedRect( 34, 0, 49, tall );
	surface()->DrawFilledRect( m_iPadding + 34, tall - (int)flCharge, 49 - m_iPadding, tall - m_iPadding );

	surface()->DrawSetTexture( m_iIconTexture );
	surface()->DrawSetColor( clr1 );
	surface()->DrawTexturedRect( m_iPadding + 49, 0, tall + 49 + m_iPadding, tall );

	vgui::Panel::Paint();
}

void HudLongJumpBootUp()
{
	CHudLongJump *pElement = (CHudLongJump *)gHUD.FindElement( "CHudLongJump" );
	if ( pElement )
		pElement->BootUp();
}

CHudLongJump::CHudLongJump( const char *pElementName ) : CHudElement( pElementName ), vgui::Panel( GetClientModeBlackMesaNormal()->GetViewport(), pElementName )
{
	m_bDenied = false;
	UnregisterForRenderGroup( "nopostprocess" );
	SetHiddenBits( HIDEHUD_PLAYERDEAD | HIDEHUD_NEEDSUIT | HIDEHUD_INVEHICLE );
	m_clrDim.SetColor( 192, 28, 0, 140 );
	m_clrBright.SetColor( 255, 176, 0, 255 );
	m_iIconTexture = surface()->CreateNewTextureID();
	surface()->DrawSetTextureFile( m_iIconTexture, "vgui/hud/item_longjump", false, false );
	m_nBootUpStage = 0;
	m_flBootUpTime = 0.0f;
	m_flUnused1a0 = 0.0f;
}

bool CHudLongJump::ShouldDraw()
{
	bool bShouldDraw = CHudElement::ShouldDraw();
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
#ifdef _MSC_VER
	if ( bShouldDraw && pPlayer && pPlayer->m_JumpData.m_bHasJumpModule )
		return true;

	return false;
#else
	if ( !bShouldDraw || !pPlayer )
		return false;

	return pPlayer->m_JumpData.m_bHasJumpModule;
#endif
}

static void __MsgFunc_TakeNoFallDamage( bf_read &msg )
{
	CHudElement *pLongJump = gHUD.FindElement( "CHudLongJump" );
	// No hint and no landing sound while the charge bars are hidden
	if ( pLongJump->ShouldDraw() )
	{
		CHudLongJumpImpactCompensation *pElement = (CHudLongJumpImpactCompensation *)gHUD.FindElement( "CHudLongJumpImpactCompensation" );
		pElement->m_bTriggered = true;
	}
}
