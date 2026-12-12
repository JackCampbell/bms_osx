//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//=============================================================================//

// main precompiled header for client files

#include "platform.h"
#include "basetypes.h"
#include "tier0/vprof.h"
#include "tier0/icommandline.h"
#include "tier1/tier1.h"
#include "tier1/utlbuffer.h"
#include "tier1/utlsymbol.h"
#include "mathlib/mathlib.h"
#include "tier1/fmtstr.h"
#include "tier1/convar.h"

#ifdef BMS_WIN32
// VC12 lays out the client DLL globals in first declaration order.
extern bool g_bClientGameDLLGreaterThanV13;
extern bool g_bClientLeafSystemV1;
extern CreateInterfaceFn g_ClientFactory;
extern CSysModule *g_ClientDLLModule;
extern class IClientVirtualReality *g_pClientVR;
extern class ClientClass *g_pClientClassHead;
extern class IPrediction *g_pClientSidePrediction;
extern class IClientEntityList *entitylist;
extern class IOcclusionTracker *g_pOcclusionTracker;
extern class ICenterPrint *centerprint;
extern class IBaseClientDLL *g_ClientDLL;
extern class IClientLeafSystemEngine *clientleafsystem;
extern class IClientReplay *g_pClientReplay;
extern class IClientRenderTargets *g_pClientRenderTargets;
extern class IWorkshopImporter *g_pWorkshopImporter;

extern char g_minidumpinfo[4096];
extern struct PAGED_POOL_INFO_t g_pagedpoolinfo;
extern bool cl_takesnapshot;
#endif

#include "common.h"
#include "qlimits.h"
#include "iprediction.h"
#include "icliententitylist.h"

#include "sysexternal.h"
#include "cmd.h"
#include "protocol.h"
#include "render.h"
#include "screen.h"

#include "appframework/ilaunchermgr.h"

#include "gl_shader.h"

#include "cdll_engine_int.h"
#include "client_class.h"
#include "client.h"
#include "cl_main.h"
#include "cl_pred.h"

#include "con_nprint.h"
#include "debugoverlay.h"
#include "demo.h"
#include "host_state.h"
#include "host.h"
#include "filesystem.h"
#include "filesystem_engine.h"
#include "proto_version.h"
#include "sys.h"

//#ifndef SWDS            these are all fine under linux now afaik

#include "vgui_basepanel.h"
#include "vgui_baseui_interface.h"
#include "vgui/IVGui.h"
#include <vgui/IInput.h>
#include <vgui/ILocalize.h>
#include <vgui/IPanel.h>
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui_controls/Controls.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/TextEntry.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/ComboBox.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/FileOpenDialog.h"
#include "vgui_controls/ScrollBar.h"
#include "vgui_controls/TreeView.h"
//#endif
