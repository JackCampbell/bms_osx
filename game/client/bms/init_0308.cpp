//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: HEV suit ammo displays (primary and secondary ammo of the active weapon)
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "clientmode_shared.h"
#include "ammodef.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/EditablePanel.h"
#include "vgui_controls/AnimationController.h"
#include "vgui/ISurface.h"
#include "bms_shareddefs.h"
#include "hud_bms_player.h"
#include "hud_imagecache.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

// ClientModeBlackMesaNormal (init_0200) flag: the HUD draws unlit '0' digits behind the numbers
static inline bool HudDrawsDigitBackground()
{
	return *( (bool *)GetClientModeNormal() + 0x824 );
}

class CHudBaseAmmo : public CHudElement, public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHudBaseAmmo, vgui::EditablePanel );
public:
	CHudBaseAmmo( const char *pElementName, const char *pPanelName ) :
		CHudElement( pElementName ), BaseClass( GetClientModeNormal()->GetViewport(), pPanelName )
	{
		SetHiddenBits( HIDEHUD_HEALTH | HIDEHUD_PLAYERDEAD | HIDEHUD_NEEDSUIT );
		UnregisterForRenderGroup( "nopostprocess" );
		ResetValues();
		m_iXGap = 0;
		m_iAmmoIconSize = 0;
		m_nDigits = 0;
		m_flWarnIfLessThan = 0;
		m_iDotSize = 0;
		m_nDotTextureID = 0;
		m_hClipFont = 0;
		m_hReserveFont = 0;
	}

	virtual void LevelInit()
	{
		ResetValues();
	}

	virtual void Reset();

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );
		ResetValues();
	}

	virtual bool IsPrimary() = 0;
	virtual void OnThink();
	virtual void Paint();

	friend void HudWeaponSelectionBootUp();

