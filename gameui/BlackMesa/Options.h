//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's options pages for the BaseModUI-style menus
//
//=============================================================================//

#ifndef OPTIONS_H
#define OPTIONS_H
#ifdef _WIN32
#pragma once
#endif

#include "BlackMesaBaseFrame.h"
#include "BlackMesaBasePanel.h"
#include "GenericPanelList.h"
#include "DropDownMenu.h"
#include "FlyoutMenu.h"
#include "HybridButton.h"
#include "EngineInterface.h"
#include "IGameUIFuncs.h"
#include "cvarslider.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/materialsystem_config.h"
#include "modes.h"

#include "vgui/IInput.h"
#include "vgui/IPanel.h"
#include "vgui/ISurface.h"
#include "vgui/IScheme.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/TextEntry.h"
#include "inputsystem/iinputsystem.h"
#include "tier1/convar.h"
#include "tier1/KeyValues.h"
#include "tier1/utlbuffer.h"
#include "tier1/utlsymbol.h"
#include "tier2/tier2.h"
#include "filesystem.h"
#include "fmtstr.h"

const char *UTIL_Parse( const char *data, char *token, int sizeofToken );
int GetScreenAspectMode( int width, int height );

class Options;

//=============================================================================
class COptions_Item : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( COptions_Item, vgui::EditablePanel );

public:
	COptions_Item( Options *pParent, const char *pName );

	virtual void OnCursorEntered() {}

	virtual void OnKeyCodePressed( vgui::KeyCode code )
	{
		GetParent()->OnKeyCodePressed( code );
	}

	virtual void PaintBackground()
	{
		int x, y, wide, tall;
		GetBounds( x, y, wide, tall );

		if ( HasFocus() )
		{
			vgui::surface()->DrawSetColor( m_BgColor );
		}
		else
		{
			vgui::surface()->DrawSetColor( 0, 0, 0, 0 );
		}
		vgui::surface()->DrawFilledRect( 0, 0, wide, tall );
	}

	virtual void NavigateTo()
	{
		m_pList->SelectPanelItemByPanel( this );
		RequestFocus();
		BaseClass::NavigateTo();
	}

	virtual void NavigateFrom()
	{
		BaseClass::NavigateFrom();
	}

	virtual void ApplySettings( KeyValues *inResourceData )
	{
		BaseClass::ApplySettings( inResourceData );

		vgui::IScheme *pScheme = vgui::scheme()->GetIScheme( GetScheme() );
		if ( pScheme )
		{
			m_BgColor = GetSchemeColor( "FrameInnerColor", Color( 0, 0, 0, 0 ), pScheme );
		}
	}

	virtual void OnCommand( const char *command )
	{
		FlyoutMenu *pFlyout = dynamic_cast< FlyoutMenu * >( FindChildByName( command ) );
		if ( pFlyout )
		{
			for ( int i = 0; i < GetChildCount(); i++ )
			{
				HybridButton *pButton = dynamic_cast< HybridButton * >( GetChild( i ) );
				if ( pButton && pButton->GetCommand() && !V_strcmp( pButton->GetCommand()->GetString( "command", "" ), command ) )
				{
					pButton->NavigateFrom();
					pFlyout->OpenMenu( pButton );
					return;
				}
			}

			BaseClass::OnCommand( command );
		}
		else
		{
			BaseClass::OnCommand( command );
			FlyoutMenu::CloseActiveMenu();
		}
	}

	virtual void OnMousePressed( vgui::MouseCode code )
	{
		if ( code == MOUSE_LEFT )
		{
			if ( GetParent() )
			{
				GetParent()->NavigateToChild( this );
			}
			else
			{
				NavigateTo();
			}
		}
		else
		{
			BaseClass::OnMousePressed( code );
		}
	}

protected:
	GenericPanelList *m_pList;
	Color m_BgColor;
};

//=============================================================================
class COptionsCvarSlider_Item : public COptions_Item
{
	DECLARE_CLASS_SIMPLE( COptionsCvarSlider_Item, COptions_Item );

public:
	COptionsCvarSlider_Item( Options *pParent, const char *pName, const char *pLabel, const char *pCvarName, float flMin, float flMax );

	~COptionsCvarSlider_Item()
	{
		Revert();
	}

	virtual void ApplyChanges()
	{
		m_flInitialValue = m_pSlider->GetSliderValue();
		m_pSlider->ApplyChanges();
		UpdateEntry();
	}

	virtual void SetDefault()
	{
		ConVarRef cvar( m_pSlider->GetCVarName(), true );
		m_pSlider->SetSliderValue( atof( cvar.GetDefault() ) );
		UpdateEntry();
	}

	virtual void Revert()
	{
		m_pSlider->SetSliderValue( m_flInitialValue );
		ApplyChanges();
	}

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );

		LoadControlSettings( "resource/gameui/options_cvarslider_item.res" );
		UpdateEntry();
	}

	MESSAGE_FUNC_PTR( OnSliderMoved, "SliderMoved", panel )
	{
		if ( panel == m_pSlider )
		{
			UpdateEntry();
		}
	}

	MESSAGE_FUNC_PTR( OnControlModified, "ControlModified", panel )
	{
		if ( panel == m_pSlider && m_pSlider->HasBeenModified() )
		{
			UpdateEntry();
		}
	}

	MESSAGE_FUNC_PTR( OnTextChanged, "TextChanged", panel )
	{
		if ( panel == m_pEntry )
		{
			char buf[64];
			m_pEntry->GetText( buf, sizeof( buf ) );

			float flValue = atof( buf );
			if ( flValue >= 1.0f )
			{
				m_pSlider->SetSliderValue( flValue );
				PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
			}
		}
	}

private:
	void UpdateEntry()
	{
		char buf[64];
		V_snprintf( buf, sizeof( buf ), " %.1f", m_pSlider->GetSliderValue() );
		m_pEntry->SetText( buf );
	}

	CCvarSlider *m_pSlider;
	vgui::Label *m_pLabel;
	vgui::TextEntry *m_pEntry;
	float m_flInitialValue;
};

