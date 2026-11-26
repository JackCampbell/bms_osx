//========= Black Mesa macOS port =============================================//
//
// Purpose: sourcevr.dylib imports VR_Init and VR_Shutdown from libopenvr_api,
//			and the launcher always loads sourcevr. No OpenVR runtime library
//			exists for Apple silicon, so forward both calls to a
//			libopenvr_api.dylib found at run time. Without one, VR_Init reports
//			a missing installation, as on a machine without SteamVR.
//
//=============================================================================//

#include <dlfcn.h>
#include "openvr/openvr.h"

// MACOS-TODO(int13): link a native libopenvr_api if one is ever supplied.

static void *OpenVRLibrary()
{
	static void *s_pLibrary = dlopen( "libopenvr_api.dylib", RTLD_NOW | RTLD_LOCAL );
	return s_pLibrary;
}

namespace vr
{

extern "C" IVRSystem *VR_Init( HmdError *peError )
{
	typedef IVRSystem *( *VRInitFn )( HmdError * );
	VRInitFn pfnInit = OpenVRLibrary() ? (VRInitFn)dlsym( OpenVRLibrary(), "VR_Init" ) : 0;
	if ( pfnInit )
		return pfnInit( peError );

	if ( peError )
		*peError = HmdError_Init_InstallationNotFound;
	return 0;
}

extern "C" void VR_Shutdown()
{
	typedef void ( *VRShutdownFn )();
	VRShutdownFn pfnShutdown = OpenVRLibrary() ? (VRShutdownFn)dlsym( OpenVRLibrary(), "VR_Shutdown" ) : 0;
	if ( pfnShutdown )
		pfnShutdown();
}

}
