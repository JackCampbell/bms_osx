//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: HEV suit ammo displays: CHudWeaponPrimaryAmmo and CHudSecondaryPrimaryAmmo in
//			scripts/hudlayout.res. A weapon without a clip shows its whole ammo in the clip's place.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "bms/clientmode_bmsnormal.h"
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

// True only in the extra pass that draws the HUD's glow: the unlit '0' digits are drawn there
static inline bool HudDrawsDigitBackground()
{
	return GetClientModeBlackMesaNormal()->IsFading();
}

class CHudBaseAmmo : public CHudElement, public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHudBaseAmmo, vgui::EditablePanel );
public:
	CHudBaseAmmo( const char *pElementName ) :
		CHudElement( pElementName ), BaseClass( GetClientModeBlackMesaNormal()->GetViewport(), pElementName )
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

	void BootUp()
	{
		AnimationController *pController = GetAnimationController();
		if ( !pController )
			return;

		// Counts from 99 down to 0 in 3 seconds. Until bootingup reaches 0, after 5, a weapon change is not noticed.
		m_nClipAmmo = 99;
		m_nClipMaxAmmo = 99;
		m_nReserveMaxAmmo = 99;
		m_nReserveAmmo = 99;
		m_bBootingUp = 1.0f;

		pController->QueueAnimationCommand( this, "clipammo", 0.0f, 0.1f, 3.0f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "reserveammo", 0.0f, 0.1f, 3.0f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "bootingup", 0.0f, 0.0f, 5.0f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "clipammo", -1.0f, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "reserveammo", -1.0f, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "clipmaxammo", -1.0f, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "reservemaxammo", -1.0f, 3.1f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "ClipFGColor", m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "ClipFGColor", m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "ClipBGColor", m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "ReserveFGColor", m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "ReserveFGColor", m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
		pController->QueueAnimationCommand( this, "ReserveBGColor", m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
	}

private:
	void UpdateTeamColors()
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clr;
		if ( !pPlayer )
			return;

		pPlayer->GetTeamColor( clr );
		m_cClipFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cClipFGColor.a() );
		m_cClipBGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cClipBGColor.a() );
		m_cReserveFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cReserveFGColor.a() );
		m_cReserveBGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cReserveBGColor.a() );
		m_cNormalTextFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalTextFGColor.a() );
		m_cNormalBrightTextFGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalBrightTextFGColor.a() );
		m_cNormalTextBGColor.SetColor( clr.r(), clr.g(), clr.b(), m_cNormalTextBGColor.a() );
	}

	void ResetValues()
	{
		m_nClipAmmo = -1;
		m_nClipMaxAmmo = -1;
		m_nReserveAmmo = -1;
		m_nReserveMaxAmmo = -1;
		m_nAmmoID = -1;
		m_hWeapon = NULL;
	}

	FORCEINLINE void FlashColors( const char *pszFGVar, const char *pszBGVar, int &nAmmo, int &nMaxAmmo )
	{
		AnimationController *pController = GetAnimationController();
		pController->CancelAnimation( this, pszFGVar );
		pController->CancelAnimation( this, pszBGVar );

		// Both callers pass the same variable twice, so this is never below 1: the warning colours never show and
		// "warnIfLessThan" in hudlayout.res does nothing. For a red low-ammo display, pass the new count and the
		// maximum.
		float flAmmoFraction = (float)nAmmo / (float)nMaxAmmo;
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
#ifdef _MSC_VER
		if ( nClip < 0 )
			nClip = 0;
#else
		nClip = MAX( nClip, 0 );
#endif
		if ( nClip == m_nClipAmmo )
			return;
		FlashColors( "ClipFGColor", "ClipBGColor", m_nClipAmmo, m_nClipAmmo );
		m_nClipAmmo = nClip;
	}

	void UpdateReserve( int nReserve )
	{
		if ( nReserve < 0 )
			nReserve = 0;
		if ( nReserve == m_nReserveAmmo )
			return;
		FlashColors( "ReserveFGColor", "ReserveBGColor", m_nReserveAmmo, m_nReserveAmmo );
		m_nReserveAmmo = nReserve;
	}

	CPanelAnimationVar( float, m_bBootingUp, "bootingup", "0" );
	CPanelAnimationVar( int, m_nAmmoID, "ammoid", "-1" );
	CPanelAnimationVar( int, m_nClipAmmo, "clipammo", "-1" );
	CPanelAnimationVar( int, m_nClipMaxAmmo, "clipmaxammo", "-1" );
	CPanelAnimationVar( int, m_nReserveAmmo, "reserveammo", "-1" );
	// Same name as the line above, so the "reservemaxammo" animation in BootUp() finds no variable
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
	CHudWeaponPrimaryAmmo( const char *pElementName ) : BaseClass( pElementName ) {}

	virtual bool IsPrimary() { return true; }
};

class CHudSecondaryPrimaryAmmo : public CHudBaseAmmo
{
	DECLARE_CLASS_SIMPLE( CHudWeaponPrimaryAmmo, CHudBaseAmmo );
public:
	CHudSecondaryPrimaryAmmo( const char *pElementName ) : BaseClass( pElementName ) {}

