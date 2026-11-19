//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar G-buffer path for the skin shader, debug variant (GBSkin_debug shaders).
//
//=============================================================================

#include "BaseVSShader.h"
#include "skin_dx9_helper.h"
#include "bms_shader_convars.h"

#include "GBSkin_debug_vs30.inc"
#include "GBSkin_debug_vs30_togl.inc"
#include "GBSkin_debug_ps30.inc"
#include "GBSkin_debug_ps30_togl.inc"
#include "GBProp_Gbuffer_vs30.inc"
#include "GBSkin_GBuffer_ps30.inc"
#include "GBSkin_GBuffer_ps30_togl.inc"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"
