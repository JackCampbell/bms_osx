//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa weapon selection: slot columns with ammo bars, or a four-way
//			cross for the controller layout (hud_fastswitch 2)
//
//=============================================================================//

#include "cbase.h"
#include "weapon_selection.h"
#include "iclientmode.h"
#include "input.h"
#include "ammodef.h"
#include "hud_imagecache.h"
#include "clientmode_bmsnormal.h"
#include "c_bms_player.h"

#include <KeyValues.h>
#include <vgui/IScheme.h>
#include <vgui/ISurface.h>
#include <vgui_controls/Panel.h>
#include <vgui_controls/AnimationController.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define HUD_WEAPON_SLOTS		5

//-----------------------------------------------------------------------------
// Purpose: Black Mesa weapon selection hud element
//-----------------------------------------------------------------------------
class CHudWeaponSelection : public CBaseHudWeaponSelection, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudWeaponSelection, vgui::Panel );

public:
	CHudWeaponSelection( const char *pElementName ) : CBaseHudWeaponSelection( pElementName ), BaseClass( GetClientModeNormal()->GetViewport(), pElementName )
	{
		SetHiddenBits( HIDEHUD_HEALTH | HIDEHUD_PLAYERDEAD | HIDEHUD_NEEDSUIT );
		UnregisterForRenderGroup( "nopostprocess" );
		m_bBootingUp = 0.0f;
	}

	virtual C_BaseCombatWeapon *GetSelectedWeapon( void )
	{
		return m_hSelectedWeapon;
	}

	virtual C_BaseCombatWeapon *GetWeaponInSlot( int iSlot, int iSlotPos )
	{
		C_BasePlayer *player = C_BasePlayer::GetLocalPlayer();
		if ( !player )
			return NULL;

		for ( int i = 0; i < MAX_WEAPONS; i++ )
		{
			C_BaseCombatWeapon *pWeapon = player->GetWeapon( i );

			if ( pWeapon == NULL )
				continue;

			if ( pWeapon->GetSlot() == iSlot && pWeapon->GetPosition() == iSlotPos )
				return pWeapon;
		}

		return NULL;
	}

	virtual bool ShouldDraw()
	{
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		if ( !pPlayer )
		{
			if ( IsInSelectionMode() )
			{
				HideSelection();
			}
			return false;
		}

		bool bret = CBaseHudWeaponSelection::ShouldDraw();
		if ( !bret )
			return false;

#ifdef _MSC_VER
		if ( !m_bSelectionVisible && m_bBootingUp == 0.0f )
			return false;

		return true;
#else
		return ( m_bSelectionVisible ) ? true : ( m_bBootingUp != 0.0f );
#endif
	}

	virtual void Reset()
	{
		if ( g_pGameRules && g_pGameRules->IsTeamplay() )
			UpdateTeamColors();
		else if ( gHUD.m_pHudLayout && gHUD.m_pHudLayout->FindKey( "CHudWeaponSelection" ) )
			ApplySettings( gHUD.m_pHudLayout->FindKey( "CHudWeaponSelection" ) );
	}

	virtual void CycleToPrevWeapon( void )
	{
		// Get the local player.
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		if ( !pPlayer )
			return;

		C_BaseCombatWeapon *pNextWeapon = NULL;
		if ( IsInSelectionMode() )
		{
			// find the next selection spot
			C_BaseCombatWeapon *pWeapon = GetSelectedWeapon();
			if ( !pWeapon )
				return;

			pNextWeapon = FindPrevWeaponInWeaponSelection( GetHudSlot( pWeapon ), GetHudPosition( pWeapon ) );
		}
		else
		{
			// open selection at the current place
			pNextWeapon = pPlayer->GetActiveWeapon();
			if ( pNextWeapon )
			{
				pNextWeapon = FindPrevWeaponInWeaponSelection( GetHudSlot( pNextWeapon ), GetHudPosition( pNextWeapon ) );
			}
		}

		if ( !pNextWeapon )
		{
			// wrap around back to end of weapon list
			pNextWeapon = FindPrevWeaponInWeaponSelection( HUD_WEAPON_SLOTS, MAX_WEAPON_POSITIONS );
		}

		if ( pNextWeapon )
		{
			m_hSelectedWeapon = pNextWeapon;

			if ( hud_fastswitch.GetInt() == HUDTYPE_FASTSWITCH )
			{
				SelectWeapon();
			}
			else if ( !IsInSelectionMode() )
			{
				OpenSelection();
			}

			// Play the "cycle to next weapon" sound
			pPlayer->EmitSound( "Player.WeaponSelectionMoveSlot" );
		}
	}

	virtual void CycleToNextWeapon( void )
	{
		// Get the local player.
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		if ( !pPlayer )
			return;

		C_BaseCombatWeapon *pNextWeapon = NULL;
		if ( IsInSelectionMode() )
		{
			// find the next selection spot
			C_BaseCombatWeapon *pWeapon = GetSelectedWeapon();
			if ( !pWeapon )
				return;

			pNextWeapon = FindNextWeaponInWeaponSelection( GetHudSlot( pWeapon ), GetHudPosition( pWeapon ) );
		}
		else
		{
			// open selection at the current place
			pNextWeapon = pPlayer->GetActiveWeapon();
			if ( pNextWeapon )
			{
				pNextWeapon = FindNextWeaponInWeaponSelection( GetHudSlot( pNextWeapon ), GetHudPosition( pNextWeapon ) );
			}
		}

		if ( !pNextWeapon )
		{
			// wrap around back to start
			pNextWeapon = FindNextWeaponInWeaponSelection( -1, -1 );
		}

		if ( pNextWeapon )
		{
			m_hSelectedWeapon = pNextWeapon;

			if ( hud_fastswitch.GetInt() == HUDTYPE_FASTSWITCH )
			{
				SelectWeapon();
			}
			else if ( !IsInSelectionMode() )
			{
				OpenSelection();
			}

			// Play the "cycle to next weapon" sound
			pPlayer->EmitSound( "Player.WeaponSelectionMoveSlot" );
		}
	}

	C_BaseCombatWeapon *SelectWeaponSlotController( int iSlot, C_BaseCombatWeapon *pActiveWeapon )
	{
		int slotPos = 0;
		C_BaseCombatWeapon *pWeapon = NULL;
		bool bPrev = false;
		if ( IsInSelectionMode() && pActiveWeapon )
		{
			int iActiveSlot = pActiveWeapon->GetSlot_controller();
			if ( iActiveSlot == iSlot )
			{
				slotPos = pActiveWeapon->GetPosition_controller() + 1;
			}
			else if ( ( iActiveSlot == 0 && iSlot == 2 ) || ( iActiveSlot == 2 && iSlot == 0 ) ||
					  ( iActiveSlot == 3 && iSlot == 1 ) || ( iActiveSlot == 1 && iSlot == 3 ) )
			{
				int iPos = pActiveWeapon->GetPosition_controller() - 1;
				if ( iPos != -1 )
				{
					int iPrevSlot = pActiveWeapon->GetSlot_controller();
					pWeapon = GetPrevActivePos( iPrevSlot, iPos );
					bPrev = true;
				}
				else
				{
					slotPos = 0;
				}
			}
		}
		if ( !bPrev )
		{
			pWeapon = GetNextActivePos( iSlot, slotPos );
		}
		if ( pWeapon )
		{
			pActiveWeapon = pWeapon;
		}
		if ( !pActiveWeapon )
		{
			for ( int i = 0; i < 4; i++ )
			{
				pWeapon = GetNextActivePos( i, 0 );
				if ( pWeapon )
					return pWeapon;
			}
			return NULL;
		}
		return pActiveWeapon;
	}

	virtual void SelectWeaponSlot( int iSlot )
	{
		// iSlot is one higher than it should be, since it's the number key, not the 0-based index into the weapons
		--iSlot;

		// Get the local player.
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		if ( !pPlayer )
			return;

		// Don't try and read past our possible number of slots
		if ( iSlot > MAX_WEAPON_SLOTS )
			return;

		// Make sure the player's allowed to switch weapons
		if ( pPlayer->IsAllowedToSwitchWeapons() == false )
			return;

		if ( hud_fastswitch.GetInt() == HUDTYPE_FASTSWITCH )
		{
			FastWeaponSwitch( iSlot );
			return;
		}

		C_BaseCombatWeapon *pActiveWeapon = GetSelectedWeapon();
		C_BaseCombatWeapon *pWeapon;

		if ( hud_fastswitch.GetInt() == HUDTYPE_PLUS )
		{
			pWeapon = SelectWeaponSlotController( iSlot, pActiveWeapon );
		}
		else
		{
			int slotPos = 0;

			// start later in the list
			if ( IsInSelectionMode() && pActiveWeapon && pActiveWeapon->GetSlot() == iSlot )
			{
				slotPos = pActiveWeapon->GetPosition() + 1;
			}

			// find the weapon in this slot
			pWeapon = GetNextActivePos( iSlot, slotPos );
			if ( !pWeapon )
			{
				pWeapon = GetNextActivePos( iSlot, 0 );
			}
		}

		if ( pWeapon )
		{
			// Mark the change
			m_hSelectedWeapon = pWeapon;

			if ( hud_fastswitch.GetInt() == HUDTYPE_PLUS )
			{
				SetWeaponSelected();
				if ( !IsInSelectionMode() )
				{
					OpenSelection();
				}
			}
			else if ( hud_fastswitch.GetInt() == HUDTYPE_FASTSWITCH )
			{
				SelectWeapon();
			}
			else if ( !IsInSelectionMode() )
			{
				// open the weapon selection
				OpenSelection();
			}
		}

		pPlayer->EmitSound( "Player.WeaponSelectionMoveSlot" );
	}

	float GetPrimaryAmmoFraction( C_BaseCombatWeapon *pWeapon );
	float GetSecondaryAmmoFraction( C_BaseCombatWeapon *pWeapon );

	virtual void Paint()
	{
		if ( !ShouldDraw() )
			return;

		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		if ( !pPlayer )
			return;

		C_BaseCombatWeapon *pSelectedWeapon = GetSelectedWeapon();
		if ( !pSelectedWeapon && m_bBootingUp == 0.0f )
			return;

		int iActiveSlot = pSelectedWeapon ? pSelectedWeapon->GetSlot() : m_iBootUpSlot;
		int iActivePos = pSelectedWeapon ? pSelectedWeapon->GetPosition() : 0;

		int i = 0;
		int xpos = 0;
		if ( hud_fastswitch.GetInt() != HUDTYPE_PLUS )
		{
			for ( ; i < HUD_WEAPON_SLOTS; i++ )
			{
				bool bSelectedSlot = ( i == iActiveSlot );
				int wide = bSelectedSlot ? m_iBoxSelectedWidth : m_iBoxSize;
				int ypos = 0;

				for ( int slotpos = 0; slotpos < MAX_WEAPON_POSITIONS; slotpos++ )
				{
					C_BaseCombatWeapon *pWeapon = GetWeaponInSlot( i, slotpos );
					int tall;
					if ( pWeapon && bSelectedSlot )
					{
						bool bSelected = ( slotpos == iActivePos );
						tall = m_iBoxSelectedHeight;
						Color &boxColor = bSelected ? m_cBoxBrightColor : m_cBoxNormalColor;
						Color &bgColor = pWeapon->CanBeSelected() ? m_cBoxCanSelectBgColor : m_cBoxCanotSelectBgColor;

						vgui::surface()->DrawSetColor( bgColor );
						vgui::surface()->DrawFilledRect( xpos, ypos, xpos + wide, ypos + tall );

						int iWeaponID = pWeapon->GetWeaponID();
						int nTexture = GetHudImageTextureID( HUDIMAGE_WEAPON, iWeaponID );
						if ( nTexture != -1 )
						{
							float flScaleX = 1.0f;
							float flScaleY = 1.0f;
							GetHudImageScale( HUDIMAGE_WEAPON, iWeaponID, &flScaleX, &flScaleY );

							int x1 = xpos + m_iBoxSelectedWidth;
							int iImageWide = RoundFloatToInt( m_iImageWidth * flScaleX );
							int iImageTall = RoundFloatToInt( m_iImageHeight * flScaleY );
							int y0 = ypos + m_iImageGap;

							vgui::surface()->DrawSetTexture( nTexture );
							vgui::surface()->DrawSetColor( boxColor );
							vgui::surface()->DrawTexturedRect( x1 - iImageWide, y0, x1, y0 + iImageTall );
						}

						if ( pWeapon->UsesPrimaryAmmo() )
						{
							int x0 = xpos + m_iPrimaryAmmoOffsetX;
							int y0 = ypos + m_iPrimaryAmmoOffsetY;
							int w = m_iPrimaryAmmoWidth;
							int h = m_iPrimaryAmmoHeight;

							int nAmmo = 0;
							int nAmmoType = pWeapon->GetPrimaryAmmoType();
							if ( pWeapon->GetOwner() )
								nAmmo = pWeapon->GetOwner()->GetAmmoCount( nAmmoType );
							int nMaxAmmo = GetAmmoDef()->MaxCarry( nAmmoType );
							if ( pWeapon->UsesClipsForAmmo1() )
							{
								nAmmo += pWeapon->Clip1();
								nMaxAmmo += pWeapon->GetMaxClip1();
							}
							float flFraction = (float)nAmmo / (float)nMaxAmmo;
							if ( flFraction <= 0.0f )
							{
								vgui::surface()->DrawSetColor( ( bSelected ? m_cAmmoEmptySelectColor : m_cAmmoEmptyColor ) );
								vgui::surface()->DrawFilledRect( x0, y0, x0 + w, y0 + h );
							}
							else
							{
								Color &fullColor = bSelected ? m_cAmmoFullSelectColor : m_cAmmoFullColor;
								if ( flFraction < 1.0f )
								{
									int xMid = RoundFloatToInt( RemapValClamped( flFraction, 0.0f, 1.0f, x0, x0 + w ) );
									vgui::surface()->DrawSetColor( bgColor );
									vgui::surface()->DrawFilledRect( xMid, y0, x0 + w, y0 + h );
								}
								int xFill = RoundFloatToInt( RemapValClamped( flFraction, 0.0f, 1.0f, x0, x0 + w ) );
								vgui::surface()->DrawSetColor( fullColor );
								vgui::surface()->DrawFilledRect( x0, y0, xFill, y0 + h );
							}
						}

						if ( pWeapon->UsesSecondaryAmmo() )
						{
							int x0 = xpos + m_iSecondaryAmmoOffsetX;
							int y0 = ypos + m_iSecondaryAmmoOffsetY;
							int w = m_iSecondaryAmmoWidth;
							int h = m_iSecondaryAmmoHeight;

							int nAmmo = 0;
							int nAmmoType = pWeapon->GetSecondaryAmmoType();
							if ( pWeapon->GetOwner() )
								nAmmo = pWeapon->GetOwner()->GetAmmoCount( nAmmoType );
							int nMaxAmmo = GetAmmoDef()->MaxCarry( nAmmoType );
							if ( pWeapon->UsesClipsForAmmo2() )
							{
								nAmmo += pWeapon->Clip2();
								nMaxAmmo += pWeapon->GetMaxClip2();
							}
							float flFraction = (float)nAmmo / (float)nMaxAmmo;
							if ( flFraction <= 0.0f )
							{
								vgui::surface()->DrawSetColor( ( bSelected ? m_cAmmoEmptySelectColor : m_cAmmoEmptyColor ) );
								vgui::surface()->DrawFilledRect( x0, y0, x0 + w, y0 + h );
							}
							else
							{
								Color &fullColor = bSelected ? m_cAmmoFullSelectColor : m_cAmmoFullColor;
								if ( flFraction < 1.0f )
								{
									int xMid = RoundFloatToInt( RemapValClamped( flFraction, 0.0f, 1.0f, x0, x0 + w ) );
									vgui::surface()->DrawSetColor( bgColor );
									vgui::surface()->DrawFilledRect( xMid, y0, x0 + w, y0 + h );
								}
								int xFill = RoundFloatToInt( RemapValClamped( flFraction, 0.0f, 1.0f, x0, x0 + w ) );
								vgui::surface()->DrawSetColor( fullColor );
								vgui::surface()->DrawFilledRect( x0, y0, xFill, y0 + h );
							}
						}
						ypos += tall + m_iBoxYGap;
					}
					else if ( bSelectedSlot )
					{
						if ( slotpos == 0 && m_bBootingUp != 0.0f )
						{
							int tall = m_iBoxSelectedHeight;
							vgui::surface()->DrawSetColor( m_cBoxBrightColor );
							vgui::surface()->DrawFilledRect( xpos, ypos, xpos + wide, ypos + tall );
							ypos += tall + m_iBoxYGap;
						}
					}
					else if ( slotpos == 0 || pWeapon )
					{
						tall = m_iBoxSize;
						vgui::surface()->DrawSetColor( ( pWeapon && pWeapon->CanBeSelected() ) ? m_cBoxCanSelectBgColor : m_cBoxCanotSelectBgColor );
						vgui::surface()->DrawFilledRect( xpos, ypos, xpos + wide, ypos + tall );
						ypos += tall + m_iBoxYGap;
					}
				}

				if ( !static_cast< ClientModeBlackMesaNormal * >( GetClientModeNormal() )->IsFading() )
				{
					wchar_t szSlot[2];
					swprintf( szSlot, ARRAYSIZE( szSlot ), L"%i", i + 1 );

					int tw, th;
					vgui::surface()->GetTextSize( m_hSlotFont, szSlot, tw, th );
					vgui::surface()->DrawSetTextFont( m_hSlotFont );
					vgui::surface()->DrawSetTextColor( m_cSlotTextColor );
					vgui::surface()->DrawSetTextPos( xpos + m_iBoxSize - tw, m_iBoxSize - th );
					vgui::surface()->DrawUnicodeString( szSlot );
				}

				xpos += wide + m_iBoxXGap;
			}
			return;
		}

		float flAge = gpGlobals->curtime - m_flSelectionTime;
		float flAlpha;
		if ( flAge < 0.9f )
		{
			flAlpha = 1.0f;
		}
		else
		{
			flAlpha = flAge * -0.625f + 1.5625f;
			if ( flAlpha <= 0.0f )
			{
				HideSelection();
				m_hSelectedWeapon = NULL;
				return;
			}
		}

		int boxWide = m_iBoxSelectedWidth * 1.2f;
		int boxTall = m_iBoxSelectedHeight * 1.2f;

		int wide, tall;
		GetSize( wide, tall );
		int px, py;
		GetPos( px, py );

		int xCentre = wide / 2 - boxWide / 2;
		int yCentre = tall / 2 - boxTall / 2;

		for ( int iDir = 0; iDir < 4; iDir++ )
		{
			int xpos, ypos;
			if ( iDir == 0 )
			{
				xpos = xCentre;
				ypos = yCentre - boxTall;
			}
			else if ( iDir == 1 )
			{
				xpos = boxWide / 2 + wide / 2;
				ypos = yCentre;
			}
			else if ( iDir == 2 )
			{
				xpos = xCentre;
				ypos = tall / 2 + boxTall / 2;
			}
			else
			{
				xpos = xCentre - boxWide;
				ypos = yCentre;
			}

			xpos -= px;
			ypos -= py;

			for ( int slotpos = 0; slotpos < MAX_WEAPON_POSITIONS; slotpos++ )
			{
				C_BasePlayer *player = C_BasePlayer::GetLocalPlayer();
				if ( !player )
					continue;
				for ( int iWeapon = 0; iWeapon < MAX_WEAPONS; iWeapon++ )
				{
				C_BaseCombatWeapon *pWeapon = player->GetWeapon( iWeapon );
				if ( !pWeapon || pWeapon->GetSlot_controller() != iDir || pWeapon->GetPosition_controller() != slotpos )
					continue;

				bool bSelected = ( pSelectedWeapon == pWeapon );
				Color boxColor = bSelected ? m_cBoxBrightColor : m_cBoxNormalColor;
				Color bgColor = FadeColor( pWeapon->CanBeSelected() ? m_cBoxCanSelectBgColor : m_cBoxCanotSelectBgColor, flAlpha );

				vgui::surface()->DrawSetColor( bgColor );
				vgui::surface()->DrawFilledRect( xpos, ypos, xpos + boxWide, ypos + boxTall );

				int iWeaponID = pWeapon->GetWeaponID();
				int nTexture = GetHudImageTextureID( HUDIMAGE_WEAPON, iWeaponID );
				if ( nTexture != -1 )
				{
					float flScaleX = 1.0f;
					float flScaleY = 1.0f;
					GetHudImageScale( HUDIMAGE_WEAPON, iWeaponID, &flScaleX, &flScaleY );

					int x1 = xpos + boxWide;
					int iImageWide = RoundFloatToInt( flScaleX * 1.2f * m_iImageWidth );
					int iImageTall = RoundFloatToInt( flScaleY * 1.2f * m_iImageHeight );
					int y0 = ypos + m_iImageGap;

					vgui::surface()->DrawSetTexture( nTexture );
					vgui::surface()->DrawSetColor( FadeColor( boxColor, flAlpha ) );
					vgui::surface()->DrawTexturedRect( x1 - iImageWide, y0, x1, y0 + iImageTall );
				}

				if ( pWeapon->UsesPrimaryAmmo() )
				{
					int x0 = xpos + m_iPrimaryAmmoOffsetX;
					int y0 = ypos + m_iPrimaryAmmoOffsetY;
					int w = (int)( m_iPrimaryAmmoWidth * 1.2f );
					int h = (int)( m_iPrimaryAmmoHeight * 1.2f );

					float flFraction = GetPrimaryAmmoFraction( pWeapon );
					if ( flFraction <= 0.0f )
					{
						vgui::surface()->DrawSetColor( FadeColor( bSelected ? m_cAmmoEmptySelectColor : m_cAmmoEmptyColor, flAlpha ) );
						vgui::surface()->DrawFilledRect( x0, y0, x0 + w, y0 + h );
					}
					else
					{
						Color fullColor = bSelected ? m_cAmmoFullSelectColor : m_cAmmoFullColor;
						if ( flFraction < 1.0f )
						{
							int xMid = RoundFloatToInt( RemapValClamped( flFraction, 0.0f, 1.0f, x0, x0 + w ) );
							vgui::surface()->DrawSetColor( FadeColor( bgColor, flAlpha ) );
							vgui::surface()->DrawFilledRect( xMid, y0, x0 + w, y0 + h );
						}
						int xFill = RoundFloatToInt( RemapValClamped( flFraction, 0.0f, 1.0f, x0, x0 + w ) );
						vgui::surface()->DrawSetColor( FadeColor( fullColor, flAlpha ) );
						vgui::surface()->DrawFilledRect( x0, y0, xFill, y0 + h );
					}
				}

				if ( pWeapon->UsesSecondaryAmmo() )
				{
					int x0 = xpos + m_iSecondaryAmmoOffsetX;
					int y0 = ypos + m_iSecondaryAmmoOffsetY;
					int w = (int)( m_iSecondaryAmmoWidth * 1.2f );
					int h = m_iSecondaryAmmoHeight;

					float flFraction = GetSecondaryAmmoFraction( pWeapon );
					if ( flFraction <= 0.0f )
					{
						vgui::surface()->DrawSetColor( FadeColor( bSelected ? m_cAmmoEmptySelectColor : m_cAmmoEmptyColor, flAlpha ) );
						vgui::surface()->DrawFilledRect( x0, y0, x0 + w, y0 + (int)( h * 1.2f ) );
					}
					else
					{
						Color fullColor = bSelected ? m_cAmmoFullSelectColor : m_cAmmoFullColor;
						if ( flFraction < 1.0f )
						{
							int xMid = RoundFloatToInt( RemapValClamped( flFraction, 0.0f, 1.0f, x0, x0 + w ) );
							vgui::surface()->DrawSetColor( FadeColor( bgColor, flAlpha ) );
							vgui::surface()->DrawFilledRect( xMid, y0, x0 + w, y0 + (int)( h * 1.2f ) );
						}
						int xFill = RoundFloatToInt( RemapValClamped( flFraction, 0.0f, 1.0f, x0, x0 + w ) );
						vgui::surface()->DrawSetColor( FadeColor( fullColor, flAlpha ) );
						vgui::surface()->DrawFilledRect( x0, y0, xFill, y0 + (int)( h * 1.2f ) );
					}
				}

				if ( iDir == 0 )
					ypos -= boxTall + m_iBoxYGap;
				else if ( iDir == 1 )
					xpos += boxWide + m_iBoxXGap;
				else if ( iDir == 2 )
					ypos += boxTall + m_iBoxYGap;
				else
					xpos -= boxWide + m_iBoxXGap;
				break;
				}
			}
		}
	}

