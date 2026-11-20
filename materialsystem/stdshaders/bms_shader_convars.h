//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Crowbar shader quality ConVars (4-way blend, G-buffer pass, POM)
//
//=============================================================================

#ifndef BMS_SHADER_CONVARS_H
#define BMS_SHADER_CONVARS_H
#ifdef _WIN32
#pragma once
#endif

#include "convar.h"

static ConVar r_4way_use_fast_normals( "r_4way_use_fast_normals", "1", FCVAR_ARCHIVE, "this might fuck up ssbumps for lightmaps" );
static ConVar r_4way_minimal_mode( "r_4way_minimal_mode", "0", FCVAR_ARCHIVE, "0:OFF 1:MinimalGbuffer 2:Minimal Gbuffer and MainPass 4way minimal mode" );
static ConVar r_4way_force_single_bump( "r_4way_force_single_bump", "0", FCVAR_MATERIAL_THREAD_MASK, "r_4way_force_single_bump" );
static ConVar r_4way_use_fast_normals_override( "r_4way_use_fast_normals_override", "-1", 0, "-1: Auto (Respects Video Options) 0: Disable 1: Enable. Any changes will force a mat_reload. This might fuck up ssbumps for lightmaps" );
static ConVar r_4way_minimal_mode_override( "r_4way_minimal_mode_override", "-1", 0, "-1: Auto (Respects Video Options) 0:OFF 1:MinimalGbuffer 2:Minimal Gbuffer and MainPass 4way minimal mode. Any changes will force a mat_reload." );
static ConVar r_brush_gbpass_disable_colomodulation( "r_brush_gbpass_disable_colomodulation", "0", 0, "Disabling Color modulation during gbuffer pass fixes the alpha tested materials in interloperA" );
static ConVar r_pom_enabled( "r_pom_enabled", "1", FCVAR_ARCHIVE | FCVAR_MATERIAL_THREAD_MASK, "Toggles Parallax Occlusion Mapping (0: Off, 1: On). Adds simulated 3D depth and self-shadowing to textures via heightmaps." );
static ConVar mat_perf_test_shader( "mat_perf_test_shader", "0", FCVAR_MATERIAL_THREAD_MASK, "0:OFF 1:MinimalMode 2:1px-Textures 3:1px-Texture on minimal 4:TexuredPolys" );

#endif // BMS_SHADER_CONVARS_H
