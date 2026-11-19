//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Hardware occlusion queries for bounding boxes (OcclusionTracker001, client.so)
//
//=============================================================================//

#ifndef IOCCLUSIONTRACKER_H
#define IOCCLUSIONTRACKER_H
#ifdef _WIN32
#pragma once
#endif

#include "appframework/IAppSystem.h"

class VPlane;
class Vector;

#define OCCLUSIONTRACKER_INTERFACE_VERSION "OcclusionTracker001"

abstract_class IOcclusionTracker : public IAppSystem
{
public:
	virtual ~IOcclusionTracker() {}

	virtual void LevelInit() = 0;
	virtual void LevelShutdown() = 0;
	virtual void BeginView( short nViewType, int nViewId, const VPlane &plane, bool bAllowNewQueries ) = 0;
	virtual void EndView() = 0;
	virtual bool IsBoxVisible( short nType, int nId, const Vector &mins, const Vector &maxs ) = 0;
};

#endif // IOCCLUSIONTRACKER_H