private:
	void UpdateTeamColors()
	{
		C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
		Color clr;
		if ( !pPlayer )
			return;

		pPlayer->GetTeamColor( clr );
		m_cBoxNormalColor.SetColor( clr.r(), clr.g(), clr.b(), m_cBoxNormalColor.a() );
		m_cBoxBrightColor.SetColor( clr.r(), clr.g(), clr.b(), m_cBoxBrightColor.a() );
		m_cSlotTextColor.SetColor( clr.r(), clr.g(), clr.b(), m_cSlotTextColor.a() );
		m_cBoxCanSelectBgColor.SetColor( clr.r(), clr.g(), clr.b(), m_cBoxCanSelectBgColor.a() );
		m_cBoxCanotSelectBgColor.SetColor( clr.r(), clr.g(), clr.b(), m_cBoxCanotSelectBgColor.a() );
		m_cAmmoFullColor.SetColor( clr.r(), clr.g(), clr.b(), m_cAmmoFullColor.a() );
		m_cAmmoEmptyColor.SetColor( clr.r(), clr.g(), clr.b(), m_cAmmoEmptyColor.a() );
		m_cAmmoFullSelectColor.SetColor( clr.r(), clr.g(), clr.b(), m_cAmmoFullSelectColor.a() );
		m_cAmmoEmptySelectColor.SetColor( clr.r(), clr.g(), clr.b(), m_cAmmoEmptySelectColor.a() );
	}

	// controller layout: the next weapon along the pressed direction, or back towards the
	// centre when the opposite direction is pressed
	C_BaseCombatWeapon *FindControllerWeapon( C_BaseCombatWeapon *pActiveWeapon, int iSlot )
	{
		int slotPos = 0;
		if ( IsInSelectionMode() && pActiveWeapon )
		{
			int iActiveSlot = pActiveWeapon->GetSlot_controller();
			if ( iActiveSlot == iSlot )
			{
				slotPos = pActiveWeapon->GetPosition_controller() + 1;
			}
			else if ( ( iActiveSlot == 0 && iSlot == 2 ) || ( iActiveSlot == 2 && iSlot == 0 ) ||
					  ( iActiveSlot == 3 && iSlot == 1 ) || ( iActiveSlot == 1 && iSlot == 3 ) )
			{
				int iPos = pActiveWeapon->GetPosition_controller() - 1;
				if ( iPos != -1 )
					return GetPrevActivePos( pActiveWeapon->GetSlot_controller(), iPos );
			}
		}

		return GetNextActivePos( iSlot, slotPos );
	}

	static Color FadeColor( const Color &clr, float flAlpha )
	{
		Color faded = clr;
		faded[3] = (unsigned int)faded[3] * flAlpha;
		return faded;
	}

	// the controller layout has its own slot and position per weapon
	static int GetHudSlot( C_BaseCombatWeapon *pWeapon )
	{
		return ( hud_fastswitch.GetInt() == HUDTYPE_PLUS ) ? pWeapon->GetSlot_controller() : pWeapon->GetSlot();
	}

	static int GetHudPosition( C_BaseCombatWeapon *pWeapon )
	{
		return ( hud_fastswitch.GetInt() == HUDTYPE_PLUS ) ? pWeapon->GetPosition_controller() : pWeapon->GetPosition();
	}

	C_BaseCombatWeapon *GetWeaponInControllerSlot( int iSlot, int iSlotPos )
	{
		C_BasePlayer *player = C_BasePlayer::GetLocalPlayer();
		if ( !player )
			return NULL;

		for ( int i = 0; i < MAX_WEAPONS; i++ )
		{
			C_BaseCombatWeapon *pWeapon = player->GetWeapon( i );

			if ( pWeapon == NULL )
				continue;

			if ( pWeapon->GetSlot_controller() == iSlot && pWeapon->GetPosition_controller() == iSlotPos )
				return pWeapon;
		}

		return NULL;
	}

	//-----------------------------------------------------------------------------
	// Purpose: Returns the next available weapon item in the weapon selection
	//-----------------------------------------------------------------------------
	C_BaseCombatWeapon *FindNextWeaponInWeaponSelection( int iCurrentSlot, int iCurrentPosition )
	{
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		if ( !pPlayer )
			return NULL;

		C_BaseCombatWeapon *pNextWeapon = NULL;

		// search all the weapons looking for the closest next
		int iLowestNextSlot = HUD_WEAPON_SLOTS;
		int iLowestNextPosition = MAX_WEAPON_POSITIONS;
		for ( int i = 0; i < MAX_WEAPONS; i++ )
		{
			C_BaseCombatWeapon *pWeapon = pPlayer->GetWeapon( i );
			if ( !pWeapon )
				continue;

			if ( pWeapon->CanBeSelected() )
			{
				int weaponSlot = pWeapon->GetSlot(), weaponPosition = pWeapon->GetPosition();

				// see if this weapon is further ahead in the selection list
				if ( weaponSlot > iCurrentSlot || ( weaponSlot == iCurrentSlot && weaponPosition > iCurrentPosition ) )
				{
					// see if this weapon is closer than the current lowest
					if ( weaponSlot < iLowestNextSlot || ( weaponSlot == iLowestNextSlot && weaponPosition < iLowestNextPosition ) )
					{
						iLowestNextSlot = weaponSlot;
						iLowestNextPosition = weaponPosition;
						pNextWeapon = pWeapon;
					}
				}
			}
		}

		return pNextWeapon;
	}

	//-----------------------------------------------------------------------------
	// Purpose: Returns the prior available weapon item in the weapon selection
	//-----------------------------------------------------------------------------
	C_BaseCombatWeapon *FindPrevWeaponInWeaponSelection( int iCurrentSlot, int iCurrentPosition )
	{
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		if ( !pPlayer )
			return NULL;

		C_BaseCombatWeapon *pPrevWeapon = NULL;

		// search all the weapons looking for the closest next
		int iLowestPrevSlot = -1;
		int iLowestPrevPosition = -1;
		for ( int i = 0; i < MAX_WEAPONS; i++ )
		{
			C_BaseCombatWeapon *pWeapon = pPlayer->GetWeapon( i );
			if ( !pWeapon )
				continue;

			if ( pWeapon->CanBeSelected() )
			{
				int weaponSlot = pWeapon->GetSlot(), weaponPosition = pWeapon->GetPosition();

				// see if this weapon is further ahead in the selection list
				if ( weaponSlot < iCurrentSlot || ( weaponSlot == iCurrentSlot && weaponPosition < iCurrentPosition ) )
				{
					// see if this weapon is closer than the current lowest
					if ( weaponSlot > iLowestPrevSlot || ( weaponSlot == iLowestPrevSlot && weaponPosition > iLowestPrevPosition ) )
					{
						iLowestPrevSlot = weaponSlot;
						iLowestPrevPosition = weaponPosition;
						pPrevWeapon = pWeapon;
					}
				}
			}
		}

		return pPrevWeapon;
	}

	//-----------------------------------------------------------------------------
	// Purpose: Opens the next weapon in the slot
	//-----------------------------------------------------------------------------
	void FastWeaponSwitch( int iWeaponSlot )
	{
		// get the slot the player's weapon is in
		C_BasePlayer *pPlayer = C_BasePlayer::GetLocalPlayer();
		if ( !pPlayer )
			return;

		// see where we should start selection
		int iPosition = -1;
		C_BaseCombatWeapon *pActiveWeapon = pPlayer->GetActiveWeapon();
		if ( pActiveWeapon && pActiveWeapon->GetSlot() == iWeaponSlot )
		{
			// start after this weapon
			iPosition = pActiveWeapon->GetPosition();
		}

		C_BaseCombatWeapon *pNextWeapon = NULL;

		// search for the weapon after the current one
		pNextWeapon = FindNextWeaponInWeaponSelection( iWeaponSlot, iPosition );
		// make sure it's in the same bucket
		if ( !pNextWeapon || pNextWeapon->GetSlot() != iWeaponSlot )
		{
			// just look for any weapon in this slot
			pNextWeapon = FindNextWeaponInWeaponSelection( iWeaponSlot, -1 );
		}

		// see if we found a weapon that's different from the current and in the selected slot
		if ( pNextWeapon && pNextWeapon != pActiveWeapon && pNextWeapon->GetSlot() == iWeaponSlot )
		{
			// select the new weapon
			::input->MakeWeaponSelection( pNextWeapon );
		}
		else if ( pNextWeapon != pActiveWeapon )
		{
			// error sound
			pPlayer->EmitSound( "Player.DenyWeaponSelection" );
		}
	}

	CPanelAnimationVar( float, m_bBootingUp, "BootingUp", "0" );
	CPanelAnimationVar( float, m_iBootUpSlot, "BootUpSlot", "0" );

	CPanelAnimationVar( Color, m_cBoxNormalColor, "BoxNormalColor", "Orange" );
	CPanelAnimationVar( Color, m_cBoxBrightColor, "BoxBrightColor", "Orange" );
	CPanelAnimationVar( Color, m_cSlotTextColor, "SlotTextColor", "Orange" );
	CPanelAnimationVar( Color, m_cBoxCanSelectBgColor, "BoxCanSelectBgColor", "Orange" );
	CPanelAnimationVar( Color, m_cBoxCanotSelectBgColor, "BoxCanotSelectBgColor", "Orange" );
	CPanelAnimationVar( Color, m_cAmmoFullColor, "AmmoFullColor", "Orange" );
	CPanelAnimationVar( Color, m_cAmmoEmptyColor, "AmmoEmptyColor", "Orange" );
	CPanelAnimationVar( Color, m_cAmmoFullSelectColor, "AmmoFullSelectColor", "Orange" );
	CPanelAnimationVar( Color, m_cAmmoEmptySelectColor, "AmmoEmptySelectColor", "Orange" );

	CPanelAnimationVar( vgui::HFont, m_hSlotFont, "slotfont", "Default" );

	CPanelAnimationVarAliasType( int, m_iBoxXGap, "BoxXGap", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iBoxYGap, "BoxYGap", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iBoxSize, "BoxSize", "10", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iBoxSelectedHeight, "BoxSelectedHeight", "28", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iBoxSelectedWidth, "BoxSelectedWidth", "80", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iImageGap, "ImageGap", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iImageWidth, "ImageWidth", "80", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iImageHeight, "ImageHeight", "28", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iPrimaryAmmoOffsetX, "PrimaryAmmoOffsetX", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iPrimaryAmmoOffsetY, "PrimaryAmmoOffsetY", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iPrimaryAmmoWidth, "PrimaryAmmoWidth", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iPrimaryAmmoHeight, "PrimaryAmmoHeight", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iSecondaryAmmoOffsetX, "SecondaryAmmoOffsetX", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iSecondaryAmmoOffsetY, "SecondaryAmmoOffsetY", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iSecondaryAmmoWidth, "SecondaryAmmoWidth", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iSecondaryAmmoHeight, "SecondaryAmmoHeight", "0", "proportional_int" );