//=============================================================================
class COptionsKeyBinding_Item : public COptions_Item
{
	DECLARE_CLASS_SIMPLE( COptionsKeyBinding_Item, COptions_Item );

public:
	COptionsKeyBinding_Item( Options *pParent, const char *pName, const char *pBinding, const char *pDescription );

	~COptionsKeyBinding_Item()
	{
		delete m_pDescriptionLabel;
		delete m_pKeyLabel;
	}

	virtual void ApplyChanges()
	{
		char buf[256];
		V_snprintf( buf, sizeof( buf ), "bind \"%s\" \"%s\"", m_KeyName.Get(), m_Binding.Get() );
		engine->ClientCmd_Unrestricted( buf );
	}

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );

		LoadControlSettings( "resource/gameui/options_keybind_item.res" );

		if ( m_bCapturing )
		{
			EndCapture();
		}
	}

	virtual void OnKeyCodeTyped( vgui::KeyCode code )
	{
		if ( code == KEY_ENTER )
		{
			if ( !m_bCapturing )
			{
				BeginCapture();
			}
		}
		else
		{
			BaseClass::OnKeyCodeTyped( code );
		}
	}

	virtual void OnMouseDoublePressed( vgui::MouseCode code )
	{
		if ( !m_bCapturing )
		{
			BeginCapture();
		}

		BaseClass::OnKeyCodeTyped( code );
	}

	virtual void OnThink()
	{
		BaseClass::OnThink();

		if ( m_bCapturing )
		{
			ButtonCode_t code = BUTTON_CODE_INVALID;
			if ( engine->CheckDoneKeyTrapping( code ) )
			{
				Finish( code );
			}
		}
	}

	void Finish( ButtonCode_t code )
	{
		vgui::surface()->PlaySound( "UI/buttonclick.wav" );

		if ( m_bCapturing )
		{
			EndCapture();
		}

		SetKeyName( g_pInputSystem->ButtonCodeToString( code ) );
	}

	const char *GetBinding() { return m_Binding.Get(); }
	const char *GetKeyName() { return m_KeyName.Get(); }

	void SetKeyName( const char *pKeyName )
	{
		if ( !pKeyName )
		{
			pKeyName = "";
		}
		m_KeyName.Set( pKeyName );
		m_pKeyLabel->SetText( pKeyName );
	}

	void ClearKeyName()
	{
		m_KeyName.Set( "" );
		m_pKeyLabel->SetText( "" );
	}

private:
	void BeginCapture()
	{
		m_bCapturing = true;
		vgui::surface()->PlaySound( "UI/buttonclickrelease.wav" );
		RequestFocus();
		vgui::input()->SetMouseFocus( GetVPanel() );
		vgui::input()->SetMouseCapture( GetVPanel() );
		engine->StartKeyTrapMode();
	}

	void EndCapture()
	{
		m_bCapturing = false;
		vgui::input()->SetMouseFocus( NULL );
		RequestFocus();
		vgui::input()->SetMouseCapture( GetVPanel() );
	}

	vgui::Label *m_pDescriptionLabel;
	vgui::Label *m_pKeyLabel;
	CUtlString m_Binding;
	CUtlString m_KeyName;
	bool m_bCapturing;
};

//=============================================================================
class COptionsDropDown_Item : public COptions_Item, public FlyoutMenuListener
{
	DECLARE_CLASS_SIMPLE( COptionsDropDown_Item, COptions_Item );

public:
	COptionsDropDown_Item( Options *pParent, const char *pName, const char *pLabel, const char *pCvar1, const char *pCvar2, const char *pCvar3 );

	~COptionsDropDown_Item()
	{
		Revert();
	}

	virtual void ApplyChanges()
	{
		m_nInitial = m_nCurrent;
		if ( !m_Items.IsValidIndex( m_nInitial ) )
			return;

		if ( !m_Cvar1.IsValid() )
			return;

		KeyValues *pCommand = m_Items[m_nInitial]->GetCommand();
		if ( !pCommand )
			return;

		const char *pszCommand = pCommand->GetString( "command", NULL );
		if ( !pszCommand )
			return;

		int nValue1, nValue2, nValue3;
		int nValues = sscanf( pszCommand, "cvar_%i %i", &nValue1, &nValue2, &nValue3 );
		if ( nValues >= 3 )
		{
			if ( m_Cvar3.IsValid() )
			{
				m_Cvar3.SetValue( nValue3 );
			}
		}
		if ( nValues >= 2 )
		{
			if ( m_Cvar2.IsValid() )
			{
				m_Cvar2.SetValue( nValue2 );
			}
		}
		if ( nValues >= 1 )
		{
			m_Cvar1.SetValue( nValue1 );
		}
	}

	virtual void Revert()
	{
		SetCurrentItem( m_nInitial );
	}

	virtual void SetDefault( KeyValues *pDefaults = NULL )
	{
		int nDefault1 = 0;
		int nDefault2 = 0;
		int nDefault3 = 0;

		if ( m_Cvar1.IsValid() )
		{
			nDefault1 = pDefaults ? pDefaults->GetInt( CFmtStr( "ConVar.%s", m_Cvar1.GetName() ), atoi( m_Cvar1.GetDefault() ) ) : atoi( m_Cvar1.GetDefault() );
		}
		if ( m_Cvar2.IsValid() )
		{
			nDefault2 = pDefaults ? pDefaults->GetInt( CFmtStr( "ConVar.%s", m_Cvar2.GetName() ), atoi( m_Cvar2.GetDefault() ) ) : atoi( m_Cvar2.GetDefault() );
		}
		if ( m_Cvar3.IsValid() )
		{
			nDefault3 = pDefaults ? pDefaults->GetInt( CFmtStr( "ConVar.%s", m_Cvar3.GetName() ), atoi( m_Cvar3.GetDefault() ) ) : atoi( m_Cvar3.GetDefault() );
		}

		if ( m_Cvar1.IsValid() )
		{
			for ( int i = 0; i < m_Items.Count(); i++ )
			{
				KeyValues *pCommand = m_Items[i]->GetCommand();
				if ( !pCommand )
					continue;

				const char *pszCommand = pCommand->GetString( "command", NULL );
				if ( !pszCommand || !*pszCommand )
					continue;

				int nValue1, nValue2, nValue3;
				sscanf( pszCommand, "cvar_%i %i", &nValue1, &nValue2, &nValue3 );
				if ( nDefault1 == m_Cvar1.GetInt() &&
					( !m_Cvar2.IsValid() || nDefault2 == m_Cvar2.GetInt() ) &&
					( !m_Cvar3.IsValid() || nDefault3 == m_Cvar3.GetInt() ) )
				{
					m_nInitial = m_Items.Count() - 1;
					SetCurrentItem( m_nInitial );
					return;
				}
			}
		}

		SetCurrentItem( 0 );
	}

