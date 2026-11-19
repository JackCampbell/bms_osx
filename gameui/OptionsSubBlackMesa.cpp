//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa gameplay and effects options, part of OptionsDialog
//
//===========================================================================//

#include "OptionsSubBlackMesa.h"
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

COptionsSubBlackMesa::COptionsSubBlackMesa( vgui::Panel *parent, const char *name ) : PropertyPage( parent, name )
{
	m_pAlwaysRunCheckBox = new CCvarToggleCheckButton( this, "AlwaysRunCheckBox", "#GameUIAlwaysRun", "sv_always_run" );
	m_pHoundeyeTinnitusCheckBox = new CCvarToggleCheckButton( this, "HoundeyeTinnitusCheckBox", "#GameUIEnableHoundeyeTinnitus", "sv_houndeye_tinnitus" );
	m_pAutoCrouchJumpCheckBox = new CCvarToggleCheckButton( this, "AutoCrouchJumpCheckBox", "#GameUICrouchJump", "cl_auto_crouch_jump" );
	m_pFastSwitchCheckBox = new CCvarToggleCheckButton( this, "FastSwitchCheckBox", "#GameUIFastSwitch", "hud_fastswitch" );
	m_pIronSightClassicCheckBox = new CCvarToggleCheckButton( this, "IronSightClassicCheckBox", "#GameUIIronSightClassic", "cl_ironsight_classic" );
	m_pIronSightStickyCheckBox = new CCvarToggleCheckButton( this, "IronSightStickyCheckBox", "#GameUIIronSightSticky", "sv_ironsight_sticky" );
	m_pGluonBurnTrailCheckBox = new CCvarToggleCheckButton( this, "GluonBurnTrailCheckBox", "#GameUIGluonBurnTrail", "cl_gluon_burn_trail" );
	m_pChromaticCheckBox = new CCvarToggleCheckButton( this, "ChromaticCheckBox", "#GameUIChromatic", "mat_chromatic_damage_enable" );
	m_pNoiseCheckBox = new CCvarToggleCheckButton( this, "NoiseCheckBox", "#GameUINoise", "mat_geiger_noise_enable" );
	m_pHudPostProcessCheckBox = new CCvarToggleCheckButton( this, "HudPostCheckBox", "#GameUIHudPostProcess", "hud_postprocess" );
	m_pGodRaysCheckBox = new CCvarToggleCheckButton( this, "GodRaysCheckBox", "#GameUIGodRays", "np_gr_quality" );
	m_pLensFlareCheckBox = new CCvarToggleCheckButton( this, "LensFlareCheckBox", "#GameUILensFlare", "bms_lf_enabled" );

	m_pViewRollLabel = new TextEntry( this, "ViewRollSliderLabel" );
	m_pViewRollSlider = new CCvarSlider( this, "ViewRollSlider", "#GameUIViewRoll", 0.0f, 3.5f, "cl_view_roll" );

	m_pZoomSensitivitySlider = new CCvarSlider( this, "ZoomSensitivitySlider", "#GameUIZoomSensitivity", 0.0f, 2.0f, "zoom_sensitivity_ratio" );
	m_pZoomSensitivityLabel = new TextEntry( this, "ZoomSensitivitySliderValueLabel" );
}

COptionsSubBlackMesa::~COptionsSubBlackMesa()
{
}

void COptionsSubBlackMesa::OnApplyChanges()
{
	m_pAlwaysRunCheckBox->ApplyChanges();
	m_pHoundeyeTinnitusCheckBox->ApplyChanges();
	m_pFastSwitchCheckBox->ApplyChanges();
	m_pAutoCrouchJumpCheckBox->ApplyChanges();
	m_pIronSightClassicCheckBox->ApplyChanges();
	m_pIronSightStickyCheckBox->ApplyChanges();
	m_pViewRollSlider->ApplyChanges();
	m_pZoomSensitivitySlider->ApplyChanges();
	m_pGluonBurnTrailCheckBox->ApplyChanges();
	m_pChromaticCheckBox->ApplyChanges();
	m_pNoiseCheckBox->ApplyChanges();
	m_pHudPostProcessCheckBox->ApplyChanges();
	m_pGodRaysCheckBox->ApplyChanges();
	m_pLensFlareCheckBox->ApplyChanges();
}

void COptionsSubBlackMesa::OnPropagateKeyboardAdvancedOptions( Panel *panel )
{
	m_pFastSwitchCheckBox->Reset();
}

void COptionsSubBlackMesa::OnResetData()
{
	m_pAlwaysRunCheckBox->Reset();
	m_pHoundeyeTinnitusCheckBox->Reset();
	m_pFastSwitchCheckBox->Reset();
	m_pAutoCrouchJumpCheckBox->Reset();
	m_pIronSightClassicCheckBox->Reset();
	m_pIronSightStickyCheckBox->Reset();
	m_pViewRollSlider->Reset();
	m_pZoomSensitivitySlider->Reset();
	m_pGluonBurnTrailCheckBox->Reset();
	m_pChromaticCheckBox->Reset();
	m_pNoiseCheckBox->Reset();
	m_pHudPostProcessCheckBox->Reset();
	m_pGodRaysCheckBox->Reset();
	m_pLensFlareCheckBox->Reset();
}

void COptionsSubBlackMesa::OnTextChanged( Panel *panel )
{
	if ( panel == m_pViewRollLabel )
	{
		char buf[64];
		m_pViewRollLabel->GetText( buf, 64 );

		float fValue = V_atof( buf );
		if ( fValue >= 1.0f )
		{
			m_pViewRollSlider->SetSliderValue( fValue );
			PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
		}
	}
	else if ( panel == m_pZoomSensitivityLabel )
	{
		char buf[64];
		m_pZoomSensitivityLabel->GetText( buf, 64 );

		float fValue = V_atof( buf );
		fValue = MAX( MIN( fValue, 2.0f ), 0.0f );
		m_pZoomSensitivitySlider->SetSliderValue( fValue );
		PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
	}
	else
	{
		OnControlModified( panel );
	}
}

void COptionsSubBlackMesa::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "Resource/OptionsSubBlackMesa.res" );

	m_pViewRollLabel->AddActionSignalTarget( this );
	m_pZoomSensitivityLabel->AddActionSignalTarget( this );

	UpdateViewRollLabel();
	UpdateZoomSensitivityLabel();
}

void COptionsSubBlackMesa::OnControlModified( Panel *panel )
{
	PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );

	if ( panel == m_pViewRollSlider && m_pViewRollSlider->HasBeenModified() )
	{
		UpdateViewRollLabel();
	}

	if ( panel == m_pZoomSensitivitySlider && m_pZoomSensitivitySlider->HasBeenModified() )
	{
		UpdateZoomSensitivityLabel();
	}
}

void COptionsSubBlackMesa::UpdateViewRollLabel()
{
	char buf[64];
	Q_snprintf( buf, sizeof( buf ), " %.1f", m_pViewRollSlider->GetSliderValue() );
	m_pViewRollLabel->SetText( buf );
}

void COptionsSubBlackMesa::UpdateZoomSensitivityLabel()
{
	char buf[64];
	Q_snprintf( buf, sizeof( buf ), " %.1f", m_pZoomSensitivitySlider->GetSliderValue() );
	m_pZoomSensitivityLabel->SetText( buf );
}
