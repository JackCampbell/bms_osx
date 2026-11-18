//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's deferred lights (directional, point, spot), the light
//			spawner and the renderer settings entity.
//
//=============================================================================//

#ifndef C_NEWLIGHTS_H
#define C_NEWLIGHTS_H
#ifdef _WIN32
#pragma once
#endif

#include "materialsystem/MaterialSystemUtil.h"
#include "mathlib/vmatrix.h"

struct newLightShadowFace_t
{
	int			m_nShadowType;
	float		m_flParams[7];
	int			m_nParams[6];
	float		m_flMinusOne;
	int			m_nUnknown3c[2];
	bool		m_bFlags[4];
	int			m_nIndex;
	int			m_nUnknown4c[4];
	VMatrix		m_matShadow;
	bool		m_bNeedsUpdate;
	bool		m_bRendered;
	int			m_nUpdateCount;
	bool		m_bState[5];
};

struct newLightPoint_t
{
	virtual void Reset();

	bool		m_bActive;
	int			m_nUnknown08[3];
	float		m_flRange;
	Vector		m_vecOrigin;
	Vector		m_vecColor;
	float		m_flMaxDist;
	int			m_nUnknown34[2];
	bool		m_bFaceEnabled[6];
	newLightShadowFace_t m_Faces[6];
	bool		m_bHasCookie;
	CTextureReference m_CookieTexture;
	VMatrix		m_matCookie;
	bool		m_bUnknown494;
	Vector		m_vecUnknown498;
	Vector		m_vecUnknown4a4;
	int			m_nUnknown4b0;
	int			m_nUnknown4b4;
	bool		m_bUnknown4b8;
	bool		m_bUnknown4b9;
	bool		m_bDrawnThisFrame;
	bool		m_bUnknown4bb;
	char		m_Data[0x2c0];
};

struct newLightSpot_t
{
	virtual void Reset();

	byte		m_Unknown04[0x60];
	newLightShadowFace_t m_Face;
	byte		m_Unknown110[0x4];
	CTextureReference m_CookieTexture;
	byte		m_Unknown118[0x96];
	bool		m_bDrawnThisFrame;
	byte		m_Unknown1af[0x2c1];
};

struct newGodRaysDir_t
{
	int			m_Data[0x58 / 4];
};

struct newGodRaysPoint_t
{
	int			m_Data[0x88 / 4];
};

struct newGodRaysSpot_t
{
	int			m_Data[0x60 / 4];
};

class C_NewLightDir : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_NewLightDir, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_NewLightDir();

	virtual void	Spawn( void );
	virtual void	Release( void );
	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t type );

	bool		m_bLightEnv;
	float		m_fPushbackDist;
	bool		m_bEnableGodRays;
	float		m_fDensity;
	float		m_fWeight;
	float		m_fDecay;
	float		m_fExposure;
	float		m_fDistFactor;
	float		m_fDiskRadius;
	float		m_fDiskInnerSizePercent;
	color32		m_tColorInner;
	color32		m_tColorOuter;
	color32		m_tColorRays;
	bool		m_bUseToneMapRays;
	newGodRaysDir_t m_GodRays;
	bool		m_bBoundsReady;
	Vector		m_vecBounds_Min;
	Vector		m_vecBounds_Max;
	char		lightName[256];
};