	virtual void OnNotifyChildFocus( vgui::Panel *child ) {}

	virtual void OnFlyoutMenuOpened( vgui::Panel *flyFrom )
	{
		vgui::Panel *pBasePanel = CBlackMesaBasePanel::GetSingletonPtr();

		int x0, y0, x1, y1;
		vgui::VPANEL vpDropDown = m_pDropDown->GetVPanel();
		vgui::ipanel()->GetClipRect( vpDropDown, x0, y0, x1, y1 );
		int wide = x1 - x0;
		int tall = y1 - y0;

		m_pFlyout->SetParent( pBasePanel );
		pBasePanel->ScreenToLocal( x0, y0 );

		int nSpacing = tall / 6;
		m_pFlyout->SetBounds( x0, y0 + tall, wide, tall * m_Items.Count() + ( m_Items.Count() + 1 ) * nSpacing );

		int y = nSpacing;
		for ( int i = 0; i < m_Items.Count(); i++ )
		{
			m_Items[i]->SetBounds( nSpacing, y, wide - nSpacing * 2, tall );
			y += nSpacing + tall;
		}
	}

	virtual void OnFlyoutMenuClose( vgui::Panel *flyTo )
	{
		m_pFlyout->SetParent( this );
	}

	virtual void OnFlyoutMenuCancelled()
	{
		m_pFlyout->SetParent( this );
	}

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme )
	{
		BaseClass::ApplySchemeSettings( pScheme );

		LoadControlSettings( "resource/gameui/options_dropdown_item.res" );
		SetCurrentItem( m_nInitial );
	}

	virtual void OnCommand( const char *command )
	{
		for ( int i = 0; i < m_Items.Count(); i++ )
		{
			KeyValues *pCommand = m_Items[i]->GetCommand();
			if ( pCommand && !stricmp( command, m_Items[i]->GetCommand()->GetString( "command", NULL ) ) )
			{
				SetCurrentItem( i );
				break;
			}
		}

		BaseClass::OnCommand( command );
	}

	void AddItem( const char *pszText, const char *pszCommand )
	{
		vgui::Panel *pTarget = GetParent();
		HybridButton *pButton = new HybridButton( m_pFlyout, pszText, pszText, m_pFlyout, pszCommand );
		pButton->AddActionSignalTarget( pTarget );
		m_Items.AddToTail( pButton );

		KeyValues *pSettings = new KeyValues( "BtnList" );
		pSettings->SetInt( "autoResize", 0 );
		pSettings->SetString( "style", "DropDown" );
		pSettings->SetInt( "ActivationType", 1 );
		pButton->ApplySettings( pSettings );
		pButton->SetAllCaps( true );
		pSettings->deleteThis();

		if ( m_nInitial == -1 )
		{
			m_nInitial = 0;
			SetCurrentItem( 0 );
			return;
		}

		if ( m_Cvar1.IsValid() )
		{
			int nValue1, nValue2, nValue3;
			sscanf( pszCommand, "cvar_%i %i", &nValue1, &nValue2, &nValue3 );
			if ( nValue1 == m_Cvar1.GetInt() &&
				( !m_Cvar2.IsValid() || nValue2 == m_Cvar2.GetInt() ) &&
				( !m_Cvar3.IsValid() || nValue3 == m_Cvar3.GetInt() ) )
			{
				m_nInitial = m_Items.Count() - 1;
				SetCurrentItem( m_Items.Count() - 1 );
			}
		}
	}

	int GetCurrentItem() { return m_nCurrent; }
	int GetItemCount() { return m_Items.Count(); }

	const char *GetCurrentItemCommand()
	{
		if ( m_nCurrent >= 0 && m_nCurrent < m_Items.Count() )
		{
			KeyValues *pCommand = m_Items[m_nCurrent]->GetCommand();
			if ( pCommand )
			{
				return pCommand->GetString( "command", NULL );
			}
		}
		return NULL;
	}

	void RemoveAllItems()
	{
		m_nCurrent = -1;
		m_nInitial = -1;
		for ( int i = 0; i < m_Items.Count(); i++ )
		{
			delete m_Items[i];
			m_Items[i] = NULL;
		}
		m_Items.RemoveAll();
	}

	void SetCurrentItem( int nItem )
	{
		if ( nItem == -1 )
		{
			nItem = 0;
		}

		if ( m_nInitial == -1 )
		{
			m_nInitial = nItem;
		}

		if ( nItem >= 0 && nItem < m_Items.Count() )
		{
			m_nCurrent = nItem;

			char szText[256];
			m_Items[nItem]->GetText( szText, sizeof( szText ) );
			m_pButton->SetText( szText );
			m_pDropDown->SetCurrentSelection( m_pButton->GetName() );
		}
	}

protected:
	DropDownMenu *m_pDropDown;
	FlyoutMenu *m_pFlyout;
	HybridButton *m_pButton;
	vgui::Label *m_pLabel;
	ConVarRef m_Cvar1;
	ConVarRef m_Cvar2;
	ConVarRef m_Cvar3;
	int m_nCurrent;
	int m_nInitial;
	CUtlVector< HybridButton * > m_Items;
};

//=============================================================================
class Options : public CBlackMesaBaseFrame
{
	DECLARE_CLASS_SIMPLE( Options, CBlackMesaBaseFrame );

public:
	Options( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority );
	~Options();

	static Options *Create( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority );

	GenericPanelList *GetOptionsList() { return m_pOptionsList; }

	void RefreshList();

	virtual void OnCommand( const char *command );
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	virtual void ResetOptions() {}
	virtual void ApplyOptions() {}
	virtual void DefaultOptions() {}
	virtual void PopulateOptions() {}

protected:
	GenericPanelList *m_pOptionsList;
};

