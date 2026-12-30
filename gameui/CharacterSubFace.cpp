//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa: character dialog page for the face flex sliders
//
//=============================================================================//

#include "CharacterSubFace.h"
#include "CharacterDialog.h"
#include "CharacterPreview.h"

#include <vgui_controls/Label.h>
#include <vgui_controls/Slider.h>
#include <vgui_controls/PanelListPanel.h>
#include "studio.h"
#include "tier1/convar.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CCharacterSubFace::UpdateFromCharacter()
{
	InvalidateLayout( true, true );
}

void CCharacterSubFace::OnPageShow()
{
	CCharacterDialog *pDialog = GetCharacterDialog();
	if ( pDialog )
	{
		pDialog->GetModelPreview()->LookAtFace( true );
	}
}

void CCharacterSubFace::OnApplyChanges()
{
	CCharacter character = GetActiveCharacter();

	ConVarRef cl_charactername( "cl_charactername", true );
	cl_charactername.SetValue( character.GetName() );

	CCharacterDialog *pDialog = GetCharacterDialog();
	if ( pDialog )
	{
		pDialog->SaveCharacters();
	}
}

void CCharacterSubFace::OnSliderMoved( KeyValues *data )
{
	Panel *pPanel = (Panel *)data->GetPtr( "panel" );
	Slider *pSlider = dynamic_cast< Slider * >( pPanel );
	CCharacterDialog *pDialog = GetCharacterDialog();
	if ( !pDialog || !pSlider )
		return;

	int idx = m_Sliders.Find( pSlider->GetName() );
	if ( idx != m_Sliders.InvalidIndex() )
	{
		LocalFlexController_t nIndex = m_Sliders[idx];
		float flValue = pSlider->GetValue() * 0.01f;

		GetModelPreview()->SetFlexControl( nIndex, flValue );
		GetActiveCharacter().SetFlexControl( nIndex, flValue );
	}

	PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CCharacterSubFace::CCharacterSubFace( Panel *parent ) : BaseClass( parent )
{
	m_Sliders.SetLessFunc( UtlStringLessFunc );

	LoadControlSettings( "Resource/CharacterSubFace.res" );
}

//-----------------------------------------------------------------------------
// Purpose: Flex controllers the face page edits
//-----------------------------------------------------------------------------
int GetFaceFlexIndex( const char *pszName )
{
	static CUtlMap< const char *, int > s_FlexNames;
	static bool s_bInitialized = false;

	if ( !s_bInitialized )
	{
		SetDefLessFunc( s_FlexNames );

		s_FlexNames.Insert( "brow_h", 0 );
		s_FlexNames.Insert( "cheek_depth", 1 );
		s_FlexNames.Insert( "cheek_fat_max", 2 );
		s_FlexNames.Insert( "cheek_fat_min", 3 );
		s_FlexNames.Insert( "chin_butt", 4 );
		s_FlexNames.Insert( "chin_width", 5 );
		s_FlexNames.Insert( "chin_height", 6 );
		s_FlexNames.Insert( "face_d_min", 7 );
		s_FlexNames.Insert( "face_d_max", 8 );
		s_FlexNames.Insert( "head_height", 9 );
		s_FlexNames.Insert( "head_w_min", 10 );
		s_FlexNames.Insert( "head_w_max", 11 );
		s_FlexNames.Insert( "neck_size", 12 );
		s_FlexNames.Insert( "ears_angle", 13 );
		s_FlexNames.Insert( "ears_height", 14 );
		s_FlexNames.Insert( "eyes_ang_min", 15 );
		s_FlexNames.Insert( "eyes_ang_max", 16 );
		s_FlexNames.Insert( "eyes_height", 17 );
		s_FlexNames.Insert( "jaw_depth", 18 );
		s_FlexNames.Insert( "lowlip_size", 19 );
		s_FlexNames.Insert( "uplip_size", 20 );
		s_FlexNames.Insert( "mouth_w_min", 21 );
		s_FlexNames.Insert( "mouth_w_max", 22 );
		s_FlexNames.Insert( "mouth_h_min", 23 );
		s_FlexNames.Insert( "mouth_h_max", 24 );
		s_FlexNames.Insert( "mouth_depth", 25 );
		s_FlexNames.Insert( "nose_w_min", 26 );
		s_FlexNames.Insert( "nose_w_max", 27 );
		s_FlexNames.Insert( "nose_h_min", 28 );
		s_FlexNames.Insert( "nose_h_max", 29 );
		s_FlexNames.Insert( "nose_angle", 30 );
		s_FlexNames.Insert( "nose_d_max", 31 );
		s_FlexNames.Insert( "nost_height", 32 );
		s_FlexNames.Insert( "nost_width", 33 );
		s_FlexNames.Insert( "nose_tip", 34 );
		s_FlexNames.Insert( "hairline_puff", 35 );

		s_bInitialized = true;
	}

	unsigned short idx = s_FlexNames.Find( pszName );
	if ( idx != s_FlexNames.InvalidIndex() )
		return s_FlexNames[idx];

	return -1;
}

//-----------------------------------------------------------------------------
// Purpose: Sets one flex on the preview, the character and its slider
//-----------------------------------------------------------------------------
void CCharacterSubFace::SetFlexValue( LocalFlexController_t nIndex, float flValue )
{
	studiohdr_t *pStudioHdr = GetStudioHdr();
	const char *pszName = pStudioHdr->pFlexcontroller( nIndex )->pszName();
	if ( GetFaceFlexIndex( pszName ) == -1 )
		return;

	GetModelPreview()->SetFlexControl( nIndex, flValue );
	GetActiveCharacter().SetFlexControl( nIndex, flValue );

	Slider *pSlider = (Slider *)FindChildByName( pszName, true );
	if ( pSlider )
	{
		pSlider->SetValue( (int)( flValue * 100.0f ), true );
	}
}

void CCharacterSubFace::OnCommand( const char *command )
{
	studiohdr_t *pStudioHdr = GetStudioHdr();

	if ( !V_strcmp( command, "Zero" ) )
	{
		for ( LocalFlexController_t i = (LocalFlexController_t)0; i < pStudioHdr->numflexcontrollers; ++i )
		{
			SetFlexValue( i, 0.0f );
		}

		PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
	}
	else if ( !V_strcmp( command, "One" ) )
	{
		for ( LocalFlexController_t i = (LocalFlexController_t)0; i < pStudioHdr->numflexcontrollers; ++i )
		{
			SetFlexValue( i, 1.0f );
		}

		PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
	}
	else if ( !V_strcmp( command, "Random" ) )
	{
		for ( LocalFlexController_t i = (LocalFlexController_t)0; i < pStudioHdr->numflexcontrollers; ++i )
		{
			Vector vecRandom;
			vecRandom.Random( 0.0f, 1.0f );
			SetFlexValue( i, vecRandom.x );
		}

		PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

void CCharacterSubFace::UpdateSliders()
{
	CCharacter character = GetActiveCharacter();
	studiohdr_t *pStudioHdr = GetStudioHdr();

	for ( LocalFlexController_t i = (LocalFlexController_t)0; i < pStudioHdr->numflexcontrollers; ++i )
	{
		SetFlexValue( i, character.GetFlexControl( i ) );
	}
}

void CCharacterSubFace::CreateSliders()
{
	CCharacterDialog *pDialog = GetCharacterDialog();
	if ( !pDialog )
		return;

	CStudioHdr *pStudioHdr = pDialog->GetStudioHdr();

	int nCount = pStudioHdr->numflexcontrollers();
	for ( LocalFlexController_t i = (LocalFlexController_t)0; i < nCount; ++i )
	{
		const char *pszName = pStudioHdr->pFlexcontroller( i )->pszName();
		if ( GetFaceFlexIndex( pszName ) == -1 )
			continue;

		CUtlString strLabel = CUtlString( "" ) + "#" + pszName;

		Label *pLabel = new Label( m_pFlexList, "", strLabel.Get() );
		Slider *pSlider = new Slider( m_pFlexList, pszName );
		pSlider->SetRange( 0, 100 );
		pSlider->AddActionSignalTarget( this );
		pSlider->SetEnabled( true );
		m_pFlexList->AddItem( pLabel, pSlider );

		m_Sliders.Insert( pszName, i );
	}
}

void CCharacterSubFace::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "Resource/CharacterSubFace.res" );

	m_pFlexList = dynamic_cast< PanelListPanel * >( FindChildByName( "PanelListPanel" ) );
	m_pFlexList->SetFirstColumnWidth( 117 );

	m_Sliders.Purge();

	CreateSliders();
	UpdateSliders();
}
