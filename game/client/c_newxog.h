//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Xog (Xen fog) entities: the map-wide fog and its volumes.
//
//=============================================================================//

#ifndef C_NEWXOG_H
#define C_NEWXOG_H
#ifdef _WIN32
#pragma once
#endif

#include "c_triggers.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "mathlib/vmatrix.h"
#include "mathlib/vector4d.h"

enum XogType_t
{
	XOG_TYPE_GLOBAL = 0,
	XOG_TYPE_GLOBAL_HEIGHT,
	XOG_TYPE_SKYONLY,
	XOG_TYPE_VOLUME,
	XOG_TYPE_VOLUME_HEIGHT,
};

enum XogColorMode_t
{
	XOG_COLOR_TOP_BOTTOM = 0,
	XOG_COLOR_GRADIENT_TEXTURE,
	XOG_COLOR_GRADIENT_CUBEMAP,
};

struct NewXogParams_t
{
	int			m_nType;
	int			m_nColorMode;
	int			m_nReserved;
	int			m_bEnableVolHeight;
	Vector		m_vecCenter;
	float		m_flPad0;
	Vector		m_vecExtents;
	float		m_flPad1;
	VMatrix		m_matVolume;
	VMatrix		m_matVolumeInv;
	VMatrix		m_matView;
	VMatrix		m_matProj;
	Vector4D	m_vColorTop;
	Vector4D	m_vColorBottom;		// w: opacity offset top
	Vector4D	m_vSkyColor;
	Vector4D	m_vSkyParams;		// w: sky blend factor
	Vector4D	m_vDistParams;		// start, end, density, opacity offset bottom
	Vector4D	m_vHeightParams;	// z start, z end, colour z start, colour z end
	Vector4D	m_vNoise1Speed;		// w: noise contrast
	Vector4D	m_vNoise1Tiling;	// w: noise multiplier
	Vector4D	m_vNoise2Speed;
	Vector4D	m_vNoise2Tiling;
	Vector4D	m_vVolumeCenter;
	Vector4D	m_vVolumeParams;
	Vector4D	m_vVolumeExtents;
};

class C_NewXogGlobal : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_NewXogGlobal, C_BaseEntity );
	DECLARE_CLIENTCLASS();

	C_NewXogGlobal();
#ifdef _MSC_VER
	virtual ~C_NewXogGlobal() {}
#endif

	virtual void	Spawn( void );
	virtual void	Activate( void );
	virtual void	Release( void );
	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t type );

	int					GetXogParams( NewXogParams_t *pParams );
	CTextureReference	GetGradTexture();

	bool		m_bLEditorSelected;
	bool		m_bEnabled;
	int			m_iXogType;
	color32		m_skyColorTop;
	float		m_skyBlendFactor;
	int			m_iColorMode;
	color32		m_colorTop;
	color32		m_colorBottom;
	char		texName[256];
	CTextureReference m_GradTexture;
	float		m_distStart;
	float		m_distEnd;
	float		m_distDensity;
	float		m_opacityOffsetTop;
	float		m_opacityOffsetBottom;
	float		m_htZStart;
	float		m_htZEnd;
	float		m_htZColStart;
	float		m_htZColEnd;
	Vector		m_noise1ScrollSpeed;
	Vector		m_noise1Tiling;
	Vector		m_noise2ScrollSpeed;
	Vector		m_noise2Tiling;
	float		m_noiseContrast;
	float		m_noiseMultiplier;
	bool		m_bSceneBoundsReady;
	Vector		m_vecSceneBounds_Min;
	Vector		m_vecSceneBounds_Max;
	char		xogName[256];
	char		m_Reserved[512];	// not referenced by the retail client
};

class C_NewXogVolume : public C_BaseTrigger
{
public:
	DECLARE_CLASS( C_NewXogVolume, C_BaseTrigger );
	DECLARE_CLIENTCLASS();

	C_NewXogVolume();
#ifdef _MSC_VER
	virtual ~C_NewXogVolume() {}
#endif

	virtual void	Spawn( void );
	virtual void	Activate( void );
	virtual void	Release( void );
	virtual void	ClientThink( void );
	virtual void	OnDataChanged( DataUpdateType_t type );

	virtual bool			ShouldDraw() { return m_bEnabled; }
	virtual RenderGroup_t	GetRenderGroup() { return RENDER_GROUP_DEFERRED_LIGHTS; }
	virtual int				DrawModel( int flags ) { m_bDrawnThisFrame = true; return 0; }

	int					GetXogParams( NewXogParams_t *pParams );
	CTextureReference	GetGradTexture();

	bool		m_bLEditorSelected;
	bool		m_bEnabled;
	bool		m_bDrawnThisFrame;
	int			m_iXogType;
	int			m_iColorMode;
	color32		m_colorTop;
	color32		m_colorBottom;
	char		texName[256];
	CTextureReference m_GradTexture;
	float		m_distStart;
	float		m_distEnd;
	float		m_distDensity;
	float		m_opacityOffsetTop;
	float		m_opacityOffsetBottom;
	float		m_htZStart;
	float		m_htZEnd;
	float		m_htZColStart;
	float		m_htZColEnd;
	Vector		m_noise1ScrollSpeed;
	Vector		m_noise1Tiling;
	Vector		m_noise2ScrollSpeed;
	Vector		m_noise2Tiling;
	float		m_noiseContrast;
	float		m_noiseMultiplier;
	bool		m_bSceneBoundsReady;
	Vector		m_vecSceneBounds_Min;
	Vector		m_vecSceneBounds_Max;
	char		xogName[256];
	char		m_Reserved[512];	// not referenced by the retail client
	bool		m_bEnableVol_Height;
};

#endif // C_NEWXOG_H
