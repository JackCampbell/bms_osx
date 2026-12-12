// Scout compiles the Linux driver query separately from the device manager.
#ifdef BMS_LINUX_DRIVER_INFO
#define DISABLE_PROTECTED_THINGS
#include "locald3dtypes.h"
#include "shaderdevicedx8.h"

void CShaderDeviceDx8::SpewDriverInfo() const
{
	Warning( "This command is not currently supported on Linux.\n" );
}
#endif
