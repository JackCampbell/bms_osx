//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: damage direction indicator: one red pulsing arrow per attacker (or "World"), rotated
//			towards where the damage came from, fading out after each hit. Colour, size and timing are fixed
//			here: CHudDamageDirection in scripts/hudlayout.res cannot change them.
//
//=============================================================================//

#include "cbase.h"
#include "hud.h"
#include "hudelement.h"
#include "hud_macros.h"
#include "iclientmode.h"
#include "clientmode_bmsnormal.h"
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

static void __MsgFunc_CHudDamageDirection_TakeDamage( bf_read &msg );

struct DamageQuad_t
{
	Vector verts[4];
};

class CHudDamageDirection : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudDamageDirection, Panel );
public:
	class CDamagePanel : public vgui::Panel
	{
		DECLARE_CLASS_SIMPLE( CDamagePanel, Panel );
	public:
		CDamagePanel( vgui::Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName )
		{
			SetPaintBackgroundEnabled( false );
			m_Material.Init( "vgui/white_additive", TEXTURE_GROUP_VGUI, true );
			SetDefLessFunc( m_Quads );
		}

		virtual void Paint();

		// Sizes are fractions of the screen: 5% high, 20% wide at the inner and 10% at the outer edge
		// The arrow at the bottom of the panel, rotated about the panel's centre.
		void SetDirection( const float &flAngle, const int &index )
		{
			Vector2D vecCenter( GetWide() * 0.5f, GetTall() * 0.5f );
			float s, c;
			SinCos( flAngle, &s, &c );
			float flHalfHeight = GetTall() * 0.025f;
			float flOuterHalfWidth = GetWide() * 0.1f;
			float flInnerHalfWidth = GetWide() * 0.05f;
			float flX = GetWide() * 0.5f;
			float flY = GetTall() - ( flHalfHeight + flHalfHeight );

			DamageQuad_t quad;
			quad.verts[3] = Vector( ( ( flX - flOuterHalfWidth - vecCenter.x ) * c - ( flY - flHalfHeight - vecCenter.y ) * s ) + vecCenter.x,
				( ( flX - flOuterHalfWidth - vecCenter.x ) * s + ( flY - flHalfHeight - vecCenter.y ) * c ) + vecCenter.y, 0.0f );
			quad.verts[2] = Vector( ( ( flX - flInnerHalfWidth - vecCenter.x ) * c - ( flY + flHalfHeight - vecCenter.y ) * s ) + vecCenter.x,
				( ( flX - flInnerHalfWidth - vecCenter.x ) * s + ( flY + flHalfHeight - vecCenter.y ) * c ) + vecCenter.y, 0.0f );
			quad.verts[1] = Vector( ( ( flX + flInnerHalfWidth - vecCenter.x ) * c - ( flY + flHalfHeight - vecCenter.y ) * s ) + vecCenter.x,
				( ( flX + flInnerHalfWidth - vecCenter.x ) * s + ( flY + flHalfHeight - vecCenter.y ) * c ) + vecCenter.y, 0.0f );
			quad.verts[0] = Vector( ( ( flX + flOuterHalfWidth - vecCenter.x ) * c - ( flY - flHalfHeight - vecCenter.y ) * s ) + vecCenter.x,
				( ( flX + flOuterHalfWidth - vecCenter.x ) * s + ( flY - flHalfHeight - vecCenter.y ) * c ) + vecCenter.y, 0.0f );
			m_Quads.InsertOrReplace( index, quad );
			Flash();
		}

		void SetDirection( const Vector &vecOrigin, const int &index )
		{
			Vector vecDir;
			VectorSubtract( vecOrigin, MainViewOrigin(), vecDir );
			VectorNormalizeFast( vecDir );
			float flAngle = atan2( DotProduct( MainViewRight(), vecDir ), DotProduct( vecDir, MainViewForward() ) ) + M_PI;
			SetDirection( flAngle, index );
		}

		void Flash()
		{
			for ( int i = 0; i < ipanel()->GetChildCount( GetVParent() ); i++ )
			{
				VPANEL child = ipanel()->GetChild( GetVParent(), i );
				vgui::Panel *pChild = ipanel()->GetPanel( child, GetControlsModuleName() );
				if ( !stricmp( pChild->GetName(), GetName() ) )
				{
					pChild->SetAlpha( 255 );
					// Stays 0.75 seconds, then fades out in 0.5
					GetClientModeBlackMesaNormal()->GetViewportAnimationController()->RunAnimationCommand( pChild, "alpha", 0.0f, 0.75f, 0.5f, AnimationController::INTERPOLATOR_LINEAR );
				}
			}
		}

	private:
		CUtlMap< int, DamageQuad_t, unsigned short > m_Quads;
		CMaterialReference m_Material;
	};

	CHudDamageDirection( const char *pElementName ) : CHudElement( pElementName ), BaseClass( GetClientModeBlackMesaNormal()->GetViewport(), pElementName )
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

#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void AddDamageDirection( const Vector &vecOrigin, const short &index )
	{
		// index is the inflictor, so a grenade's arrow points at the grenade and not at the thrower. Damage from the
		// world and from brush entities lights up all four sides.
		C_BaseEntity *pEntity = cl_entitylist->GetBaseEntityFromHandle( ClientEntityList().EntIndexToHandle( index ) );

		const char *pszName;
		bool bWorld;
		if ( pEntity && !pEntity->IsBSPModel() && !pEntity->IsBrushModel() )
		{
			bWorld = false;
			pszName = VarArgs( "%i", index );
		}
		else
		{
			bWorld = true;
			pszName = "World";
		}

		CDamagePanel *pPanel = static_cast< CDamagePanel * >( FindChildByName( pszName ) );
		if ( pPanel )
		{
			if ( bWorld )
			{
				pPanel->Flash();
			}
			else
			{
				pPanel->SetDirection( vecOrigin, index );
			}
		}
		else
		{
			pPanel = new CDamagePanel( this, pszName );
			pPanel->SetSize( GetWide(), GetTall() );
			pPanel->SetFgColor( GetFgColor() );
			if ( bWorld )
			{
				pPanel->SetDirection( 0.0f, 0 );
				pPanel->SetDirection( M_PI_F * 0.5f, -1 );
				pPanel->SetDirection( M_PI_F, -2 );
				pPanel->SetDirection( M_PI_F * 1.5f, -3 );
			}
			else
			{
				pPanel->SetDirection( vecOrigin, index );
			}
		}

		// Starts the colour split effect on the whole screen (mat_chromatic_damage_enable)
		GetClientModeBlackMesaNormal()->OnPlayerDamaged();
	}

#ifdef _MSC_VER
	FORCEINLINE
#endif
	void MsgFunc_TakeDamage( bf_read &msg )
	{
		if ( IsActive() )
		{
			msg.ReadLong();
			short index = msg.ReadWord();
			Vector vecOrigin;
			msg.ReadBitVec3Coord( vecOrigin );

			AddDamageDirection( vecOrigin, index );
		}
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

	// Three pulses a second, between half and full strength
	int nAlpha = GetAlpha() * 0.5f * ( fabs( sinf( gpGlobals->curtime * M_PI * 3.0 ) ) + 1.0f );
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