	virtual bool IsPrimary() { return false; }
};

DECLARE_HUDELEMENT( CHudWeaponPrimaryAmmo );
DECLARE_HUDELEMENT( CHudSecondaryPrimaryAmmo );

void HudAmmoBootUp()
{
	CHudBaseAmmo *pPrimary = GET_HUDELEMENT( CHudWeaponPrimaryAmmo );
	CHudBaseAmmo *pSecondary = GET_HUDELEMENT( CHudSecondaryPrimaryAmmo );

	if ( pPrimary )
		pPrimary->BootUp();
	if ( pSecondary )
		pSecondary->BootUp();
}

void CHudBaseAmmo::Paint()
{
	int x = GetWide() - m_iAmmoIconSize;

	if ( (unsigned)( m_nAmmoID - 1 ) <= 15 )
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
		int nMinDigits = (int)( log10( (double)m_nReserveAmmo ) + 1 );
		int nDigits = MAX( m_nDigits, MAX( nMinDigits, 1 ) );
		int nCharWide = surface()->GetCharacterWidth( m_hReserveFont, '0' );
		int nTotalWide = nDigits * nCharWide;
		surface()->DrawSetTextFont( m_hReserveFont );
		x -= nTotalWide;

		if ( HudDrawsDigitBackground() )
		{
			surface()->DrawSetTextColor( m_cReserveBGColor );
			int nFontTall = surface()->GetFontTall( m_hReserveFont );
			int xDigit = x;
			int y = ( GetTall() - nFontTall ) / 2;
			for ( int i = 0; i < nDigits; i++ )
			{
				surface()->DrawSetTextPos( xDigit, y );
				surface()->DrawUnicodeChar( '0' );
				xDigit += nCharWide;
			}
		}

		surface()->DrawSetTextColor( GetFgColor() );
		wchar_t wszValue[16];
		_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%i", m_nReserveAmmo );
		int nWide, nTall;
		surface()->GetTextSize( m_hReserveFont, wszValue, nWide, nTall );
		int xText = nTotalWide - nWide + x;
		int yText = ( GetTall() - nTall ) / 2;
		surface()->DrawSetTextColor( m_cReserveFGColor );
		surface()->DrawSetTextPos( xText, yText );
		surface()->DrawUnicodeString( wszValue );

		x -= m_iXGap;
	}

	if ( m_nClipAmmo >= 0 && m_nClipMaxAmmo > 0 )
	{
		int nMinDigits = (int)( log10( (double)m_nClipAmmo ) + 1 );
		int nDigits = MAX( m_nDigits, MAX( nMinDigits, 1 ) );
		int nCharWide = surface()->GetCharacterWidth( m_hClipFont, '0' );
		int nTotalWide = nDigits * nCharWide;
		surface()->DrawSetTextFont( m_hClipFont );
		x -= nTotalWide;

		if ( HudDrawsDigitBackground() )
		{
			surface()->DrawSetTextColor( m_cClipBGColor );
			int nFontTall = surface()->GetFontTall( m_hClipFont );
			int xDigit = x;
			int y = ( GetTall() - nFontTall ) / 2;
			for ( int i = 0; i < nDigits; i++ )
			{
				surface()->DrawSetTextPos( xDigit, y );
				surface()->DrawUnicodeChar( '0' );
				xDigit += nCharWide;
			}
		}

		surface()->DrawSetTextColor( GetFgColor() );
		wchar_t wszValue[16];
		_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%i", m_nClipAmmo );
		int nWide, nTall;
		surface()->GetTextSize( m_hClipFont, wszValue, nWide, nTall );
		int xText = nTotalWide - nWide + x;
		int yText = ( GetTall() - nTall ) / 2;
		surface()->DrawSetTextColor( m_cClipFGColor );
		surface()->DrawSetTextPos( xText, yText );
		surface()->DrawUnicodeString( wszValue );

		x -= m_iXGap;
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
		UpdateTeamColors();
	else if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( CHudElement::GetName() ) )
		ApplySettings( gHUD.m_pHudLayout->FindKey( CHudElement::GetName() ) );
}

#ifndef _MSC_VER
inline
#endif
void CHudBaseAmmo::OnThink()
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( !pPlayer )
		return;

	C_BaseCombatWeapon *pWeapon = (C_BaseCombatWeapon *)pPlayer->GetActiveBlackMesaWeapon();
	if ( pWeapon != m_hWeapon.Get() )
	{
		if ( m_bBootingUp == 0.0f )
		{
			m_nClipAmmo = -1;
			m_nClipMaxAmmo = -1;
			m_nReserveAmmo = -1;
			m_nReserveMaxAmmo = -1;
			m_nAmmoID = -1;
			m_hWeapon = pWeapon;
		}

		if ( m_hWeapon )
		{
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
	}

	if ( !m_hWeapon )
		return;

	if ( IsPrimary() )
	{
		if ( !m_hWeapon.Get()->UsesPrimaryAmmo() )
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
		if ( !m_hWeapon.Get()->UsesSecondaryAmmo() )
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
