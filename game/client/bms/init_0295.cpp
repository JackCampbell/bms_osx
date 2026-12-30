//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: damage type / pickup indicator: a queue of pulsing icons, one per damage type taken
//			(vgui/hud/damage_<type>) and for health and armor pickups. A damage type without such a material
//			has no icon. Position, "fadedelay" and "fadetime" are in CHudDamageType in scripts/hudlayout.res.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "gamerules.h"
#include "bms_shareddefs.h"
#include "hud_bms_player.h"
#include "materialsystem/imaterialsystem.h"
#include "tier1/refcount.h"
#include "vgui/IImage.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Panel.h"
#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/AnimationController.h"
#include "vgui_controls/QueuePanel.h"
#include "hud_staticimage.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

void HudDamageTypeBootUp();

static void __MsgFunc_CHudDamageType_TakeDamage( bf_read &msg );
static void __MsgFunc_CHudDamageType_TakeHealth( bf_read &msg );
static void __MsgFunc_CHudDamageType_TakeArmor( bf_read &msg );
static void __MsgFunc_CHudDamageType_TakeRadiationAmmo( bf_read &msg );

class CHudDamageType : public CHudElement, public vgui::QueuePanel
{
	DECLARE_CLASS_SIMPLE( CHudDamageType, QueuePanel );
public:
	// Deletes its image with the panel.
	class AutoCleanupImagePanel : public vgui::ImagePanel
	{
		DECLARE_CLASS_SIMPLE( AutoCleanupImagePanel, ImagePanel );
	public:
		AutoCleanupImagePanel( const char *name ) : BaseClass( NULL, name )
		{
		}

		~AutoCleanupImagePanel()
		{
			if ( GetImage() )
				delete GetImage();
		}

		virtual void OnThink()
		{
			BaseClass::OnThink();
#ifdef _MSC_VER
			const double flMidpoint = ( 1.0 + 150.0 / 255.0 ) * 0.5;
#else
			const float flMidpoint = ( 1.0f + 150.0f / 255.0f ) * 0.5f;
#endif
			// One pulse a second, between 59% and 100% of the alpha
			float flPulse = cos( gpGlobals->curtime * 2.0f * M_PI ) * ( 1.0f - flMidpoint ) + flMidpoint;
			SetAlpha( flPulse * m_flAlphaMax );
		}

		CPanelAnimationVar( float, m_flAlphaMax, "alpha", "255" );
	};

	CHudDamageType( const char *pElementName ) : CHudElement( pElementName ), BaseClass( g_pClientMode->GetViewport(), pElementName )
	{
		HOOK_HUD_MESSAGE( CHudDamageType, TakeDamage );
		HOOK_HUD_MESSAGE( CHudDamageType, TakeHealth );
		HOOK_HUD_MESSAGE( CHudDamageType, TakeArmor );
		HOOK_HUD_MESSAGE( CHudDamageType, TakeRadiationAmmo );
		SetHiddenBits( HIDEHUD_HEALTH | HIDEHUD_PLAYERDEAD | HIDEHUD_NEEDSUIT );
		UnregisterForRenderGroup( "nopostprocess" );
	}

	virtual void VidInit()
	{
		RemoveAllPanels();
	}

	void ShowDamageTypes( unsigned int bitsDamage )
	{
		for ( int i = 0; i < 32; i++ )
		{
			if ( bitsDamage & ( 1 << i ) )
			{
				char szTexture[256];
				V_snprintf( szTexture, sizeof( szTexture ), "vgui/hud/damage_%s", DamageIDToClassname( i ) );
				ShowIcon( szTexture, VarArgs( "%i", i ) );
			}
		}
	}

	// Restarts the icon's pulse if it is queued already, otherwise queues a new one.
	bool ShowIcon( const char *pszTexture, const char *pszName )
	{
		AutoCleanupImagePanel *pIcon = static_cast< AutoCleanupImagePanel * >( FindChildByName( pszName ) );
		if ( pIcon )
		{
			GetAnimationController()->CancelAnimation( pIcon, "alpha" );
			pIcon->m_flAlphaMax = 255.0f;
			RefreshPanel( pIcon, 255.0f );
			return true;
		}

		IMaterial *pMaterial = materials->FindMaterial( pszTexture, TEXTURE_GROUP_VGUI, false );
		if ( IsErrorMaterial( pMaterial ) )
			return false;

		pIcon = new AutoCleanupImagePanel( pszName );
		pIcon->SetImage( new StaticImage( pszTexture, true ) );
		pIcon->SetDrawColor( GetIconColor() );
		pIcon->SetShouldScaleImage( true );
		pIcon->SetWide( GetTall() );
		AddPanel( pIcon );
		return true;
	}

#ifdef _MSC_VER
	FORCEINLINE void MsgFunc_TakeDamage( bf_read &msg )
#else
	void MsgFunc_TakeDamage( bf_read &msg )
#endif
	{
		ShowDamageTypes( msg.ReadLong() );
	}

private:
	// The local player's team colour in team games, the foreground colour otherwise.
	Color GetIconColor()
	{
		if ( g_pGameRules && g_pGameRules->IsTeamplay() )
		{
			C_BlackMesaPlayer *pPlayer = C_BlackMesaPlayer::GetLocalBlackMesaPlayer();
			Color clrTeam;
			if ( pPlayer )
			{
				pPlayer->GetTeamColor( clrTeam );
				return Color( clrTeam.r(), clrTeam.g(), clrTeam.b(), GetFgColor().a() );
			}
		}
		return GetFgColor();
	}
};

DECLARE_HUDELEMENT( CHudDamageType );

// Boot-up sequence (TU 291): every damage type icon at once.
void HudDamageTypeBootUp()
{
	CHudDamageType *pElement = GET_HUDELEMENT( CHudDamageType );
	if ( pElement )
	{
		pElement->ShowDamageTypes( -1 );
	}
}

DECLARE_HUD_MESSAGE( CHudDamageType, TakeDamage );

static void __MsgFunc_CHudDamageType_TakeArmor( bf_read &msg )
{
	CHudDamageType *pElement = GET_HUDELEMENT( CHudDamageType );
	pElement->ShowIcon( "vgui/hud/item_battery", "TakeArmor" );
}

static void __MsgFunc_CHudDamageType_TakeHealth( bf_read &msg )
{
	CHudDamageType *pElement = GET_HUDELEMENT( CHudDamageType );
	pElement->ShowIcon( "vgui/hud/hud_health", "TakeHealth" );
}

// The server never sends this message
static void __MsgFunc_CHudDamageType_TakeRadiationAmmo( bf_read &msg )
{
	CHudDamageType *pElement = GET_HUDELEMENT( CHudDamageType );
	pElement->ShowIcon( "vgui/hud/damage_radiation", "TakeRadiationAmmo" );
}
