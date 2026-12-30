//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xen heal pool overlay: while the player stands in a healing pool the screen gets
//			the material effects/xen_healpool_overlay. That material is the only thing to edit: the "World" panel
//			with four corner quads (vgui/hud/hud_healpool) is created but never drawn.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "clientmode_bmsnormal.h"
#include "view.h"
#include "iviewrender.h"
#include "utlmap.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Panel.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

static void __MsgFunc_CHudHealPool_StartTouchPool( bf_read &msg );
static void __MsgFunc_CHudHealPool_EndTouchPool( bf_read &msg );

struct HealPoolQuad_t
{
	Vector verts[4];
	float u[4];
	float v[4];
};

class CHudHealPool : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudHealPool, Panel );
public:
	class CHealPoolPanel : public vgui::Panel
	{
		DECLARE_CLASS_SIMPLE( CHealPoolPanel, Panel );
	public:
		CHealPoolPanel( vgui::Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName )
		{
			SetPaintBackgroundEnabled( false );
			m_Material.Init( "vgui/hud/hud_healpool", TEXTURE_GROUP_VGUI, true );
			SetDefLessFunc( m_Quads );
			m_flStartTime = 0.0f;
			m_bEnding = false;
		}

		virtual void Paint() {}							// empty, so m_Quads and m_Material are unused

		// One quad per screen corner, each 40% of the panel, texture mirrored towards the corner.
		void SetupQuads()
		{
			int nWide = GetWide();
			int nTall = GetTall();
#ifdef _MSC_VER
			float flCornerWide = ( (float)nWide * 0.5f ) * 0.8;
			float flCornerTall = ( (float)nTall * 0.5f ) * 0.8;
#else
			float flCornerWide = (float)nWide * 0.4;
			float flCornerTall = (float)nTall * 0.4;
#endif

			HealPoolQuad_t quad;
			quad.verts[0] = Vector( 0.0f, 0.0f, 0.0f );
			quad.u[0] = 0.0f;
			quad.v[0] = 0.0f;
			quad.verts[1] = Vector( flCornerWide, 0.0f, 0.0f );
			quad.u[1] = 1.0f;
			quad.v[1] = 0.0f;
			quad.verts[2] = Vector( flCornerWide, flCornerTall, 0.0f );
			quad.u[2] = 1.0f;
			quad.v[2] = 1.0f;
			quad.verts[3] = Vector( 0.0f, flCornerTall, 0.0f );
			quad.u[3] = 0.0f;
			quad.v[3] = 1.0f;
			m_Quads.InsertOrReplace( 0, quad );

			quad.verts[0] = Vector( nWide - flCornerWide, 0.0f, 0.0f );
			quad.u[0] = 1.0f;
			quad.v[0] = 0.0f;
			quad.verts[1] = Vector( nWide - 1, 0.0f, 0.0f );
			quad.u[1] = 0.0f;
			quad.v[1] = 0.0f;
			quad.verts[2] = Vector( nWide - 1, flCornerTall, 0.0f );
			quad.u[2] = 0.0f;
			quad.v[2] = 1.0f;
			quad.verts[3] = Vector( nWide - flCornerWide, flCornerTall, 0.0f );
			quad.u[3] = 1.0f;
			quad.v[3] = 1.0f;
			m_Quads.InsertOrReplace( -1, quad );

			quad.verts[0] = Vector( 0.0f, nTall - flCornerTall, 0.0f );
			quad.u[0] = 0.0f;
			quad.v[0] = 1.0f;
			quad.verts[1] = Vector( flCornerWide, nTall - flCornerTall, 0.0f );
			quad.u[1] = 1.0f;
			quad.v[1] = 1.0f;
			quad.verts[2] = Vector( flCornerWide, nTall - 1, 0.0f );
			quad.u[2] = 1.0f;
			quad.v[2] = 0.0f;
			quad.verts[3] = Vector( 0.0f, nTall - 1, 0.0f );
			quad.u[3] = 0.0f;
			quad.v[3] = 0.0f;
			m_Quads.InsertOrReplace( -2, quad );

			quad.verts[0] = Vector( nWide - flCornerWide, nTall - flCornerTall, 0.0f );
			quad.u[0] = 1.0f;
			quad.v[0] = 1.0f;
			quad.verts[1] = Vector( nWide - 1, nTall - flCornerTall, 0.0f );
			quad.u[1] = 0.0f;
			quad.v[1] = 1.0f;
			quad.verts[2] = Vector( nWide - 1, nTall - 1, 0.0f );
			quad.u[2] = 0.0f;
			quad.v[2] = 0.0f;
			quad.verts[3] = Vector( nWide - flCornerWide, nTall - 1, 0.0f );
			quad.u[3] = 1.0f;
			quad.v[3] = 0.0f;
			m_Quads.InsertOrReplace( -3, quad );
		}

		CUtlMap< int, HealPoolQuad_t, unsigned short > m_Quads;
		CMaterialReference m_Material;
		float m_flStartTime;
		bool m_bEnding;
	};

	CHudHealPool( const char *pElementName ) : CHudElement( pElementName ), BaseClass( GetClientModeBlackMesaNormal()->GetViewport(), pElementName )
	{
		HOOK_HUD_MESSAGE( CHudHealPool, StartTouchPool );
		HOOK_HUD_MESSAGE( CHudHealPool, EndTouchPool );
		SetHiddenBits( HIDEHUD_HEALTH | HIDEHUD_PLAYERDEAD | HIDEHUD_NEEDSUIT );
		UnregisterForRenderGroup( "nopostprocess" );
	}

	virtual void ApplySettings( KeyValues *inResourceData )
	{
		BaseClass::ApplySettings( inResourceData );
		SetSize( ScreenWidth(), ScreenHeight() );
	}

	virtual void Reset()
	{
		for ( int i = 0; i < GetChildCount(); i++ )
		{
			if ( dynamic_cast< CHealPoolPanel * >( GetChild( i ) ) )
				GetChild( i )->MarkForDeletion();
		}
	}

