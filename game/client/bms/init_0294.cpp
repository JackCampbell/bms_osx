//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: damage direction indicator: one red pulsing arrow per attacker (or "World"), rotated
//			towards where the damage came from, fading out after each hit.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "clientmode_shared.h"
#include "view.h"
#include "utlmap.h"
#include "materialsystem/imesh.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "vgui/IPanel.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Panel.h"
#include "vgui_controls/AnimationController.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

// ClientModeBlackMesaNormal (TU 200, bms-ccl-hud): only the damage reaction this file calls.
class ClientModeBlackMesaNormal : public ClientModeShared
{
public:
	void OnLocalPlayerDamaged();
};

static void __MsgFunc_CHudDamageDirection_TakeDamage( bf_read &msg );

struct DamageQuad_t
{
	Vector verts[4];
};

class CHudDamageDirection : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudDamageDirection, vgui::Panel );
public:
	class CDamagePanel : public vgui::Panel
	{
		DECLARE_CLASS_SIMPLE( CDamagePanel, vgui::Panel );
	public:
		CDamagePanel( vgui::Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName )
		{
			SetPaintBackgroundEnabled( false );
			m_Material.Init( "vgui/white_additive", TEXTURE_GROUP_VGUI, true );
			SetDefLessFunc( m_Quads );
		}

		virtual void Paint();

		// The arrow at the bottom of the panel, rotated about the panel's centre.
		void SetDirection( int index, float flAngle )
		{
			float flCenterY = GetTall() * 0.5f;
			float flCenterX = GetWide() * 0.5f;
			float s, c;
			SinCos( flAngle, &s, &c );
			float flHalfHeight = GetTall() * 0.025f;
			float flOuterHalfWidth = GetWide() * 0.1f;
			float flInnerHalfWidth = GetWide() * 0.05f;
			float flX = GetWide() * 0.5f;
			float flY = GetTall() - ( flHalfHeight + flHalfHeight );

			DamageQuad_t quad;
			quad.verts[3] = Rotate( flX - flOuterHalfWidth, flY - flHalfHeight, flCenterX, flCenterY, c, s );
			quad.verts[2] = Rotate( flX - flInnerHalfWidth, flY + flHalfHeight, flCenterX, flCenterY, c, s );
			quad.verts[1] = Rotate( flX + flInnerHalfWidth, flY + flHalfHeight, flCenterX, flCenterY, c, s );
			quad.verts[0] = Rotate( flX + flOuterHalfWidth, flY - flHalfHeight, flCenterX, flCenterY, c, s );
			m_Quads.InsertOrReplace( index, quad );
		}

	private:
		static Vector Rotate( float x, float y, float flCenterX, float flCenterY, float c, float s )
		{
			return Vector( flCenterX + ( x - flCenterX ) * c - ( y - flCenterY ) * s, flCenterY + ( x - flCenterX ) * s + ( y - flCenterY ) * c, 0.0f );
		}

		CUtlMap< int, DamageQuad_t, unsigned short > m_Quads;
		CMaterialReference m_Material;
	};

	CHudDamageDirection( const char *pElementName ) : CHudElement( pElementName ), BaseClass( GetClientModeNormal()->GetViewport(), "CHudDamageDirection" )
	{
		HOOK_HUD_MESSAGE( CHudDamageDirection, TakeDamage );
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
			if ( dynamic_cast< CDamagePanel * >( GetChild( i ) ) )
				GetChild( i )->MarkForDeletion();
		}
	}

	void MsgFunc_TakeDamage( bf_read &msg )
	{
		if ( !IsActive() )
			return;

		msg.ReadLong();
		short index = msg.ReadWord();
		Vector vecOrigin;
		msg.ReadBitVec3Coord( vecOrigin );

		C_BaseEntity *pEntity = cl_entitylist->GetBaseEntityFromHandle( cl_entitylist->EntIndexToHandle( index ) );

		bool bWorld;
		const char *pszName;
		if ( !pEntity || pEntity->IsBSPModel() || pEntity->IsBrushModel() )
		{
			pszName = "World";
			bWorld = true;
		}
		else
		{
			pszName = VarArgs( "%i", index );
			bWorld = false;
		}

		CDamagePanel *pPanel = static_cast< CDamagePanel * >( FindChildByName( pszName ) );
		if ( pPanel )
		{
			if ( !bWorld )
			{
				pPanel->SetDirection( index, GetDamageAngle( vecOrigin ) );
				Flash( pPanel );
			}
			else
			{
				Flash( pPanel );
			}
		}
		else
		{
			pPanel = new CDamagePanel( this, pszName );
			pPanel->SetSize( GetWide(), GetTall() );
			pPanel->SetFgColor( GetFgColor() );
			if ( !bWorld )
			{
				pPanel->SetDirection( index, GetDamageAngle( vecOrigin ) );
				Flash( pPanel );
			}
			else
			{
				pPanel->SetDirection( 0, 0.0f );
				Flash( pPanel );
				pPanel->SetDirection( -1, M_PI_F * 0.5f );
				Flash( pPanel );
				pPanel->SetDirection( -2, M_PI_F );
				Flash( pPanel );
				pPanel->SetDirection( -3, M_PI_F * 1.5f );
				Flash( pPanel );
			}
		}

		static_cast< ClientModeBlackMesaNormal * >( GetClientModeNormal() )->OnLocalPlayerDamaged();
	}

