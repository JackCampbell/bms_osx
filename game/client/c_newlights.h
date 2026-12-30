//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The client half of Black Mesa's light entities (see newlights.cpp on the server for the
//			keyvalues): directional, point, spot, the light
//			spawner and the renderer settings entity.
//
//=============================================================================//

#ifndef C_NEWLIGHTS_H
#define C_NEWLIGHTS_H
#ifdef _WIN32
#pragma once
#endif

#include "newrenderer.h"

struct newGodRaysDir_t
{
	newGodRaysDir_t()
	{
		m_bActive = false;
		m_vecDirection.Init( 0.0f, 0.0f, 0.0f );
		m_flDensity = 1.0f;
		m_flWeight = 1.0f;
		m_flDecay = 1.0f;
		m_flExposure = 2.5f;
		m_flDistFactor = 1.0f;
		m_flDiskRadius = 0.02f;
		m_flDiskInnerSizePercent = 0.8f;
		m_vecColorInner.Init( 0.6f, 0.8f, 1.0f );
		m_vecColorOuter.Init( 1.0f, 1.0f, 0.6f );
		m_vecColorRays.Init( 0.6f, 0.8f, 1.0f );
		m_bUseToneMapRays = true;
		m_pOwner = NULL;
	}

	bool		m_bActive;
	Vector		m_vecDirection;
	float		m_flDensity;
	float		m_flWeight;
	float		m_flDecay;
	float		m_flExposure;
	float		m_flDistFactor;
	float		m_flDiskRadius;
	float		m_flDiskInnerSizePercent;
	Vector		m_vecColorInner;
	Vector		m_vecColorOuter;
	Vector		m_vecColorRays;
	bool		m_bUseToneMapRays;
	C_BaseEntity *m_pOwner;
};

struct newGodRaysPoint_t
{
	newGodRaysPoint_t()
	{
		m_bActive = false;
		m_vecOrigin.Init( 0.0f, 0.0f, 0.0f );
		m_flDensity = 1.0f;
		m_flWeight = 1.0f;
		m_flDecay = 1.0f;
		m_flExposure = 2.5f;
		m_flDistFactor = 1.0f;
		m_flDiskRadius = 0.02f;
		m_vecColorInner.Init( 0.6f, 0.8f, 1.0f );
		m_vecColorRays.Init( 0.6f, 0.8f, 1.0f );
		m_nGodRaysType = 0;
		m_flDiskInnerSizePercent = 1.0f;
		m_vecColorOuter.Init( 1.0f, 1.0f, 0.6f );
		m_pOwner = NULL;
		m_bEnableWorldSpace = false;
		m_flAlphaDiskInner = 1.0f;
		m_flAlphaDiskOuter = 1.0f;
		m_bUseToneMapRays = true;
		m_bUseToneMapDisk = true;
	}

	bool		m_bActive;
	Vector		m_vecOrigin;
	float		m_flDensity;
	float		m_flWeight;
	float		m_flDecay;
	float		m_flExposure;
	float		m_flDistFactor;
	float		m_flDiskRadius;
	Vector		m_vecColorInner;
	Vector		m_vecColorRays;
	int			m_nGodRaysType;
	float		m_flDiskInnerSizePercent;
	Vector		m_vecColorOuter;
	float		m_flEll_FR_ConstA;
	float		m_flEll_FR_ConstB;
	float		m_flEll_SR_ConstA;
	float		m_flEll_SR_ConstB;
	float		m_flEll_RRF_ConstA;
	float		m_flEll_RRF_ConstB;
	float		m_flRotSpeed;
	float		m_flRotPatternFreq;
	bool		m_bEnableWorldSpace;
	float		m_flAlphaDiskInner;
	float		m_flAlphaDiskOuter;
	bool		m_bUseToneMapRays;
	bool		m_bUseToneMapDisk;
	C_BaseEntity *m_pOwner;
};

