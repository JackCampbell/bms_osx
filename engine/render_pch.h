//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//=============================================================================//

// main precompiled header for client rendering code

#include "const.h"
#include "utlsymbol.h"
#include "materialsystem/imesh.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "materialsystem/materialsystem_config.h"

#include "convar.h"
#ifdef BMS_WIN32
// VC12 orders the material pointers before the light style arrays and
// the BSP data maps before the model loader pointer.
#include "bspfile.h"
extern const MaterialSystem_Config_t *g_pMaterialSystemConfig;
extern IMaterial *g_materialEmpty;
extern int g_nMapLoadCount;
class IWorldRenderList;
class IBrushSurface;
class ISpatialQuery;
extern class IEngineSpatialQuery *g_pToolBSPTree;
extern bool scr_disabled_for_loading;
extern bool scr_initialized;
#endif
#include "gl_model.h"
#include "r_local.h"
#include "gl_shader.h"
#include "cmodel_engine.h"
#include "gl_model_private.h"
#include "gl_cvars.h"
#include "gl_lightmap.h"
#include "gl_matsysiface.h"
#include "gl_rmain.h"
#include "gl_rsurf.h"
#include "gl_matsysiface.h"
#include "render.h"
#include "view.h"
#include "worldsize.h"
#include "sysexternal.h"