//=============================================================================
inline COptions_Item::COptions_Item( Options *pParent, const char *pName ) :
	BaseClass( pParent, pName ),
	m_pList( pParent->GetOptionsList() ),
	m_BgColor()
{
	SetPaintBackgroundEnabled( true );
	SetMouseInputEnabled( true );
}

inline COptionsCvarSlider_Item::COptionsCvarSlider_Item( Options *pParent, const char *pName, const char *pLabel, const char *pCvarName, float flMin, float flMax ) :
	BaseClass( pParent, pName )
{
	SetProportional( true );

	m_pSlider = new CCvarSlider( this, "Slider", "", flMin, flMax, pCvarName, false );
	m_pLabel = new vgui::Label( this, "Label", pLabel );
	m_pLabel->DisableMouseInputForThisPanel( true );
	m_pEntry = new vgui::TextEntry( this, "Entry" );

	m_flInitialValue = m_pSlider->GetSliderValue();
}

inline COptionsKeyBinding_Item::COptionsKeyBinding_Item( Options *pParent, const char *pName, const char *pBinding, const char *pDescription ) :
	BaseClass( pParent, pName ),
	m_Binding( pBinding ),
	m_KeyName( "" ),
	m_bCapturing( false )
{
	SetProportional( true );

	m_pDescriptionLabel = new vgui::Label( this, "DescriptionLabel", pDescription );
	m_pDescriptionLabel->DisableMouseInputForThisPanel( true );
	m_pKeyLabel = new vgui::Label( this, "KeyLabel", "" );
	m_pKeyLabel->DisableMouseInputForThisPanel( true );

	SetMouseInputEnabled( true );
	SetKeyBoardInputEnabled( true );
}

inline COptionsDropDown_Item::COptionsDropDown_Item( Options *pParent, const char *pName, const char *pLabel, const char *pCvar1, const char *pCvar2, const char *pCvar3 ) :
	BaseClass( pParent, pName ),
	m_Cvar1( pCvar1 ),
	m_Cvar2( pCvar2 ),
	m_Cvar3( pCvar3 )
{
	SetProportional( true );

	m_pDropDown = new DropDownMenu( this, "DropDown" );
	m_pLabel = new vgui::Label( this, "Label", pLabel );
	m_pLabel->DisableMouseInputForThisPanel( true );
	m_pFlyout = new FlyoutMenu( this, "FlyoutMenu" );
	m_pButton = new HybridButton( m_pDropDown, "BtnDropButton", "----------------" );

	m_nCurrent = -1;
	m_nInitial = -1;

	m_pFlyout->SetListener( this );
}

//=============================================================================
class GameOptions : public Options
{
	DECLARE_CLASS_SIMPLE( GameOptions, Options );

public:
	GameOptions( vgui::Panel *parent, const char *panelName, WINDOW_PRIORITY windowPriority ) :
		BaseClass( parent, panelName, WT_GAMEOPTIONS, windowPriority )
	{
		SetTitle( "#GameUI_Game", false );
		m_pFov = new COptionsCvarSlider_Item( this, "OptionsCvarSlider_Item", "#BMS_fov_desired", "fov_desired", 20.0f, 120.0f );
	}

	~GameOptions()
	{
		delete m_pFov;
	}

	virtual void PopulateOptions()
	{
		m_pOptionsList->AddPanelItem( m_pFov, true );
	}

	virtual void ResetOptions()
	{
		m_pFov->Revert();
	}

	virtual void DefaultOptions()
	{
		m_pFov->SetDefault();
	}

	virtual void ApplyOptions()
	{
		m_pFov->ApplyChanges();
	}

private:
	COptionsCvarSlider_Item *m_pFov;
};

//=============================================================================
class MouseKeyboardOptions : public Options
{
	DECLARE_CLASS_SIMPLE( MouseKeyboardOptions, Options );

public:
	MouseKeyboardOptions( vgui::Panel *parent, const char *panelName, WINDOW_PRIORITY windowPriority ) :
		BaseClass( parent, panelName, WT_MOUSEKEYBOARDOPTIONS, windowPriority )
	{
		SetTitle( "#GameUI_Keyboard", false );

		m_pReverseMouse = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_ReverseMouse", "m_pitch", "", "" );
		m_pReverseMouse->AddItem( "#gameui_disabled", "cvar_0" );
		m_pReverseMouse->AddItem( "#gameui_enabled", "cvar_1" );

		m_pRawInput = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_MouseRaw", "m_rawinput", "", "" );
		m_pRawInput->AddItem( "#gameui_disabled", "cvar_0" );
		m_pRawInput->AddItem( "#gameui_enabled", "cvar_1" );

		m_pMouseFilter = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_MouseFilter", "m_filter", "", "" );
		m_pMouseFilter->AddItem( "#gameui_disabled", "cvar_0" );
		m_pMouseFilter->AddItem( "#gameui_enabled", "cvar_1" );

		m_pSensitivity = new COptionsCvarSlider_Item( this, "OptionsCvarSlider_Item", "#GameUI_MouseSensitivity", "sensitivity", 0.1f, 6.0f );

		m_pAcceleration = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_MouseAcceleration", "m_customaccel", "", "" );
		m_pAcceleration->AddItem( "#gameui_disabled", "cvar_0" );
		m_pAcceleration->AddItem( "#gameui_enabled", "cvar_1" );

		m_pAccelExponent = new COptionsCvarSlider_Item( this, "OptionsCvarSlider_Item", "#GameUI_MouseAcceleration", "m_customaccel_exponent", 1.0f, 1.4f );

		ParseActionDescriptions();
		FillInCurrentBindings();
	}

	~MouseKeyboardOptions()
	{
		delete m_pReverseMouse;
		delete m_pRawInput;
		delete m_pMouseFilter;
		delete m_pSensitivity;
		delete m_pAcceleration;
		delete m_pAccelExponent;

		for ( int i = m_KeyBindings.Count() - 1; i >= 0; i-- )
		{
			delete m_KeyBindings[i];
			m_KeyBindings[i] = NULL;
		}
		m_KeyBindings.RemoveAll();
	}

