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
			pController->RunAnimationCommand( this, pszFGVar, m_cWarnBrightTextFGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( this, pszFGVar, m_cWarnTextFGColor, 0.1f, 1.2f, AnimationController::INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( this, pszBGVar, m_cWarnTextBGColor, 0.0f, 0.1f, AnimationController::INTERPOLATOR_LINEAR );
		}
		else
		{
			pController->RunAnimationCommand( this, pszFGVar, m_cNormalBrightTextFGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( this, pszFGVar, m_cNormalTextFGColor, 0.3f, 0.75f, AnimationController::INTERPOLATOR_LINEAR );
			pController->RunAnimationCommand( this, pszBGVar, m_cNormalTextBGColor, 0.0f, 0.25f, AnimationController::INTERPOLATOR_LINEAR );
		}
	}

	void UpdateClip( int nClip )
	{
		if ( nClip == m_nClipAmmo )
			return;
		FlashColors( "ClipFGColor", "ClipBGColor" );
		m_nClipAmmo = nClip;
	}

	void UpdateReserve( int nReserve )
	{
		if ( nReserve == m_nReserveAmmo )
			return;
		FlashColors( "ReserveFGColor", "ReserveBGColor" );
		m_nReserveAmmo = nReserve;
	}

	int PaintNumber( int x, int nValue, int nMaxValue, vgui::HFont hFont, Color clrBG, Color clrFG );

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

	int m_nUnused;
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
	DECLARE_CLASS_SIMPLE( CHudSecondaryPrimaryAmmo, CHudBaseAmmo );
public:
	CHudSecondaryPrimaryAmmo( const char *pElementName ) : BaseClass( pElementName, "CHudSecondaryPrimaryAmmo" ) {}

	virtual bool IsPrimary() { return false; }
};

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
			int nWide = flHorizontal * m_iAmmoIconSize;
			int nTall = m_iAmmoIconSize * flVertical;
			surface()->DrawSetColor( m_cNormalTextBGColor );
			surface()->DrawTexturedRect( x, 0, x + nWide, nTall );
			surface()->DrawSetColor( m_cNormalTextFGColor );
			surface()->DrawTexturedRect( x, 0, x + nWide, nTall );
		}
	}

	x -= m_iXGap;

	if ( m_nReserveAmmo >= 0 && m_nReserveMaxAmmo > 0 )
		x = PaintNumber( x, m_nReserveAmmo, m_nReserveMaxAmmo, m_hReserveFont, m_cReserveBGColor, m_cReserveFGColor );

	if ( m_nClipAmmo >= 0 && m_nClipMaxAmmo > 0 )
		x = PaintNumber( x, m_nClipAmmo, m_nClipMaxAmmo, m_hClipFont, m_cClipBGColor, m_cClipFGColor );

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

inline int CHudBaseAmmo::PaintNumber( int x, int nValue, int nMaxValue, vgui::HFont hFont, Color clrBG, Color clrFG )
{
	int nMinDigits = m_nDigits > 0 ? m_nDigits : 1;
	int nDigits = Max( (int)( log10( (double)nValue ) + 1 ), nMinDigits );
	int nCharWide = surface()->GetCharacterWidth( hFont, '0' );
	int nTotalWide = nDigits * nCharWide;
	surface()->DrawSetTextFont( hFont );
	int xStart = x - nTotalWide;

	if ( HudDrawsDigitBackground() )
	{
		surface()->DrawSetTextColor( clrBG );
		int y = ( GetTall() - surface()->GetFontTall( hFont ) ) / 2;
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
	_snwprintf( wszValue, ARRAYSIZE( wszValue ), L"%d", nValue );
	int nWide, nTall;
	surface()->GetTextSize( hFont, wszValue, nWide, nTall );
	int xText = nTotalWide - nWide + xStart;
	int yText = ( GetTall() - nTall ) / 2;
	surface()->DrawSetTextColor( clrFG );
	surface()->DrawSetTextPos( xText, yText );
	surface()->DrawUnicodeString( wszValue );

	return xStart - m_iXGap;
}

void CHudBaseAmmo::Reset()
{
	if ( g_pGameRules && g_pGameRules->IsTeamplay() )
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clr( 0, 0, 0, 0 );
		if ( pPlayer )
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

	if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( GetName() ) )
		ApplySettings( gHUD.m_pHudLayout->FindKey( GetName() ) );
}

void CHudBaseAmmo::OnThink()
{
	C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
	if ( !pPlayer )
		return;

	C_BaseCombatWeapon *pWeapon = pPlayer->GetActiveBlackMesaWeapon();
	if ( pWeapon != m_hWeapon.Get() && m_bBootingUp == 0.0f )
	{
		ResetValues();
		m_hWeapon = pWeapon;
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
			UpdateClip( Max( 0, m_hWeapon->Clip1() ) );
			UpdateReserve( Max( 0, pPlayer->GetAmmoCount( nAmmoType ) ) );
		}
		else
		{
			UpdateClip( Max( 0, pPlayer->GetAmmoCount( nAmmoType ) ) );
		}
	}
	else
	{
		if ( !m_hWeapon->UsesSecondaryAmmo() )
			return;

		int nAmmoType = m_hWeapon->GetSecondaryAmmoType();
		if ( m_hWeapon->UsesClipsForAmmo2() )
		{
			UpdateClip( Max( 0, m_hWeapon->Clip2() ) );
			UpdateReserve( Max( 0, pPlayer->GetAmmoCount( nAmmoType ) ) );
		}
		else
		{
			UpdateClip( Max( 0, pPlayer->GetAmmoCount( nAmmoType ) ) );
		}
	}
}