private:
	void ResetValues()
	{
		m_nClipAmmo = -1;
		m_nClipMaxAmmo = -1;
		m_nReserveAmmo = -1;
		m_nReserveMaxAmmo = -1;
		m_nAmmoID = -1;
		m_hWeapon = NULL;
	}

	void FlashColors( const char *pszFGVar, const char *pszBGVar )
	{
		AnimationController *pController = GetAnimationController();
		pController->CancelAnimation( this, pszFGVar );
		pController->CancelAnimation( this, pszBGVar );

		float flAmmoFraction = 1.0f;
		if ( flAmmoFraction < m_flWarnIfLessThan * 0.01f )
		{
			pController->QueueAnimationCommand( this, pszFGVar, m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, pszFGVar, m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, pszBGVar, m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		}
		else
		{
			pController->QueueAnimationCommand( this, pszFGVar, m_cNormalBrightTextFGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, pszFGVar, m_cNormalTextFGColor, 0.3f, 0.75f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( this, pszBGVar, m_cNormalTextBGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
		}
	}

	void UpdateClip( int nClip )
	{
		nClip = MAX( nClip, 0 );
		if ( nClip == m_nClipAmmo )
			return;
		FlashColors( "ClipFGColor", "ClipBGColor" );
		m_nClipAmmo = nClip;
	}

	void UpdateReserve( int nReserve )
	{
		nReserve = MAX( nReserve, 0 );
		if ( nReserve == m_nReserveAmmo )
			return;
		FlashColors( "ReserveFGColor", "ReserveBGColor" );
		m_nReserveAmmo = nReserve;
	}

	CPanelAnimationVar( float, m_bBootingUp, "bootingup", "0" );
	CPanelAnimationVar( int, m_nAmmoID, "ammoid", "-1" );
	CPanelAnimationVar( int, m_nClipAmmo, "clipammo", "-1" );
	CPanelAnimationVar( int, m_nClipMaxAmmo, "clipmaxammo", "-1" );
	CPanelAnimationVar( int, m_nReserveAmmo, "reserveammo", "-1" );
	CPanelAnimationVar( int, m_nReserveMaxAmmo, "reserveammo", "-1" );

	CHandle< C_BaseCombatWeapon > m_hWeapon;

	CPanelAnimationVar( Color, m_cNormalTextFGColor, "NormalTextFGColor", "Orange" );
	CPanelAnimationVar( Color, m_cNormalBrightTextFGColor, "NormalBrightTextFGColor", "OrangeBright" );
	CPanelAnimationVar( Color, m_cNormalTextBGColor, "NormalTextBGColor", "OrangeDark" );
	CPanelAnimationVar( Color, m_cWarnTextFGColor, "WarnTextFGColor", "Red" );
	CPanelAnimationVar( Color, m_cWarnBrightTextFGColor, "WarnBrightTextFGColor", "RedBright" );
	CPanelAnimationVar( Color, m_cWarnTextBGColor, "WarnTextBGColor", "RedDark" );

	CPanelAnimationVarAliasType( int, m_iXGap, "gapSize", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iAmmoIconSize, "AmmoIconSize", "0", "proportional_xpos" );
	CPanelAnimationVar( int, m_nDigits, "digits", "3" );
	CPanelAnimationVar( float, m_flWarnIfLessThan, "warnIfLessThan", "25" );
	CPanelAnimationVarAliasType( int, m_iDotSize, "DotSize", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_nDotTextureID, "DotTexture", "vgui/hud/hud_dot", "textureid" );

	CPanelAnimationVar( vgui::HFont, m_hClipFont, "clipfont", "Default" );
	CPanelAnimationVar( Color, m_cClipFGColor, "ClipFGColor", "Orange" );
	CPanelAnimationVar( Color, m_cClipBGColor, "ClipBGColor", "OrangeDark" );

	CPanelAnimationVar( vgui::HFont, m_hReserveFont, "reservefont", "Default" );
	CPanelAnimationVar( Color, m_cReserveFGColor, "ReserveFGColor", "Orange" );
	CPanelAnimationVar( Color, m_cReserveBGColor, "ReserveBGColor", "OrangeDark" );
};

class CHudWeaponPrimaryAmmo : public CHudBaseAmmo
{
	DECLARE_CLASS_SIMPLE( CHudWeaponPrimaryAmmo, CHudBaseAmmo );
public:
	CHudWeaponPrimaryAmmo( const char *pElementName ) : BaseClass( pElementName, "CHudWeaponPrimaryAmmo" ) {}

	virtual bool IsPrimary() { return true; }
};

class CHudSecondaryPrimaryAmmo : public CHudBaseAmmo
{
	DECLARE_CLASS_SIMPLE( CHudWeaponPrimaryAmmo, CHudBaseAmmo );
public:
	CHudSecondaryPrimaryAmmo( const char *pElementName ) : BaseClass( pElementName, "CHudSecondaryPrimaryAmmo" ) {}

	virtual bool IsPrimary() { return false; }
};

void HudWeaponSelectionBootUp()
{
	CHudBaseAmmo *pPrimary = (CHudBaseAmmo *)gHUD.FindElement( "CHudWeaponPrimaryAmmo" );
	CHudBaseAmmo *pSecondary = (CHudBaseAmmo *)gHUD.FindElement( "CHudSecondaryPrimaryAmmo" );

	if ( pPrimary )
	{
		AnimationController *pController = GetAnimationController();
		if ( pController )
		{
			pPrimary->m_nClipAmmo = 99;
			pPrimary->m_nClipMaxAmmo = 99;
			pPrimary->m_nReserveMaxAmmo = 99;
			pPrimary->m_nReserveAmmo = 99;
			pPrimary->m_bBootingUp = 1.0f;
			pController->QueueAnimationCommand( pPrimary, "clipammo", 0, 0.1f, 3.0f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "reserveammo", 0, 0.1f, 3.0f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "bootingup", 0, 0.0f, 5.0f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "clipammo", -1, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "reserveammo", -1, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "clipmaxammo", -1, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "reservemaxammo", -1, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "ClipFGColor", pPrimary->m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "ClipFGColor", pPrimary->m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "ClipBGColor", pPrimary->m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "ReserveFGColor", pPrimary->m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "ReserveFGColor", pPrimary->m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pPrimary, "ReserveBGColor", pPrimary->m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		}
	}

	if ( pSecondary )
	{
		AnimationController *pController = GetAnimationController();
		if ( pController )
		{
			pSecondary->m_nClipAmmo = 99;
			pSecondary->m_nClipMaxAmmo = 99;
			pSecondary->m_nReserveMaxAmmo = 99;
			pSecondary->m_nReserveAmmo = 99;
			pSecondary->m_bBootingUp = 1.0f;
			pController->QueueAnimationCommand( pSecondary, "clipammo", 0, 0.1f, 3.0f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "reserveammo", 0, 0.1f, 3.0f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "bootingup", 0, 0.0f, 5.0f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "clipammo", -1, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "reserveammo", -1, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "clipmaxammo", -1, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "reservemaxammo", -1, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "ClipFGColor", pSecondary->m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "ClipFGColor", pSecondary->m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "ClipBGColor", pSecondary->m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "ReserveFGColor", pSecondary->m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "ReserveFGColor", pSecondary->m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
			pController->QueueAnimationCommand( pSecondary, "ReserveBGColor", pSecondary->m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		}
	}
}

DECLARE_HUDELEMENT( CHudWeaponPrimaryAmmo );
DECLARE_HUDELEMENT( CHudSecondaryPrimaryAmmo );

void CHudBaseAmmo::Paint()
{
	int x = GetWide() - m_iAmmoIconSize;

	if ( (unsigned)( m_nAmmoID - 1 ) < 16 )
	{
		int nTexture = GetHudImageTextureID( HUDIMAGE_AMMO, m_nAmmoID );
		if ( nTexture >= 0 )
		{
			surface()->DrawSetTexture( nTexture );
			float flHorizontal = 1.0f;
			float flVertical = 1.0f;
			GetHudImageScale( HUDIMAGE_AMMO, m_nAmmoID, &flHorizontal, &flVertical );
			int nWide = RoundFloatToInt( flHorizontal * m_iAmmoIconSize );
			int nTall = RoundFloatToInt( m_iAmmoIconSize * flVertical );
			surface()->DrawSetColor( m_cNormalTextBGColor );
			surface()->DrawTexturedRect( x, 0, x + nWide, nTall );
			surface()->DrawSetColor( m_cNormalTextFGColor );
			surface()->DrawTexturedRect( x, 0, x + nWide, nTall );
		}
	}

	x -= m_iXGap;

	if ( m_nReserveAmmo >= 0 && m_nReserveMaxAmmo > 0 )
	{
		int nMinDigits = m_nDigits > 0 ? m_nDigits : 1;
		int nDigits = MAX( (int)( log10( (double)m_nReserveAmmo ) + 1 ), nMinDigits );
		int nCharWide = surface()->GetCharacterWidth( m_hReserveFont, '0' );
		int nTotalWide = nDigits * nCharWide;
		surface()->DrawSetTextFont( m_hReserveFont );
		int xStart = x - nTotalWide;

		if ( HudDrawsDigitBackground() )
		{
			surface()->DrawSetTextColor( m_cReserveBGColor );
			int nFontTall = surface()->GetFontTall( m_hReserveFont );
			int y = ( GetTall() - nFontTall ) / 2;
			int xDigit = xStart;
			for ( int i = 0; i < nDigits; i++ )
			{
				surface()->DrawSetTextPos( xDigit, y );
				surface()->DrawUnicodeChar( '0' );
				xDigit += nCharWide;
			}
		}

		surface()->DrawSetTextColor( GetFgColor() );
		wchar_t wszValue[16];
		_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%d", m_nReserveAmmo );
		int nWide, nTall;
		surface()->GetTextSize( m_hReserveFont, wszValue, nWide, nTall );
		int xText = nTotalWide - nWide + xStart;
		int yText = ( GetTall() - nTall ) / 2;
		surface()->DrawSetTextColor( m_cReserveFGColor );
		surface()->DrawSetTextPos( xText, yText );
		surface()->DrawUnicodeString( wszValue );

		x = xStart - m_iXGap;
	}

	if ( m_nClipAmmo >= 0 && m_nClipMaxAmmo > 0 )
	{
		int nMinDigits = m_nDigits > 0 ? m_nDigits : 1;
		int nDigits = MAX( (int)( log10( (double)m_nClipAmmo ) + 1 ), nMinDigits );
		int nCharWide = surface()->GetCharacterWidth( m_hClipFont, '0' );
		int nTotalWide = nDigits * nCharWide;
		surface()->DrawSetTextFont( m_hClipFont );
		int xStart = x - nTotalWide;

		if ( HudDrawsDigitBackground() )
		{
			surface()->DrawSetTextColor( m_cClipBGColor );
			int nFontTall = surface()->GetFontTall( m_hClipFont );
			int y = ( GetTall() - nFontTall ) / 2;
			int xDigit = xStart;
			for ( int i = 0; i < nDigits; i++ )
			{
				surface()->DrawSetTextPos( xDigit, y );
				surface()->DrawUnicodeChar( '0' );
				xDigit += nCharWide;
			}
		}

		surface()->DrawSetTextColor( GetFgColor() );
		wchar_t wszValue[16];
		_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%d", m_nClipAmmo );
		int nWide, nTall;
		surface()->GetTextSize( m_hClipFont, wszValue, nWide, nTall );
		int xText = nTotalWide - nWide + xStart;
		int yText = ( GetTall() - nTall ) / 2;
		surface()->DrawSetTextColor( m_cClipFGColor );
		surface()->DrawSetTextPos( xText, yText );
		surface()->DrawUnicodeString( wszValue );

		x = xStart - m_iXGap;
	}

	if ( IsPrimary() && m_nDotTextureID >= 0 && m_nClipAmmo >= 0 && m_nClipMaxAmmo > 0 )
	{
		int nDotX = x - m_iDotSize;
		surface()->DrawSetTexture( m_nDotTextureID );
		surface()->DrawSetColor( m_cClipBGColor );
		surface()->DrawTexturedRect( nDotX, 0, nDotX + m_iDotSize, m_iDotSize );
		surface()->DrawSetColor( m_cClipFGColor );
		surface()->DrawTexturedRect( nDotX, 0, nDotX + m_iDotSize, m_iDotSize );
	}
}

void CHudBaseAmmo::Reset()
{
	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clr;
		if ( !pPlayer )
			return;
		{
			pPlayer->GetTeamColor( clr );
			m_cClipFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cClipFGColor.a() );
			m_cClipBGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cClipBGColor.a() );
			m_cReserveFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cReserveFGColor.a() );
			m_cReserveBGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cReserveBGColor.a() );
			m_cNormalTextFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalTextFGColor.a() );
			m_cNormalBrightTextFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalBrightTextFGColor.a() );
			m_cNormalTextBGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalTextBGColor.a() );
		}
		return;
	}

	if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( CHudElement::GetName() ) )
		ApplySettings( gHUD.m_pHudLayout->FindKey( CHudElement::GetName() ) );
}