	virtual void PopulateOptions()
	{
		m_pOptionsList->AddPanelItem( m_pReverseMouse, true );
		m_pOptionsList->AddPanelItem( m_pRawInput, true );
		m_pOptionsList->AddPanelItem( m_pMouseFilter, true );
		m_pOptionsList->AddPanelItem( m_pSensitivity, true );
		m_pOptionsList->AddPanelItem( m_pAcceleration, true );
		m_pOptionsList->AddPanelItem( m_pAccelExponent, true );

		for ( int i = m_KeyBindings.Count() - 1; i >= 0; i-- )
		{
			m_pOptionsList->AddPanelItem( m_KeyBindings[i], true );
		}
	}

	virtual void ResetOptions()
	{
		m_pReverseMouse->Revert();
		m_pRawInput->Revert();
		m_pMouseFilter->Revert();
		m_pSensitivity->Revert();
		m_pAcceleration->Revert();
		m_pAccelExponent->Revert();

		FillInCurrentBindings();
	}

	virtual void ApplyOptions()
	{
		m_pReverseMouse->ApplyChanges();
		m_pRawInput->ApplyChanges();
		m_pMouseFilter->ApplyChanges();
		m_pSensitivity->ApplyChanges();
		m_pAcceleration->ApplyChanges();
		m_pAccelExponent->ApplyChanges();

		// unbind everything that the user unbound
		for ( int i = 0; i < m_KeysToUnbind.Count(); i++ )
		{
			char buff[256];
			V_snprintf( buff, sizeof( buff ), "unbind \"%s\"\n", m_KeysToUnbind[i].String() );
			engine->ClientCmd_Unrestricted( buff );
		}
		m_KeysToUnbind.RemoveAll();

		for ( int i = m_KeyBindings.Count() - 1; i >= 0; i-- )
		{
			m_KeyBindings[i]->ApplyChanges();
		}

		engine->ClientCmd_Unrestricted( "exec userconfig.cfg\nhost_writeconfig\n" );
		engine->ExecuteClientCmd( "\n" );
	}

	virtual void DefaultOptions()
	{
		FillInCurrentBindings();
	}

private:
	void ParseActionDescriptions()
	{
		if ( m_KeyBindings.Count() )
		{
			for ( int i = m_KeyBindings.Count() - 1; i >= 0; i-- )
			{
				delete m_KeyBindings[i];
				m_KeyBindings[i] = NULL;
			}
			m_KeyBindings.RemoveAll();
		}

		char szBinding[256];
		char szDescription[256];

		// Load the default keys list
		CUtlBuffer buf( 0, 0, CUtlBuffer::TEXT_BUFFER );
		if ( !g_pFullFileSystem->ReadFile( "scripts/kb_act.lst", NULL, buf ) )
			return;

		const char *data = (const char*)buf.Base();

		char token[512];
		while ( 1 )
		{
			data = UTIL_Parse( data, token, sizeof(token) );
			// Done.
			if ( strlen( token ) <= 0 )  
				break;

			Q_strncpy( szBinding, token, sizeof( szBinding ) );

			data = UTIL_Parse( data, token, sizeof(token) );
			if ( strlen(token) <= 0 )
			{
				break;
			}

			Q_strncpy(szDescription, token, sizeof( szDescription ) );

			// Skip '======' rows
			if ( szDescription[ 0 ] != '=' )
			{
				if ( stricmp( szBinding, "blank" ) )
				{
					m_KeyBindings.AddToTail( new COptionsKeyBinding_Item( this, "OptionsKeyBinding_Item", szBinding, szDescription ) );
				}
			}
		}
	}

	FORCEINLINE void FillInCurrentBindings()
	{
		// reset the unbind list
		// we only unbind keys used by the normal config items (not custom binds)
		m_KeysToUnbind.RemoveAll();

		// Clear any current settings
		for ( int i = m_KeyBindings.Count() - 1; i >= 0; i-- )
		{
			m_KeyBindings[i]->ClearKeyName();
		}

		for ( int i = 0; i < BUTTON_CODE_LAST; i++ )
		{
			// Look up binding
			const char *binding = gameuifuncs->GetBindingForButtonCode( (ButtonCode_t)i );
			if ( !binding || !*binding )
				continue;

			// See if there is an item for this one?
			COptionsKeyBinding_Item *item = GetItemForBinding( binding );
			if ( item )
			{
				// Bind it by name
				const char *keyName = g_pInputSystem->ButtonCodeToString( (ButtonCode_t)i );

				// Already in list, means user had two keys bound to this item.  We'll only note the first one we encounter
				char const *currentKey = item->GetKeyName();
				if ( currentKey && currentKey[ 0 ] )
				{
					ButtonCode_t currentBC = (ButtonCode_t)gameuifuncs->GetButtonCodeForBind( currentKey );

					bool bShouldOverride = !IsJoystickCode( (ButtonCode_t)i ) && !IsJoystickCode( currentBC );
					if ( !bShouldOverride )
						continue;

					// Remove the key we're about to override from the unbinding list
					m_KeysToUnbind.FindAndRemove( currentKey );
				}

				item->SetKeyName( keyName );

				// remember to apply unbinding of this key when we apply
				m_KeysToUnbind.AddToTail( keyName );
			}
		}
	}

	COptionsKeyBinding_Item *GetItemForBinding( const char *binding )
	{
		for ( int i = m_KeyBindings.Count() - 1; i >= 0; i-- )
		{
			if ( !stricmp( m_KeyBindings[i]->GetBinding(), binding ) )
				return m_KeyBindings[i];
		}
		return NULL;
	}

	COptionsDropDown_Item *m_pReverseMouse;
	COptionsDropDown_Item *m_pMouseFilter;
	COptionsDropDown_Item *m_pRawInput;
	COptionsCvarSlider_Item *m_pSensitivity;
	COptionsDropDown_Item *m_pAcceleration;
	COptionsCvarSlider_Item *m_pAccelExponent;
	CUtlVector< COptionsKeyBinding_Item * > m_KeyBindings;
	CUtlVector< CUtlSymbol > m_KeysToUnbind;
};

