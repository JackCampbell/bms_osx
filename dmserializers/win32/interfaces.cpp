#include "tier1/interface.h"
#include "dmserializers/idmserializers.h"

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CDmSerializers, IDmSerializers, DMSERIALIZERS_INTERFACE_VERSION, *g_pDmSerializers );
