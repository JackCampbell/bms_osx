//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#include "OptionsSubMouse.h"
//#include "CommandCheckButton.h"
#include "KeyToggleCheckButton.h"
#include "CvarNegateCheckButton.h"
#include "CvarToggleCheckButton.h"
#include "cvarslider.h"

#include "EngineInterface.h"

#include <KeyValues.h>
#include <vgui/IScheme.h>
#include "tier1/convar.h"
#include <stdio.h>
#include <vgui_controls/TextEntry.h>
// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

using namespace vgui;

COptionsSubMouse::COptionsSubMouse(vgui::Panel *parent, const char *name) : PropertyPage(parent, name)
{
	m_pReverseMouseCheckBox = new CCvarNegateCheckButton( 
		this, 
		"ReverseMouse", 
		"#GameUI_ReverseMouse", 
		"m_pitch" );
	
	m_pMouseFilterCheckBox = new CCvarToggleCheckButton( 
		this, 
		"MouseFilter", 
		"#GameUI_MouseFilter", 
		"m_filter" );

	m_pMouseRawCheckBox = new CCvarToggleCheckButton( 
		this, 
		"MouseRaw", 
		"#GameUI_MouseRaw", 
		"m_rawinput" );

	m_pMouseAccelerationCheckBox = new CheckButton( 
		this, 
		"MouseAccelerationCheckbox", 
		"#GameUI_MouseCustomAccel" );

	m_pMouseSensitivitySlider = new CCvarSlider( this, "MouseSensitivitySlider", "#GameUI_MouseSensitivity",
		0.1f, 6.0f, "sensitivity", true );

    m_pMouseSensitivityLabel = new TextEntry(this, "SensitivityLabel");
    m_pMouseSensitivityLabel->AddActionSignalTarget(this);

	m_pMouseAccelExponentSlider = new CCvarSlider( this, "MouseAccelerationSlider", "#GameUI_MouseAcceleration",
		1.0f, 1.4f, "m_customaccel_exponent", true );

	m_pMouseAccelExponentLabel = new TextEntry(this, "MouseAccelerationLabel");
	m_pMouseAccelExponentLabel->AddActionSignalTarget(this);

	m_pJoyYawSensitivityPreLabel = new Label( this, "JoystickYawSensitivityLabel", "#GameUI_JoystickHorizontalSensitivity" );
	m_pJoyYawSensitivitySlider = new CCvarSlider( this, "JoystickYawSensitivitySlider", "#GameUI_JoystickHorizontalSensitivity",
		0.0f, 4.0f, "in_joy_look_yaw_sensitivity", true );
	m_pJoyYawSensitivityLabel = new TextEntry( this, "JoystickYawSensitivityTextEntry" );
	m_pJoyYawSensitivityLabel->AddActionSignalTarget( this );

	m_pJoyPitchSensitivityPreLabel = new Label( this, "JoystickPitchSensitivityLabel", "#GameUI_JoystickVerticalSensitivity" );
	m_pJoyPitchSensitivitySlider = new CCvarSlider( this, "JoystickPitchSensitivitySlider", "#GameUI_JoystickVerticalSensitivity",
		0.0f, 4.0f, "in_joy_look_pitch_sensitivity", true );
	m_pJoyPitchSensitivityLabel = new TextEntry( this, "JoystickPitchSensitivityTextEntry" );
	m_pJoyPitchSensitivityLabel->AddActionSignalTarget( this );

	m_pGyroYawSensitivityPreLabel = new Label( this, "GyroYawSensitivityLabel", "#GameUI_GyroYawSensitivity" );
	m_pGyroYawSensitivitySlider = new CCvarSlider( this, "GyroLookYawSlider", "#GameUI_GyroYawSensitivity",
		0.0f, 4.0f, "in_gyro_look_yaw_sensitivity", true );
	m_pGyroYawSensitivityLabel = new TextEntry( this, "GyroYawSensitivityTextEntry" );
	m_pGyroYawSensitivityLabel->AddActionSignalTarget( this );

	m_pGyroPitchSensitivityPreLabel = new Label( this, "GyroPitchSensitivityLabel", "#GameUI_GyroPitchSensitivity" );
	m_pGyroPitchSensitivitySlider = new CCvarSlider( this, "GyroLookPitchSlider", "#GameUI_GyroPitchSensitivity",
		0.0f, 4.0f, "in_gyro_look_pitch_sensitivity", true );
	m_pGyroPitchSensitivityLabel = new TextEntry( this, "GyroPitchSensitivityTextEntry" );
	m_pGyroPitchSensitivityLabel->AddActionSignalTarget( this );

	m_pAutoAimCheckBox = new CCvarToggleCheckButton( 
		this, 
		"AutoAimEnabledCheckbox", 
		"#GameUI_AutoAim", 
		"sk_autoaim_enabled" );

	LoadControlSettings("Resource\\OptionsSubMouse.res");

	UpdateAccelerationLabel();
	UpdateSensitivityLabel();
	UpdateJoystickPitchLabel();
	UpdateJoystickYawLabel();
	UpdateGyroYawLabel();
	UpdateGyroPitchLabel();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
COptionsSubMouse::~COptionsSubMouse()
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void COptionsSubMouse::OnResetData()
{
	m_pReverseMouseCheckBox->Reset();
	m_pMouseFilterCheckBox->Reset();
	m_pMouseRawCheckBox->Reset();
	m_pMouseSensitivitySlider->Reset();
	m_pMouseAccelExponentSlider->Reset();
	m_pJoyYawSensitivitySlider->Reset();
	m_pJoyPitchSensitivitySlider->Reset();
	m_pGyroYawSensitivitySlider->Reset();
	m_pGyroPitchSensitivitySlider->Reset();

	ConVarRef m_customacel("m_customaccel");
	if ( m_customacel.IsValid() )
		m_pMouseAccelerationCheckBox->SetSelected( m_customacel.GetBool() );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void COptionsSubMouse::OnApplyChanges()
{
	m_pReverseMouseCheckBox->ApplyChanges();
	m_pMouseFilterCheckBox->ApplyChanges();
	m_pMouseRawCheckBox->ApplyChanges();
	m_pMouseSensitivitySlider->ApplyChanges();
	m_pMouseAccelExponentSlider->ApplyChanges();
	m_pAutoAimCheckBox->ApplyChanges();
	m_pJoyYawSensitivitySlider->ApplyChanges();
	m_pJoyPitchSensitivitySlider->ApplyChanges();
	m_pGyroYawSensitivitySlider->ApplyChanges();
	m_pGyroPitchSensitivitySlider->ApplyChanges();

	ConVarRef m_customacel("m_customaccel");
	if ( m_customacel.IsValid() )
		m_customacel.SetValue(m_pMouseAccelerationCheckBox->IsSelected() ? 3 : 0);
}

//-----------------------------------------------------------------------------
// Purpose: sets background color & border
//-----------------------------------------------------------------------------
void COptionsSubMouse::ApplySchemeSettings(IScheme *pScheme)
{
	BaseClass::ApplySchemeSettings(pScheme);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void COptionsSubMouse::OnControlModified(Panel *panel)
{
	PostActionSignal(new KeyValues("ApplyButtonEnable"));

    // the HasBeenModified() check is so that if the value is outside of the range of the
    // slider, it won't use the slider to determine the display value but leave the
    // real value that we determined in the constructor
    if (panel == m_pMouseSensitivitySlider && m_pMouseSensitivitySlider->HasBeenModified())
    {
        UpdateSensitivityLabel();
    }
	else if (panel == m_pMouseAccelExponentSlider && m_pMouseAccelExponentSlider->HasBeenModified())
	{
		UpdateAccelerationLabel();
	}
	else if (panel == m_pJoyYawSensitivitySlider && m_pJoyYawSensitivitySlider->HasBeenModified())
	{
		UpdateJoystickYawLabel();
	}
	else if (panel == m_pJoyPitchSensitivitySlider && m_pJoyPitchSensitivitySlider->HasBeenModified())
	{
		UpdateJoystickPitchLabel();
	}
	else if (panel == m_pGyroYawSensitivitySlider && m_pGyroYawSensitivitySlider->HasBeenModified())
	{
		UpdateGyroYawLabel();
	}
	else if (panel == m_pGyroPitchSensitivitySlider && m_pGyroPitchSensitivitySlider->HasBeenModified())
	{
		UpdateGyroPitchLabel();
	}
	else if (panel == m_pMouseAccelerationCheckBox)
	{
		m_pMouseAccelExponentSlider->SetEnabled(m_pMouseAccelerationCheckBox->IsSelected());
		m_pMouseAccelExponentLabel->SetEnabled(m_pMouseAccelerationCheckBox->IsSelected());
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void COptionsSubMouse::OnTextChanged(Panel *panel)
{
    if ( panel == m_pMouseSensitivityLabel )
    {
        char buf[64];
        m_pMouseSensitivityLabel->GetText(buf, 64);

        float fValue;
		int numParsed = sscanf(buf, "%f", &fValue);
		if ( ( numParsed == 1 ) && ( fValue >= 0.0f ) )
        {
            m_pMouseSensitivitySlider->SetSliderValue(fValue);
            PostActionSignal(new KeyValues("ApplyButtonEnable"));
        }
    }
	else if ( panel == m_pMouseAccelExponentLabel )
	{
		char buf[64];
		m_pMouseAccelExponentLabel->GetText(buf, 64);

		float fValue = (float) atof(buf);
		if (fValue >= 1.0)
		{
			m_pMouseAccelExponentSlider->SetSliderValue(fValue);
			PostActionSignal(new KeyValues("ApplyButtonEnable"));
		}
	}
	else if ( panel == m_pJoyYawSensitivitySlider )
	{
		char buf[64];
		m_pJoyYawSensitivityLabel->GetText(buf, 64);

		float fValue = (float) atof(buf);
		if (fValue >= 1.0)
		{
			m_pJoyYawSensitivitySlider->SetSliderValue(fValue);
			PostActionSignal(new KeyValues("ApplyButtonEnable"));
		}
	}
	else if ( panel == m_pJoyPitchSensitivityLabel )
	{
		char buf[64];
		m_pJoyPitchSensitivityLabel->GetText(buf, 64);

		float fValue = (float) atof(buf);
		if (fValue >= 1.0)
		{
			m_pJoyPitchSensitivitySlider->SetSliderValue(fValue);
			PostActionSignal(new KeyValues("ApplyButtonEnable"));
		}
	}
	else if ( panel == m_pGyroYawSensitivityLabel )
	{
		char buf[64];
		m_pGyroYawSensitivityLabel->GetText(buf, 64);

		float fValue = (float) atof(buf);
		if (fValue >= 1.0)
		{
			m_pGyroYawSensitivitySlider->SetSliderValue(fValue);
			PostActionSignal(new KeyValues("ApplyButtonEnable"));
		}
	}
	else
	{
		if ( panel != m_pGyroPitchSensitivityLabel )
			return;

		char buf[64];
		m_pGyroPitchSensitivityLabel->GetText(buf, 64);

		float fValue = (float) atof(buf);
		if (fValue >= 1.0)
		{
			m_pGyroPitchSensitivitySlider->SetSliderValue(fValue);
			PostActionSignal(new KeyValues("ApplyButtonEnable"));
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void COptionsSubMouse::UpdateAccelerationLabel()
{
	char buf[64];
	Q_snprintf(buf, sizeof( buf ), " %.2f", m_pMouseAccelExponentSlider->GetSliderValue());
	m_pMouseAccelExponentLabel->SetText(buf);
}

void COptionsSubMouse::UpdateSensitivityLabel()
{
    char buf[64];
    Q_snprintf(buf, sizeof( buf ), "%.2f", m_pMouseSensitivitySlider->GetSliderValue());
    m_pMouseSensitivityLabel->SetText(buf);
}

void COptionsSubMouse::UpdateJoystickYawLabel()
{
	char buf[64];
	Q_snprintf(buf, sizeof( buf ), "%.2f", m_pJoyYawSensitivitySlider->GetSliderValue());
	m_pJoyYawSensitivityLabel->SetText(buf);
}

void COptionsSubMouse::UpdateJoystickPitchLabel()
{
	char buf[64];
	Q_snprintf(buf, sizeof( buf ), "%.2f", m_pJoyPitchSensitivitySlider->GetSliderValue());
	m_pJoyPitchSensitivityLabel->SetText(buf);
}

void COptionsSubMouse::UpdateGyroYawLabel()
{
	char buf[64];
	Q_snprintf(buf, sizeof( buf ), "%.2f", m_pGyroYawSensitivitySlider->GetSliderValue());
	m_pGyroYawSensitivityLabel->SetText(buf);
}

void COptionsSubMouse::UpdateGyroPitchLabel()
{
	char buf[64];
	Q_snprintf(buf, sizeof( buf ), "%.2f", m_pGyroPitchSensitivitySlider->GetSliderValue());
	m_pGyroPitchSensitivityLabel->SetText(buf);
}