//=============================================================================
class AudioOptions : public Options
{
	DECLARE_CLASS_SIMPLE( AudioOptions, Options );

public:
	AudioOptions( vgui::Panel *parent, const char *panelName, WINDOW_PRIORITY windowPriority ) :
		BaseClass( parent, panelName, WT_AUDIOOPTIONS, windowPriority )
	{
		SetTitle( "#GameUI_Audio", false );

		m_pSoundVolume = new COptionsCvarSlider_Item( this, "OptionsCvarSlider_Item", "#GameUI_SoundEffectVolume", "volume", 0.0f, 1.0f );
		m_pMusicVolume = new COptionsCvarSlider_Item( this, "OptionsCvarSlider_Item", "#GameUI_MusicVolume", "Snd_MusicVolume", 0.0f, 1.0f );

		m_pSpeakers = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_SpeakerConfiguration", "Snd_Surround_Speakers", "", "" );
		m_pSpeakers->AddItem( "#GameUI_Headphones", "cvar_0" );
		m_pSpeakers->AddItem( "#GameUI_2Speakers", "cvar_2" );
		m_pSpeakers->AddItem( "#GameUI_4Speakers", "cvar_4" );
		m_pSpeakers->AddItem( "#GameUI_5Speakers", "cvar_5" );
		m_pSpeakers->AddItem( "#GameUI_7Speakers", "cvar_7" );

		m_pSoundQuality = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_SoundQuality", "Snd_PitchQuality", "dsp_slow_cpu", "dsp_enhance_stereo" );
		m_pSoundQuality->AddItem( "#GameUI_High", "cvar_0 1 0" );
		m_pSoundQuality->AddItem( "#GameUI_Medium", "cvar_0 0 0" );
		m_pSoundQuality->AddItem( "#GameUI_Low", "cvar_1 0 1" );
	}

	~AudioOptions()
	{
		delete m_pSoundVolume;
		delete m_pMusicVolume;
		delete m_pSpeakers;
		delete m_pSoundQuality;
	}

	virtual void PopulateOptions()
	{
		m_pOptionsList->AddPanelItem( m_pSoundVolume, true );
		m_pOptionsList->AddPanelItem( m_pMusicVolume, true );
		m_pOptionsList->AddPanelItem( m_pSpeakers, true );
		m_pOptionsList->AddPanelItem( m_pSoundQuality, true );
	}

	virtual void ResetOptions()
	{
		m_pSoundVolume->Revert();
		m_pMusicVolume->Revert();
		m_pSpeakers->Revert();
		m_pSoundQuality->Revert();
	}

	virtual void DefaultOptions()
	{
		m_pSoundVolume->SetDefault();
		m_pMusicVolume->SetDefault();
		m_pSpeakers->SetDefault();
		m_pSoundQuality->SetDefault();
	}

	virtual void ApplyOptions()
	{
		m_pSoundVolume->ApplyChanges();
		m_pMusicVolume->ApplyChanges();
		m_pSpeakers->ApplyChanges();
		m_pSoundQuality->ApplyChanges();
	}

private:
	COptionsCvarSlider_Item *m_pSoundVolume;
	COptionsCvarSlider_Item *m_pMusicVolume;
	COptionsDropDown_Item *m_pSpeakers;
	COptionsDropDown_Item *m_pSoundQuality;
};