private:
	// Restarts the fade of every sibling panel with the damage panel's name.
	static void Flash( vgui::Panel *pPanel )
	{
		for ( int i = 0; i < ipanel()->GetChildCount( pPanel->GetVParent() ); i++ )
		{
			VPANEL child = ipanel()->GetChild( pPanel->GetVParent(), i );
			vgui::Panel *pChild = ipanel()->GetPanel( child, GetControlsModuleName() );
			if ( !stricmp( pChild->GetName(), pPanel->GetName() ) )
			{
				pChild->SetAlpha( 255 );
				GetClientModeNormal()->GetViewportAnimationController()->RunAnimationCommand( pChild, "alpha", 0.0f, 0.75f, 0.5f, AnimationController::INTERPOLATOR_LINEAR );
			}
		}
	}

	static double GetDamageAngle( const Vector &vecOrigin )
	{
		Vector vecDir = vecOrigin - MainViewOrigin();
		VectorNormalizeFast( vecDir );
		float flForward = DotProduct( vecDir, MainViewForward() );
		float flRight = DotProduct( vecDir, MainViewRight() );
		return atan2( flRight, flForward ) + M_PI;
	}
};

DECLARE_HUDELEMENT( CHudDamageDirection );
DECLARE_HUD_MESSAGE( CHudDamageDirection, TakeDamage );

void CHudDamageDirection::CDamagePanel::Paint()
{
	if ( GetAlpha() == 0 || !m_Material )
	{
		MarkForDeletion();
		return;
	}

	CMatRenderContextPtr pRenderContext( materials );
	IMesh *pMesh = pRenderContext->GetDynamicMesh( true, NULL, NULL, m_Material );

	BaseClass::Paint();

	int nAlpha = GetAlpha() * 0.5f * ( fabs( sinf( gpGlobals->curtime * ( M_PI * 3.0 ) ) ) + 1.0f );
	for ( unsigned int i = 0; i < m_Quads.Count(); i++ )
	{
		CMeshBuilder meshBuilder;
		meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

		meshBuilder.Color4ub( 255, 0, 0, nAlpha );
		meshBuilder.TexCoord2f( 0, 0.0f, 0.0f );
		meshBuilder.Position3fv( m_Quads[i].verts[0].Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color4ub( 255, 0, 0, 0 );
		meshBuilder.TexCoord2f( 0, 1.0f, 0.0f );
		meshBuilder.Position3fv( m_Quads[i].verts[1].Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color4ub( 255, 0, 0, 0 );
		meshBuilder.TexCoord2f( 0, 1.0f, 1.0f );
		meshBuilder.Position3fv( m_Quads[i].verts[2].Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.Color4ub( 255, 0, 0, nAlpha );
		meshBuilder.TexCoord2f( 0, 0.0f, 1.0f );
		meshBuilder.Position3fv( m_Quads[i].verts[3].Base() );
		meshBuilder.AdvanceVertex();

		meshBuilder.End();
		pMesh->Draw();
	}
}
