//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef OPTIONS_SUB_MOUSE_H
#define OPTIONS_SUB_MOUSE_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/PropertyPage.h>

class CCvarNegateCheckButton;
class CKeyToggleCheckButton;
class CCvarToggleCheckButton;
class CCvarSlider;

namespace vgui
{
    class Label;
    class Panel;
}

//-----------------------------------------------------------------------------
// Purpose: Mouse Details, Part of OptionsDialog
//-----------------------------------------------------------------------------
class COptionsSubMouse : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( COptionsSubMouse, vgui::PropertyPage );

public:
	COptionsSubMouse(vgui::Panel *parent, const char *name);
	~COptionsSubMouse();

	virtual void OnResetData();
	virtual void OnApplyChanges();

protected:
    virtual void ApplySchemeSettings(vgui::IScheme *pScheme);

	MESSAGE_FUNC_PTR( OnControlModified, "ControlModified", panel );
	MESSAGE_FUNC_PTR( OnTextChanged, "TextChanged", panel );
	MESSAGE_FUNC_PTR( OnCheckButtonChecked, "CheckButtonChecked", panel )
	{
		OnControlModified( panel );
	}

	void UpdateAccelerationLabel();
	void UpdateSensitivityLabel();
	void UpdateJoystickYawLabel();
	void UpdateJoystickPitchLabel();
	void UpdateGyroYawLabel();
	void UpdateGyroPitchLabel();

private:
	CCvarNegateCheckButton		*m_pReverseMouseCheckBox;
	CCvarToggleCheckButton		*m_pMouseFilterCheckBox;
	CCvarToggleCheckButton		*m_pMouseRawCheckBox;
	vgui::CheckButton			*m_pMouseAccelerationCheckBox;

	CCvarSlider					*m_pMouseAccelExponentSlider;
	vgui::TextEntry             *m_pMouseAccelExponentLabel;

	CCvarSlider					*m_pMouseSensitivitySlider;
    vgui::TextEntry             *m_pMouseSensitivityLabel;

	vgui::Label					*m_pJoyYawSensitivityPreLabel;
	CCvarSlider					*m_pJoyYawSensitivitySlider;
	vgui::TextEntry				*m_pJoyYawSensitivityLabel;
	vgui::Label					*m_pJoyPitchSensitivityPreLabel;
	CCvarSlider					*m_pJoyPitchSensitivitySlider;
	vgui::TextEntry				*m_pJoyPitchSensitivityLabel;

	vgui::Label					*m_pGyroYawSensitivityPreLabel;
	CCvarSlider					*m_pGyroYawSensitivitySlider;
	vgui::TextEntry				*m_pGyroYawSensitivityLabel;
	vgui::Label					*m_pGyroPitchSensitivityPreLabel;
	CCvarSlider					*m_pGyroPitchSensitivitySlider;
	vgui::TextEntry				*m_pGyroPitchSensitivityLabel;

	CCvarToggleCheckButton		*m_pAutoAimCheckBox;
};



#endif // OPTIONS_SUB_MOUSE_H