//=============================================================================
class VideoOptions : public Options
{
	DECLARE_CLASS_SIMPLE( VideoOptions, Options );

public:
	VideoOptions( vgui::Panel *parent, const char *panelName, WINDOW_TYPE windowType, WINDOW_PRIORITY windowPriority ) :
		BaseClass( parent, panelName, windowType, windowPriority )
	{
		SetTitle( "#GameUI_Video", false );

		m_pBrightness = new COptionsCvarSlider_Item( this, "OptionsCvarSlider_Item", "#GameUI_Brightness", "mat_monitorgamma", 1.6f, 2.6f );

		m_pAspectRatio = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Gamma", "", "", "" );
		m_pAspectRatio->AddItem( "#GameUI_AspectNormal", "aspect_0" );
		m_pAspectRatio->AddItem( "#GameUI_AspectWide16x9", "aspect_1" );
		m_pAspectRatio->AddItem( "#GameUI_AspectWide16x10", "aspect_2" );

		m_pResolution = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Resolution", "", "", "" );

		m_pDisplayMode = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_DisplayMode", "", "", "" );
		m_pDisplayMode->AddItem( "#GameUI_Fullscreen", "wmode_0" );
		m_pDisplayMode->AddItem( "#GameUI_Windowed", "wmode_1" );
		m_pDisplayMode->AddItem( "#GameUI_WindoNoBorder", "wmode_2" );

		m_pModelDetail = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Model_Detail", "r_rootlod", "", "" );
		m_pModelDetail->AddItem( "#gameui_low", "cvar_2" );
		m_pModelDetail->AddItem( "#gameui_medium", "cvar_1" );
		m_pModelDetail->AddItem( "#gameui_high", "cvar_0" );

		m_pTextureDetail = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Texture_Detail", "mat_picmip", "", "" );
		m_pTextureDetail->AddItem( "#gameui_low", "cvar_2" );
		m_pTextureDetail->AddItem( "#gameui_medium", "cvar_1" );
		m_pTextureDetail->AddItem( "#gameui_high", "cvar_0" );
		m_pTextureDetail->AddItem( "#gameui_ultra", "cvar_-1" );

		m_pShaderDetail = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Shader_Detail", "mat_reducefillrate", "", "" );
		m_pShaderDetail->AddItem( "#gameui_low", "cvar_1" );
		m_pShaderDetail->AddItem( "#gameui_high", "cvar_0" );

		m_pWaterDetail = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Water_Detail", "r_waterforceexpensive", "r_waterforcereflectentities", "" );
		m_pWaterDetail->AddItem( "#gameui_noreflections", "cvar_0 0" );
		m_pWaterDetail->AddItem( "#gameui_reflectonlyworld", "cvar_1 0" );
		m_pWaterDetail->AddItem( "#gameui_reflectall", "cvar_1 1" );

		m_pShadowDetail = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Shadow_Detail", "r_shadowrendertotexture", "r_flashlightdepthtexture", "" );
		m_pShadowDetail->AddItem( "#gameui_low", "cvar_0 0" );
		m_pShadowDetail->AddItem( "#gameui_medium", "cvar_1 0" );
		if ( materials->SupportsShadowDepthTextures() )
		{
			m_pShadowDetail->AddItem( "#gameui_high", "cvar_1 1" );
		}

		m_pColorCorrection = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Color_Correction", "mat_colorcorrection", "", "" );
		m_pColorCorrection->AddItem( "#gameui_disabled", "cvar_0" );
		m_pColorCorrection->AddItem( "#gameui_enabled", "cvar_1" );

		m_pAntialiasing = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Antialiasing_Mode", "mat_antialias", "mat_aaquality", "" );
		m_pAntialiasing->AddItem( "#GameUI_None", "cvar_1 0" );
		if ( materials->SupportsMSAAMode( 2 ) )
			m_pAntialiasing->AddItem( "#GameUI_2X", "cvar_2 0" );
		if ( materials->SupportsMSAAMode( 4 ) )
			m_pAntialiasing->AddItem( "#GameUI_4X", "cvar_4 0" );
		if ( materials->SupportsMSAAMode( 6 ) )
			m_pAntialiasing->AddItem( "#GameUI_6X", "cvar_6 0" );
		if ( materials->SupportsMSAAMode( 8 ) )
			m_pAntialiasing->AddItem( "#GameUI_8X", "cvar_8 0" );
		if ( materials->SupportsCSAAMode( 4, 2 ) )
			m_pAntialiasing->AddItem( "#GameUI_8X_CSAA", "cvar_4 2" );
		if ( materials->SupportsCSAAMode( 4, 4 ) )
			m_pAntialiasing->AddItem( "#GameUI_16X_CSAA", "cvar_4 4" );
		if ( materials->SupportsCSAAMode( 8, 2 ) )
			m_pAntialiasing->AddItem( "#GameUI_16XQ_CSAA", "cvar_8 2" );

		m_pFiltering = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Filtering_Mode", "mat_trilinear", "mat_forceaniso", "" );
		m_pFiltering->AddItem( "#GameUI_Bilinear", "cvar_0 1" );
		m_pFiltering->AddItem( "#GameUI_Trilinear", "cvar_1 1" );
		m_pFiltering->AddItem( "#GameUI_Anisotropic2X", "cvar_0 2" );
		m_pFiltering->AddItem( "#GameUI_Anisotropic4X", "cvar_0 4" );
		m_pFiltering->AddItem( "#GameUI_Anisotropic8X", "cvar_0 8" );
		m_pFiltering->AddItem( "#GameUI_Anisotropic16X", "cvar_0 16" );

		m_pVSync = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Wait_For_VSync", "mat_vsync", "", "" );
		m_pVSync->AddItem( "#gameui_disabled", "cvar_0" );
		m_pVSync->AddItem( "#gameui_enabled", "cvar_1" );

		m_pMotionBlur = new COptionsDropDown_Item( this, "OptionsDropDown_Item", "#GameUI_Motion_Blur", "mat_motion_blur_enabled", "", "" );
		m_pMotionBlur->AddItem( "#gameui_disabled", "cvar_0" );
		m_pMotionBlur->AddItem( "#gameui_enabled", "cvar_1" );
	}

	~VideoOptions()
	{
		delete m_pBrightness;
		delete m_pAspectRatio;
		delete m_pResolution;
		delete m_pDisplayMode;
		delete m_pModelDetail;
		delete m_pTextureDetail;
		delete m_pShaderDetail;
		delete m_pWaterDetail;
		delete m_pShadowDetail;
		delete m_pColorCorrection;
		delete m_pAntialiasing;
		delete m_pFiltering;
		delete m_pVSync;
		delete m_pMotionBlur;
	}

	virtual void OnCommand( const char *command )
	{
		if ( StringAfterPrefix( command, "aspect_" ) )
		{
			int nAspect = -1;
			sscanf( command, "aspect_%i", &nAspect );
			UpdateResolutionList( nAspect, -2 );
		}
		else if ( StringAfterPrefix( command, "wmode_" ) )
		{
			int nWindowMode = -1;
			sscanf( command, "wmode_%i", &nWindowMode );
			UpdateResolutionList( -2, nWindowMode );
		}
		else
		{
			BaseClass::OnCommand( command );
		}
	}

	virtual void PopulateOptions()
	{
		m_pOptionsList->AddPanelItem( m_pBrightness, true );
		m_pOptionsList->AddPanelItem( m_pAspectRatio, true );
		m_pOptionsList->AddPanelItem( m_pResolution, true );
		m_pOptionsList->AddPanelItem( m_pDisplayMode, true );
		m_pOptionsList->AddPanelItem( m_pModelDetail, true );
		m_pOptionsList->AddPanelItem( m_pTextureDetail, true );
		m_pOptionsList->AddPanelItem( m_pShaderDetail, true );
		m_pOptionsList->AddPanelItem( m_pWaterDetail, true );
		m_pOptionsList->AddPanelItem( m_pShadowDetail, true );
		m_pOptionsList->AddPanelItem( m_pColorCorrection, true );
		m_pOptionsList->AddPanelItem( m_pAntialiasing, true );
		m_pOptionsList->AddPanelItem( m_pFiltering, true );
		m_pOptionsList->AddPanelItem( m_pVSync, true );
		m_pOptionsList->AddPanelItem( m_pMotionBlur, true );

		UpdateResolutionList( -1, -1 );
	}

	virtual void ResetOptions()
	{
		m_pBrightness->Revert();
		m_pAspectRatio->Revert();
		m_pResolution->Revert();
		m_pDisplayMode->Revert();
		m_pModelDetail->Revert();
		m_pTextureDetail->Revert();
		m_pShaderDetail->Revert();
		m_pWaterDetail->Revert();
		m_pShadowDetail->Revert();
		m_pColorCorrection->Revert();
		m_pAntialiasing->Revert();
		m_pFiltering->Revert();
		m_pVSync->Revert();
		m_pMotionBlur->Revert();
	}

