#include "tier1/interface.h"
#include "datamodel/idatamodel.h"

EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CDataModel, IDataModel, VDATAMODEL_INTERFACE_VERSION, *g_pDataModel );
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CDmElementFramework, IDmElementFramework, VDMELEMENTFRAMEWORK_VERSION, *g_pDmElementFramework );
