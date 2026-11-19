//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa gameplay and effects options, part of OptionsDialog
//
//===========================================================================//

#ifndef OPTIONS_SUB_BLACKMESA_H
#define OPTIONS_SUB_BLACKMESA_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/PropertyPage.h>

class CCvarToggleCheckButton;
class CCvarSlider;

namespace vgui
{
	class TextEntry;
}

class COptionsSubBlackMesa : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( COptionsSubBlackMesa, vgui::PropertyPage );

public:
	COptionsSubBlackMesa( vgui::Panel *parent, const char *name );
	~COptionsSubBlackMesa();

	virtual void OnResetData();
	virtual void OnApplyChanges();

protected:
	virtual void ApplySchemeSettings( vgui::IScheme *pScheme );

	MESSAGE_FUNC_PTR( OnPropagateKeyboardAdvancedOptions, "PropagateKeyboardAdvancedOptions", panel );
	MESSAGE_FUNC_PTR( OnCheckButtonChecked, "CheckButtonChecked", panel )
	{
		OnControlModified( panel );
	}
	MESSAGE_FUNC_PTR( OnControlModified, "ControlModified", panel );
	MESSAGE_FUNC_PTR( OnTextChanged, "TextChanged", panel );

	void UpdateViewRollLabel();
	void UpdateZoomSensitivityLabel();

private:
	CCvarToggleCheckButton		*m_pAlwaysRunCheckBox;
	CCvarToggleCheckButton		*m_pHoundeyeTinnitusCheckBox;
	CCvarToggleCheckButton		*m_pUnusedCheckBox;		// never created or used by retail
	CCvarToggleCheckButton		*m_pFastSwitchCheckBox;
	CCvarToggleCheckButton		*m_pAutoCrouchJumpCheckBox;
	CCvarToggleCheckButton		*m_pIronSightClassicCheckBox;
	CCvarToggleCheckButton		*m_pIronSightStickyCheckBox;
	CCvarToggleCheckButton		*m_pGluonBurnTrailCheckBox;
	CCvarToggleCheckButton		*m_pChromaticCheckBox;
	CCvarToggleCheckButton		*m_pNoiseCheckBox;
	CCvarToggleCheckButton		*m_pHudPostProcessCheckBox;
	CCvarToggleCheckButton		*m_pGodRaysCheckBox;
	CCvarToggleCheckButton		*m_pLensFlareCheckBox;

	CCvarSlider					*m_pViewRollSlider;
	vgui::TextEntry				*m_pViewRollLabel;
	CCvarSlider					*m_pZoomSensitivitySlider;
	vgui::TextEntry				*m_pZoomSensitivityLabel;
};

#endif // OPTIONS_SUB_BLACKMESA_H