#ifdef _MSC_VER
	NOINLINE void BootUp();
#else
	void BootUp();
#endif
	friend void HudWeaponSelectionBootUp();
};

DECLARE_HUDELEMENT( CHudWeaponSelection );

void CHudWeaponSelection::BootUp()
{
	vgui::AnimationController *pController = vgui::GetAnimationController();
	if ( !pController )
		return;

	m_bBootingUp = 1.0f;
	pController->RunAnimationCommand( this, "BootingUp", 0.0f, 0.0f, 2.0f, vgui::AnimationController::INTERPOLATOR_LINEAR );
	pController->RunAnimationCommand( this, "BootUpSlot", 6.0f, 0.0f, 2.0f, vgui::AnimationController::INTERPOLATOR_LINEAR );
}

void HudWeaponSelectionBootUp()
{
	CHudWeaponSelection *pSelection = GET_HUDELEMENT( CHudWeaponSelection );
	if ( !pSelection )
		return;

	pSelection->BootUp();
}

float CHudWeaponSelection::GetPrimaryAmmoFraction( C_BaseCombatWeapon *pWeapon )
{
	int nAmmoType = pWeapon->GetPrimaryAmmoType();
	int nAmmo = pWeapon->GetOwner() ? pWeapon->GetOwner()->GetAmmoCount( nAmmoType ) : 0;

	int nMaxAmmo = GetAmmoDef()->MaxCarry( nAmmoType );
	if ( pWeapon->UsesClipsForAmmo1() )
	{
		nAmmo += pWeapon->Clip1();
		nMaxAmmo += pWeapon->GetMaxClip1();
	}

	return (float)nAmmo / (float)nMaxAmmo;
}

float CHudWeaponSelection::GetSecondaryAmmoFraction( C_BaseCombatWeapon *pWeapon )
{
	int nAmmoType = pWeapon->GetSecondaryAmmoType();
	int nAmmo = pWeapon->GetOwner() ? pWeapon->GetOwner()->GetAmmoCount( nAmmoType ) : 0;

	int nMaxAmmo = GetAmmoDef()->MaxCarry( nAmmoType );
	if ( pWeapon->UsesClipsForAmmo2() )
	{
		nAmmo += pWeapon->Clip2();
		nMaxAmmo += pWeapon->GetMaxClip2();
	}

	return (float)nAmmo / (float)nMaxAmmo;
}
