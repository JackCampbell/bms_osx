//========= Copyright Valve Corporation, All rights reserved. ============//

#ifndef RECVPROXY_COLOR_H
#define RECVPROXY_COLOR_H

#include "dt_recv.h"

// Inverse of SendProxy_Color32ToInt32. The destination may be unaligned.
void RecvProxy_Int32ToColor32( const CRecvProxyData *pData, void *pStruct, void *pOut );

#endif
