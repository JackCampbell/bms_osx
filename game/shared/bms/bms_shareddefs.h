//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa shared definitions and helpers.
//
//=============================================================================//

#ifndef BMS_SHAREDDEFS_H
#define BMS_SHAREDDEFS_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
class C_BaseAnimating;
#define CBaseAnimating C_BaseAnimating
#else
class CBaseAnimating;
#endif

bool GetBoneMergePosition( CBaseAnimating *pEntity, Vector *pOrigin, QAngle *pAngles, CBaseAnimating *pFollow );

#endif // BMS_SHAREDDEFS_H