// God rays of spot lights don't exist in the game: the server never sends these settings and nothing
// draws them.
struct newGodRaysSpot_t
{
	newGodRaysSpot_t()
	{
		m_bActive = false;
		m_vecOrigin.Init( 0.0f, 0.0f, 0.0f );
		m_vecDirection.Init( 0.0f, 0.0f, 0.0f );
		m_flDensity = 1.0f;
		m_flWeight = 1.0f;
		m_flDecay = 1.0f;
		m_flExposure = 2.5f;
		m_flDistFactor = 1.0f;
		m_flDiskRadius = 0.02f;
		m_flUnknown34 = 0.8f;
		m_vecColorInner.Init( 0.6f, 0.8f, 1.0f );
		m_vecColorOuter.Init( 1.0f, 1.0f, 0.6f );
		m_vecColorRays.Init( 0.6f, 0.8f, 1.0f );
		m_pOwner = NULL;
	}

	bool		m_bActive;
	Vector		m_vecOrigin;
	Vector		m_vecDirection;
	float		m_flDensity;
	float		m_flWeight;
	float		m_flDecay;
	float		m_flExposure;
	float		m_flDistFactor;
	float		m_flDiskRadius;
	float		m_flUnknown34;
	Vector		m_vecColorInner;
	Vector		m_vecColorOuter;
	Vector		m_vecColorRays;
	C_BaseEntity *m_pOwner;
};

class C_NewLightDir : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_NewLightDir, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_NewLightDir();

	virtual ~C_NewLightDir() {}

	virtual void	Spawn( void );
	virtual void	Release( void );
	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t type );

	void		UpdateGodRays( void );
	void		UpdateGodRaysInline( void );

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
#ifdef _MSC_VER
	virtual ~C_NewLightPoint() {}
#endif

	virtual void	Spawn( void );
	virtual void	Activate( void );
	virtual void	Release( void );
	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t type );
	virtual void	UpdateVisibility();

	virtual bool			ShouldDraw() { return m_bEnabled; }
	virtual RenderGroup_t	GetRenderGroup() { return RENDER_GROUP_DEFERRED_LIGHTS; }
	virtual int				DrawModel( int flags );

	void		SetupCookieTexture( void );
	void		SetupCookieTextureInline( void );
	void		UpdateLight( void );
	void		UpdateGodRays( void );

	int			m_nUnknown68c;							// what ClientThink updates every frame: 0 nothing, 1 style only, 2 light, 3 god rays, 4 both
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
#ifdef _MSC_VER
	virtual ~C_NewLightSpot() {}
#endif

	virtual void	Spawn( void );
	virtual void	Release( void );
	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t type );
	virtual void	UpdateVisibility();

	virtual bool			ShouldDraw() { return m_bEnabled; }
	virtual RenderGroup_t	GetRenderGroup() { return RENDER_GROUP_DEFERRED_LIGHTS; }
	virtual int				DrawModel( int flags );

	void		SetupCookieTexture( void );
	void		UpdateLight( void );
	void		UpdateGodRays( void );

	int			m_nUnknown68c;							// same values as in C_NewLightPoint; 3 does nothing here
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

	virtual ~C_NewLightSpawner() {}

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
	newCodeLight_Point_t *m_pLights[MAX_SPAWNED_LIGHTS];
	// Lights made in the last batch, not in total. With NumLights above 100 the spawner never gets done: it
	// keeps making more lights every frame until the pool of 256 code lights is empty.
	int			m_nLightsCreated;
};

class C_NewRendererSettings : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_NewRendererSettings, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_NewRendererSettings();

	virtual ~C_NewRendererSettings() {}

	virtual void	Spawn( void );
	virtual void	OnDataChanged( DataUpdateType_t type );

	int			m_nNerf4Ways;
	int			m_nDisableGbufferOnSecondaryCams;
	int			m_nDisableGbufferOnRefractions;
	int			m_nDisableGbufferOnReflections;
};

#ifdef PLATFORM_64BITS
static_assert( offsetof( C_NewLightPoint, lightName ) != 0x1040, "i386 point lightName overlay" );
static_assert( offsetof( C_NewLightSpot, lightName ) != 0xd00, "i386 spot lightName overlay" );
#endif

#endif // C_NEWLIGHTS_H
