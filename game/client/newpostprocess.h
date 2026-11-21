//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's screen-space post processing (god rays, xog fog).
//
//=============================================================================//

#ifndef NEWPOSTPROCESS_H
#define NEWPOSTPROCESS_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "tier1/utlvector.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "c_newxog.h"

class IMaterial;
class IMaterialSystem;
class IMesh;
class C_Lensflare;
class C_NewXogGlobal;
class C_NewXogVolume;
struct newGodRaysDir_t;
struct newGodRaysPoint_t;
struct newGodRaysSpot_t;
class CViewSetup;

struct CNewGodRayState : public GPU_GodRayState_t
{
	CNewGodRayState()
	{
		m_flData1 = -1.0f;
	}
};

class CNewPostProcess : CAutoGameSystem
{
public:
	CNewPostProcess();
	virtual ~CNewPostProcess();

	virtual bool Init();
	virtual void PostInit();
	virtual void Shutdown();
	virtual void LevelInitPreEntity();
	virtual void LevelInitPostEntity();
	virtual void LevelShutdownPreEntity();
	virtual void LevelShutdownPostEntity();

	void AddGodRaysDir( newGodRaysDir_t *pRays );
	void RemoveGodRaysDir( newGodRaysDir_t *pRays );
	void AddGodRaysPoint( newGodRaysPoint_t *pRays );
	void RemoveGodRaysPoint( newGodRaysPoint_t *pRays );
	void AddGodRaysSpot( newGodRaysSpot_t *pRays );
	void RemoveGodRaysSpot( newGodRaysSpot_t *pRays );
	void AddLensflare( C_Lensflare *pFlare );
	void RemoveLensflare( C_Lensflare *pFlare );
	void DrawLensflares( const CViewSetup &view );

	void SetXogGlobal( C_NewXogGlobal *pXog );
	void SetXogSkyOnly( C_NewXogGlobal *pXog );
	void RemoveXogGlobal( C_NewXogGlobal *pXog );
	void RemoveXogSkyOnly( C_NewXogGlobal *pXog );
	void AddXogVolume( C_NewXogVolume *pXog );

	void ResetState();
	void ResetLevelState();
	bool InitEverything();
	void InitializeCustomRenderTargets( IMaterialSystem *pMaterialSystem );
	void ShutdownCustomRenderTargets();
	void RemoveXogVolume( C_NewXogVolume *pXog );
	void DrawXog( NewXogParams_t *pParams, const bool *pFlags, bool bOutside, float flWidth, float flHeight );
	void RenderXog( const CViewSetup &view, const bool *pFlags );
	void Render( const CViewSetup &view, const bool *pFlags );

	CUtlVectorFixedGrowable< newGodRaysDir_t *, 4 > m_GodRaysDir;		// 0xc
	CUtlVectorFixedGrowable< newGodRaysPoint_t *, 64 > m_GodRaysPoint;	// 0x34
	CUtlVectorFixedGrowable< newGodRaysSpot_t *, 64 > m_GodRaysSpot;	// 0x14c
	CUtlVectorFixedGrowable< C_Lensflare *, 4 > m_Lensflares;			// 0x264
	C_NewXogGlobal	*m_pXogGlobal;		// 0x28c
	C_NewXogGlobal	*m_pXogSkyOnly;		// 0x290
	CUtlVectorFixedGrowable< C_NewXogVolume *, 32 > m_XogVolumes;	// 0x294, count at 0x324
	bool		m_bUnknown32c;
	bool		m_bUnknown32d;
	bool		m_bUnknown32e;
	bool		m_bActive;			// 0x32f np_active
	bool		m_bUnknown330;
	bool		m_bUnknown331;
	float		m_flUnknown334;
	float		m_flUnknown338;
	CNewGodRayState m_GodRayState;			// 0x33c
	IMaterial	*m_pGRMaskMaterials[1];		// 0x464 grmask
	IMaterial	*m_pGRBlurMaterials[1];		// 0x468 grblur
	IMaterial	*m_pGRFinalMaterials[4];	// 0x46c grfinal with $LightType 0..3
	IMaterial	*m_pGRDiskMaterial;			// 0x47c __grDisk0
	IMaterial	*m_pMaterial480;
	IMaterial	*m_pMaterial484;
	IMaterial	*m_pMaterial488;
	CTextureReference m_Texture48c;
	CTextureReference m_Texture490;
	CTextureReference m_Textures494[2];
	IMesh		*m_pMeshes49c[4];
	bool		m_bUnknown4ac;
	NewXogParams_t m_XogParams;				// 0x4b0
	IMaterial	*m_pMaterials6b0[2][5];		// 0x6b0
	IMesh		*m_pMesh6d8;
	CTextureReference m_Texture6dc;
	int			m_nUnknown6e0[3];
	CTextureReference m_Texture6ec;
	CTextureReference m_Texture6f0;
	CTextureReference m_Texture6f4;
	CTextureReference m_Texture6f8;
	CTextureReference m_Texture6fc;
	CTextureReference m_Texture700;
	IMaterial	*m_pMaterials704[4];		// 0x704
	Vector		m_vecUnknown714;			// 0x714 xog volumes are sorted by distance from it
};

extern CNewPostProcess g_NewPostProcess;

#endif // NEWPOSTPROCESS_H