void CHudBaseAmmo::OnThink()
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( !pPlayer )
		return;

	C_BaseCombatWeapon *pWeapon = pPlayer->GetActiveBlackMesaWeapon();
	if ( pWeapon != m_hWeapon.Get() )
	{
		if ( m_bBootingUp == 0.0f )
		{
			ResetValues();
			m_hWeapon = pWeapon;
		}

		if ( !m_hWeapon )
			return;

		int nAmmoType = IsPrimary() ? m_hWeapon->GetPrimaryAmmoType() : m_hWeapon->GetSecondaryAmmoType();
		if ( nAmmoType >= 0 )
		{
			Ammo_t *pAmmo = GetAmmoDef()->GetAmmoOfIndex( nAmmoType );
			if ( pAmmo && pAmmo->pName && pAmmo->pName[0] )
			{
				m_nAmmoID = AmmoNameToAmmoID( pAmmo->pName );
				if ( IsPrimary() )
				{
					if ( m_hWeapon->UsesPrimaryAmmo() )
					{
						if ( m_hWeapon->UsesClipsForAmmo1() )
						{
							m_nClipMaxAmmo = m_hWeapon->GetMaxClip1();
							m_nReserveMaxAmmo = GetAmmoDef()->MaxCarry( nAmmoType );
						}
						else
						{
							m_nClipMaxAmmo = GetAmmoDef()->MaxCarry( nAmmoType );
						}
					}
				}
				else
				{
					if ( m_hWeapon->UsesSecondaryAmmo() )
					{
						if ( m_hWeapon->UsesClipsForAmmo2() )
						{
							m_nClipMaxAmmo = m_hWeapon->GetMaxClip2();
							m_nReserveMaxAmmo = GetAmmoDef()->MaxCarry( nAmmoType );
						}
						else
						{
							m_nClipMaxAmmo = GetAmmoDef()->MaxCarry( nAmmoType );
						}
					}
				}
			}
		}
	}

	if ( !m_hWeapon )
		return;

	if ( IsPrimary() )
	{
		if ( !m_hWeapon->UsesPrimaryAmmo() )
			return;

		int nAmmoType = m_hWeapon->GetPrimaryAmmoType();
		if ( m_hWeapon->UsesClipsForAmmo1() )
		{
			UpdateClip( m_hWeapon->Clip1() );
			UpdateReserve( pPlayer->GetAmmoCount( nAmmoType ) );
		}
		else
		{
			UpdateClip( pPlayer->GetAmmoCount( nAmmoType ) );
		}
	}
	else
	{
		if ( !m_hWeapon->UsesSecondaryAmmo() )
			return;

		int nAmmoType = m_hWeapon->GetSecondaryAmmoType();
		if ( m_hWeapon->UsesClipsForAmmo2() )
		{
			UpdateClip( m_hWeapon->Clip2() );
			UpdateReserve( pPlayer->GetAmmoCount( nAmmoType ) );
		}
		else
		{
			UpdateClip( pPlayer->GetAmmoCount( nAmmoType ) );
		}
	}
}
