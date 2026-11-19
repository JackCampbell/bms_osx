//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: damage type / pickup indicator: a queue of pulsing icons, one per damage type taken
//			(vgui/hud/damage_<type>) and for health, armor and radiation ammo pickups.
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

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

namespace vgui
{
// Crowbar's vgui_controls panel that shows queued child panels one after another (0x190 bytes).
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
	virtual void RemoveAllPanels();
	virtual void AddPanel( Panel *pPanel );

	// Shows a queued panel again at the given alpha.
	void RefreshPanel( Panel *pPanel, float flAlpha );

private:
	unsigned char m_QueueData[0x188 - sizeof( Panel )];
};

// Crowbar's vgui_controls image of a texture file (0x30 bytes).
class StaticImage : public CRefCounted<>, public IImage
{
public:
	StaticImage( const char *pszTextureName, bool bHardwareFiltered );

	virtual void Paint();
	virtual void SetPos( int x, int y );
	virtual void GetContentSize( int &wide, int &tall );
	virtual void GetSize( int &wide, int &tall );
	virtual void SetSize( int wide, int tall );
	virtual void SetColor( Color col );
	virtual bool Evict();
	virtual int GetNumFrames();
	virtual void SetFrame( int nFrame );
	virtual HTexture GetID();
	virtual void SetRotation( int iRotation );

private:
	int m_ImageData[9];
};
}

void HudDamageTypeBootUp();

static void __MsgFunc_CHudDamageType_TakeDamage( bf_read &msg );
static void __MsgFunc_CHudDamageType_TakeHealth( bf_read &msg );
static void __MsgFunc_CHudDamageType_TakeArmor( bf_read &msg );
static void __MsgFunc_CHudDamageType_TakeRadiationAmmo( bf_read &msg );

class CHudDamageType : public CHudElement, public vgui::QueuePanel
{
	DECLARE_CLASS_SIMPLE( CHudDamageType, vgui::QueuePanel );
public:
	// Deletes its image with the panel.
	class AutoCleanupImagePanel : public vgui::ImagePanel
	{
		DECLARE_CLASS_SIMPLE( AutoCleanupImagePanel, vgui::ImagePanel );
	public:
		AutoCleanupImagePanel( Panel *parent, const char *name ) : BaseClass( parent, name )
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
			float flPulse = cos( gpGlobals->curtime * 2.0f * M_PI ) * 0.20588231f + 0.7941177f;
			SetAlpha( flPulse * m_flAlphaMax );
		}

		CPanelAnimationVar( float, m_flAlphaMax, "alpha", "255" );
	};

	CHudDamageType( const char *pElementName ) : CHudElement( pElementName ), BaseClass( g_pClientMode->GetViewport(), "CHudDamageType" )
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
				ShowIcon( VarArgs( "%i", i ), szTexture );
			}
		}
	}

	// Restarts the icon's pulse if it is queued already, otherwise queues a new one.
	void ShowIcon( const char *pszName, const char *pszTexture )
	{
		AutoCleanupImagePanel *pIcon = static_cast< AutoCleanupImagePanel * >( FindChildByName( pszName ) );
		if ( pIcon )
		{
			GetAnimationController()->CancelAnimation( pIcon, "alpha" );
			pIcon->m_flAlphaMax = 255.0f;
			RefreshPanel( pIcon, 255.0f );
			return;
		}

		IMaterial *pMaterial = materials->FindMaterial( pszTexture, TEXTURE_GROUP_VGUI, false );
		if ( IsErrorMaterial( pMaterial ) )
			return;

		pIcon = new AutoCleanupImagePanel( NULL, pszName );
		pIcon->SetImage( new StaticImage( pszTexture, true ) );
		pIcon->SetDrawColor( GetIconColor() );
		pIcon->SetShouldScaleImage( true );
		pIcon->SetWide( GetTall() );
		AddPanel( pIcon );
	}

	void MsgFunc_TakeDamage( bf_read &msg )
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
	( GET_HUDELEMENT( CHudDamageType ) )->ShowIcon( "TakeArmor", "vgui/hud/item_battery" );
}

static void __MsgFunc_CHudDamageType_TakeHealth( bf_read &msg )
{
	( GET_HUDELEMENT( CHudDamageType ) )->ShowIcon( "TakeHealth", "vgui/hud/hud_health" );
}

static void __MsgFunc_CHudDamageType_TakeRadiationAmmo( bf_read &msg )
{
	( GET_HUDELEMENT( CHudDamageType ) )->ShowIcon( "TakeRadiationAmmo", "vgui/hud/damage_radiation" );
}
