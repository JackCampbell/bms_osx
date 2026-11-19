//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "OptionsSubDifficulty.h"
#include "tier1/convar.h"
#include "EngineInterface.h"
#include "tier1/KeyValues.h"

#include "vgui_controls/RadioButton.h"

using namespace vgui;


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
COptionsSubDifficulty::COptionsSubDifficulty(vgui::Panel *parent, const char *name) : BaseClass(parent, name)
{
	m_pEasyRadio = new RadioButton(this, "Skill1Radio", "#GameUI_SkillEasy");
	m_pNormalRadio = new RadioButton(this, "Skill2Radio", "#GameUI_SkillNormal");
	m_pHardRadio = new RadioButton(this, "Skill3Radio", "#GameUI_SkillHard");

	m_pPuzzle1Radio = new RadioButton(this, "Puzzle1Radio", "");
	m_pPuzzle2Radio = new RadioButton(this, "Puzzle2Radio", "");
	m_pPuzzle3Radio = new RadioButton(this, "Puzzle3Radio", "");

	LoadControlSettings("Resource/OptionsSubDifficulty.res");

	m_pEasyRadio->SetTabPosition(1);
	m_pNormalRadio->SetTabPosition(1);
	m_pHardRadio->SetTabPosition(1);
	m_pEasyRadio->SetSubTabPosition(1);
	m_pNormalRadio->SetSubTabPosition(2);
	m_pHardRadio->SetSubTabPosition(3);

	m_pPuzzle1Radio->SetTabPosition(2);
	m_pPuzzle2Radio->SetTabPosition(2);
	m_pPuzzle3Radio->SetTabPosition(2);
	m_pPuzzle1Radio->SetSubTabPosition(1);
	m_pPuzzle2Radio->SetSubTabPosition(2);
	m_pPuzzle3Radio->SetSubTabPosition(3);
}

//-----------------------------------------------------------------------------
// Purpose: resets controls
//-----------------------------------------------------------------------------
void COptionsSubDifficulty::OnResetData()
{
	ConVarRef var( "skill" );

	if (var.GetInt() == 1)
	{
		m_pEasyRadio->SetSelected(true);
	}
	else if (var.GetInt() == 3)
	{
		m_pHardRadio->SetSelected(true);
	}
	else
	{
		m_pNormalRadio->SetSelected(true);
	}

	ConVarRef puzzle( "skill_puzzle" );

	if (puzzle.GetInt() == 1)
	{
		m_pPuzzle1Radio->SetSelected(true);
	}
	else if (puzzle.GetInt() == 2)
	{
		m_pPuzzle2Radio->SetSelected(true);
	}
	else if (puzzle.GetInt() == 3)
	{
		m_pPuzzle3Radio->SetSelected(true);
	}
}

//-----------------------------------------------------------------------------
// Purpose: sets data based on control settings
//-----------------------------------------------------------------------------
void COptionsSubDifficulty::OnApplyChanges()
{
	ConVarRef var( "skill" );

	if ( m_pEasyRadio->IsSelected() )
	{
		var.SetValue( 1 );
	}
	else if ( m_pHardRadio->IsSelected() )
	{
		var.SetValue( 3 );
	}
	else
	{
		var.SetValue( 2 );
	}

	ConVarRef puzzle( "skill_puzzle" );

	if ( m_pPuzzle1Radio->IsSelected() )
	{
		puzzle.SetValue( 1 );
	}
	else if ( m_pPuzzle2Radio->IsSelected() )
	{
		puzzle.SetValue( 2 );
	}
	else if ( m_pPuzzle3Radio->IsSelected() )
	{
		puzzle.SetValue( 3 );
	}
}


//-----------------------------------------------------------------------------
// Purpose: enables apply button on radio buttons being pressed
//-----------------------------------------------------------------------------
void COptionsSubDifficulty::OnRadioButtonChecked()
{
	PostActionSignal(new KeyValues("ApplyButtonEnable"));
}