	virtual void ApplyOptions()
	{
		m_pBrightness->ApplyChanges();
		m_pAspectRatio->ApplyChanges();
		m_pResolution->ApplyChanges();
		m_pDisplayMode->ApplyChanges();
		m_pModelDetail->ApplyChanges();
		m_pTextureDetail->ApplyChanges();
		m_pShaderDetail->ApplyChanges();
		m_pWaterDetail->ApplyChanges();
		m_pShadowDetail->ApplyChanges();
		m_pColorCorrection->ApplyChanges();
		m_pAntialiasing->ApplyChanges();
		m_pFiltering->ApplyChanges();
		m_pVSync->ApplyChanges();
		m_pMotionBlur->ApplyChanges();

		const MaterialSystem_Config_t &config = materials->GetCurrentConfigForVideoCard();

		int nWidth = -1, nHeight = -1;
		int nWindowed = 0;
		bool bBorderless;

		const char *pszResolution = m_pResolution->GetCurrentItemCommand();
		if ( pszResolution )
		{
			sscanf( pszResolution, "%i x %i", &nWidth, &nHeight );
		}

		const char *pszDisplayMode = m_pDisplayMode->GetCurrentItemCommand();
		if ( pszDisplayMode )
		{
			sscanf( pszDisplayMode, "wmode_%i", &nWindowed );
			bBorderless = ( nWindowed == 2 );
			nWindowed = clamp( nWindowed, 0, 1 );
		}
		else
		{
			bBorderless = false;
		}

		if ( config.m_VideoMode.m_Width != nWidth || config.m_VideoMode.m_Height != nHeight || config.Windowed() != nWindowed || config.NoWindowBorder() != bBorderless )
		{
			engine->ClientCmd_Unrestricted( CFmtStr( "mat_setvideomode %i %i %i %i\n", nWidth, nHeight, nWindowed, bBorderless ) );
		}

		engine->ClientCmd_Unrestricted( "mat_savechanges\n" );
	}

	virtual void DefaultOptions()
	{
		KeyValues *pConfig = new KeyValues( "config" );
		materials->GetRecommendedConfigurationInfo( 0, pConfig );

		m_pBrightness->SetDefault();
		m_pModelDetail->SetDefault( pConfig );
		m_pTextureDetail->SetDefault( pConfig );
		m_pShaderDetail->SetDefault( pConfig );
		m_pWaterDetail->SetDefault( pConfig );
		m_pShadowDetail->SetDefault( pConfig );
		m_pColorCorrection->SetDefault( pConfig );
		m_pAntialiasing->SetDefault( pConfig );
		m_pFiltering->SetDefault( pConfig );
		m_pVSync->SetDefault( pConfig );
		m_pMotionBlur->SetDefault( pConfig );

		pConfig->deleteThis();
	}

private:
	void UpdateResolutionList( int nAspect, int nWindowMode )
	{
		int nResolutions = m_pResolution->GetItemCount();

		const MaterialSystem_Config_t &config = materials->GetCurrentConfigForVideoCard();
		int nWidth = config.m_VideoMode.m_Width;
		int nHeight = config.m_VideoMode.m_Height;

		if ( nAspect < -1 )
		{
			nAspect = m_pAspectRatio->GetCurrentItem();
		}

		if ( nAspect < 0 )
		{
			nAspect = GetScreenAspectMode( nWidth, nHeight );
			m_pAspectRatio->SetCurrentItem( nAspect );
		}

		bool bAspectChanged = ( nAspect != m_pAspectRatio->GetCurrentItem() );
		if ( bAspectChanged )
		{
			m_pAspectRatio->SetCurrentItem( nAspect );
		}

		if ( bAspectChanged || nResolutions < 1 )
		{
			vmode_t *plist = NULL;
			int count = 0;
			gameuifuncs->GetVideoModes( &plist, &count );

			m_pResolution->RemoveAllItems();

			int nSelectedItem = 0;
			bool bFoundExact = false;
			int iBestMode = 0;
			for ( int i = 0; i < count; i++ )
			{
				if ( GetScreenAspectMode( plist[i].width, plist[i].height ) != nAspect )
					continue;

				CFmtStr szResolution( "%i x %i", plist[i].width, plist[i].height );
				m_pResolution->AddItem( szResolution, szResolution );

				if ( !bFoundExact )
				{
					int nItem = m_pResolution->GetItemCount() - 1;
					if ( plist[i].width == nWidth && plist[i].height == nHeight )
					{
						bFoundExact = true;
						iBestMode = i;
						nSelectedItem = nItem;
					}
					else if ( plist[iBestMode].height <= nHeight && !( plist[iBestMode].height == nHeight && plist[iBestMode].width > nWidth ) )
					{
						nSelectedItem = ( nItem < 2 ) ? 0 : nItem - 1;
					}
				}
			}

			m_pResolution->SetCurrentItem( nSelectedItem );
		}

		if ( nWindowMode < -1 )
		{
			nWindowMode = m_pDisplayMode->GetCurrentItem();
		}

		if ( nWindowMode < 0 )
		{
			nWindowMode = 0;
			if ( config.Windowed() )
			{
				nWindowMode = config.NoWindowBorder() ? 2 : 1;
			}
			m_pDisplayMode->SetCurrentItem( nWindowMode );
		}

		m_pDisplayMode->SetCurrentItem( nWindowMode );
	}

	COptionsCvarSlider_Item *m_pBrightness;
	COptionsDropDown_Item *m_pAspectRatio;
	COptionsDropDown_Item *m_pResolution;
	COptionsDropDown_Item *m_pDisplayMode;
	COptionsDropDown_Item *m_pModelDetail;
	COptionsDropDown_Item *m_pTextureDetail;
	COptionsDropDown_Item *m_pShaderDetail;
	COptionsDropDown_Item *m_pWaterDetail;
	COptionsDropDown_Item *m_pShadowDetail;
	COptionsDropDown_Item *m_pColorCorrection;
	COptionsDropDown_Item *m_pAntialiasing;
	COptionsDropDown_Item *m_pFiltering;
	COptionsDropDown_Item *m_pVSync;
	COptionsDropDown_Item *m_pMotionBlur;
};

#endif // OPTIONS_H