class C_NewLightPoint : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_NewLightPoint, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_NewLightPoint();

	virtual void	Spawn( void );
	virtual void	Activate( void );
	virtual void	Release( void );
	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t type );
	virtual void	UpdateVisibility();

	virtual bool			ShouldDraw() { return m_bEnabled; }
	virtual RenderGroup_t	GetRenderGroup() { return RENDER_GROUP_COUNT; }
	virtual int				DrawModel( int flags );

	int			m_nUnknown68c;
	bool		m_bLEditorSelected;
	bool		m_bEnabled;
	int			m_iStyle;
	color32		m_tColorAmbient;
	color32		m_tColor;
	float		m_fIntensity;
	float		m_fSpecMultiplier;
	float		m_fRange;
	int			m_tLightType;
	bool		m_bHasShadow;
	int			m_tShadowLod;
	float		m_fShadowRadius;
	bool		m_bShadowFaceX;
	bool		m_bShadowFaceX_Minus;
	bool		m_bShadowFaceY;
	bool		m_bShadowFaceY_Minus;
	bool		m_bShadowFaceZ;
	bool		m_bShadowFaceZ_Minus;
	float		m_fNearZ;
	float		m_fDepthBias;
	float		m_fSlopeDepthBias;
	float		m_fNormalBias;
	bool		bTexLight;
	char		texName[256];
	bool		m_bNegLight;
	newLightPoint_t m_Light;
	int			m_bLightnGodRayMode;
	bool		m_bEnableGodRays;
	float		m_fDensity;
	float		m_fWeight;
	float		m_fDecay;
	float		m_fExposure;
	float		m_fDistFactor;
	float		m_fDiskRadius;
	color32		m_tColorInner;
	color32		m_tColorRays;
	int			m_nGodRaysType;
	float		m_fDiskInnerSizePercent;
	color32		m_tColorOuter;
	float		m_fEll_FR_ConstA;
	float		m_fEll_FR_ConstB;
	float		m_fEll_SR_ConstA;
	float		m_fEll_SR_ConstB;
	float		m_fEll_RRF_ConstA;
	float		m_fEll_RRF_ConstB;
	float		m_fRotSpeed;
	float		m_fRotPatternFreq;
	bool		m_bEnableWorldSpace;
	float		m_fAlphaDiskInner;
	float		m_fAlphaDiskOuter;
	bool		m_bUseToneMapRays;
	bool		m_bUseToneMapDisk;
	newGodRaysPoint_t m_GodRays;
	char		lightName[256];
	bool		m_bSRO_Brush;
	bool		m_bSRO_StaticProp;
	bool		m_bSRO_DynProps;
	bool		m_bSRO_Trans;
};

class C_NewLightSpot : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_NewLightSpot, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_NewLightSpot();

	virtual void	Spawn( void );
	virtual void	Release( void );
	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t type );
	virtual void	UpdateVisibility();

	virtual bool			ShouldDraw() { return m_bEnabled; }
	virtual RenderGroup_t	GetRenderGroup() { return RENDER_GROUP_COUNT; }
	virtual int				DrawModel( int flags );

	int			m_nUnknown68c;
	bool		m_bLEditorSelected;
	bool		m_bReverseDir;
	bool		m_bEnabled;
	int			m_iStyle;
	color32		m_tColorAmbient;
	color32		m_tColor;
	float		m_fIntensity;
	float		m_fSpecMultiplier;
	float		m_fRange;
	Vector		m_vecDir;
	float		phi;
	float		theta;
	float		angularFallOff;
	int			m_tLightType;
	bool		m_bHasShadow;
	int			m_tShadowLod;
	float		m_fShadowRadius;
	float		m_fNearZ;
	float		m_fDepthBias;
	float		m_fSlopeDepthBias;
	float		m_fNormalBias;
	float		m_fShadowFOV;
	bool		bTexLight;
	char		texName[256];
	int			m_nTexCookieFramesX;
	int			m_nTexCookieFramesY;
	float		m_fTexCookieFps;
	bool		bTexCookieScrollMode;
	float		m_fTexCookieScrollSpeedU;
	float		m_fTexCookieScrollSpeedV;
	bool		m_bNegLight;
	newLightSpot_t m_Light;
	int			m_bLightnGodRayMode;
	bool		m_bEnableGodRays;
	float		m_fDensity;
	float		m_fWeight;
	float		m_fDecay;
	float		m_fExposure;
	float		m_fDistFactor;
	float		m_fDiskRadius;
	color32		m_tColorInner;
	color32		m_tColorRays;
	newGodRaysSpot_t m_GodRays;
	char		lightName[256];
	bool		m_bSRO_Brush;
	bool		m_bSRO_StaticProp;
	bool		m_bSRO_DynProps;
	bool		m_bSRO_Trans;
};

#define MAX_SPAWNED_LIGHTS	256

class C_NewLightSpawner : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_NewLightSpawner, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_NewLightSpawner();

	virtual void	Spawn( void );
	virtual void	Release( void );
	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t type );

	int			m_nLightType;
	int			m_nNumLights;
	int			m_nNumLightsInRow;
	float		m_fLightRange;
	float		m_fLightIntensity;
	float		m_fRowSpacing;
	float		m_fColSpacing;
	bool		m_bRandomColor;
	color32		m_tColor;
	Vector		m_vecSpawnDir_Forward;
	Vector		m_vecSpawnDir_Right;
	newLightPoint_t *m_pLights[MAX_SPAWNED_LIGHTS];
	int			m_nLightsCreated;
};

class C_NewRendererSettings : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_NewRendererSettings, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	virtual void	Spawn( void );
	virtual void	OnDataChanged( DataUpdateType_t type );

	int			m_nNerf4Ways;
	int			m_nDisableGbufferOnSecondaryCams;
	int			m_nDisableGbufferOnRefractions;
	int			m_nDisableGbufferOnReflections;
};

#endif // C_NEWLIGHTS_H