#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void StartHealPoolPanel()
	{
		CHealPoolPanel *pPanel = static_cast< CHealPoolPanel * >( FindChildByName( "World" ) );
		if ( pPanel )
		{
			pPanel->m_bEnding = false;
		}
		else
		{
			pPanel = new CHealPoolPanel( this, "World" );
			pPanel->SetSize( GetWide(), GetTall() );
			pPanel->SetFgColor( GetFgColor() );
			pPanel->SetupQuads();
		}

		GetClientModeBlackMesaNormal()->OnPlayerDamaged();	// same colour split as taking damage
	}

#ifdef _MSC_VER
	FORCEINLINE
#endif
	void MsgFunc_StartTouchPool( bf_read &msg )
	{
		if ( !IsActive() )
			return;

		StartHealPoolPanel();

		IMaterial *pMaterial = materials->FindMaterial( "effects/xen_healpool_overlay", TEXTURE_GROUP_CLIENT_EFFECTS, false );
		if ( !IsErrorMaterial( pMaterial ) )
		{
			// There is one overlay for the whole game: this replaces that of an env_screenoverlay
			view->SetScreenOverlayMaterial( pMaterial );
		}
	}

	void MsgFunc_EndTouchPool( bf_read &msg )
	{
		if ( IsActive() )
		{
#ifdef _MSC_VER
			CHealPoolPanel *pPanel = static_cast< CHealPoolPanel * >( FindChildByName( "World" ) );
#else
			CHudHealPool *pThis = this;
			vgui::Panel *pBase = pThis;
			CHealPoolPanel *pPanel = static_cast< CHealPoolPanel * >( pBase->FindChildByName( "World" ) );
#endif
			if ( pPanel )
			{
				pPanel->m_bEnding = true;
			}
			view->SetScreenOverlayMaterial( NULL );		// also ends any other overlay
		}
	}
};

DECLARE_HUDELEMENT( CHudHealPool );
DECLARE_HUD_MESSAGE( CHudHealPool, StartTouchPool );
DECLARE_HUD_MESSAGE( CHudHealPool, EndTouchPool );
