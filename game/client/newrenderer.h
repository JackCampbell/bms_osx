//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's deferred renderer: gbuffer lights, shadow maps and the
//			pools of code-created (dynamic) point and spot lights.
//
//=============================================================================//

#ifndef NEWRENDERER_H
#define NEWRENDERER_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "mathlib/vmatrix.h"
#include "mathlib/vector4d.h"
#include "tier1/utlvector.h"

class KeyValues;
class CViewSetup;

struct newLightShadowFace_t
{
	int			m_nShadowType;
	float		m_flParams[7];				// [4] near plane, [5] far plane, [6] FOV
	QAngle		m_angAngles;
	Vector		m_vecOrigin;
	float		m_flMinusOne;
	int			m_nUnknown3c[2];
	bool		m_bFlags[4];
	int			m_nIndex;
	Vector4D	m_vecUnknown4c;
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
	Vector		m_vecOrigin;
	float		m_flRange;
	Vector		m_vecUnknown18;
	Vector		m_vecColor;
	float		m_flMaxDist;
	int			m_nUnknown34[2];
	bool		m_bFaceEnabled[6];
	newLightShadowFace_t m_Faces[6];
	bool		m_bHasCookie;
	CTextureReference m_CookieTexture;
	VMatrix		m_matCookie;
	bool		m_bEditorSelected;
	Vector		m_vecUnknown498;
	Vector		m_vecUnknown4a4;
	int			m_nQualityLevel;	// compared with CNewRenderer's procedural light quality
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

	bool		m_bActive;
	Vector		m_vecOrigin;
	float		m_flRange;
	Vector		m_vecUnknown18;
	Vector		m_vecColor;
	float		m_flMaxDist;
	int			m_nUnknown34;
	Vector		m_vecDirection;
	float		m_flOuterAngle;		// radians
	float		m_flInnerAngle;		// radians
	float		m_flUnknown4c;
	bool		m_bUnknown50;
	int			m_nUnknown54;
	int			m_nUnknown58;
	int			m_nUnknown5c;
	int			m_nUnknown60;
	newLightShadowFace_t m_Face;
	bool		m_bHasCookie;
	CTextureReference m_CookieTexture;
	VMatrix		m_matCookie;
	int			m_nUnknown158;
	int			m_nUnknown15c;
	int			m_nUnknown160;
	float		m_flUnknown164;
	float		m_flUnknown168;
	float		m_flUnknown16c[4];
	bool		m_bUnknown17c;
	float		m_flUnknown180;
	float		m_flUnknown184;
	Vector		m_vecUnknown188;
	Vector		m_vecUnknown194;
	int			m_nQualityLevel;	// compared with CNewRenderer's procedural light quality
	bool		m_bEditorSelected;
	int			m_nUnknown1a8;
	bool		m_bUnknown1ac;
	bool		m_bUnknown1ad;
	bool		m_bDrawnThisFrame;
	bool		m_bUnknown1af;
	char		m_Data[0x2c0];
};

struct newCodeLightFade_t
{
	bool		m_bActive;
	float		m_flValue;
	float		m_flMax;
	float		m_flMin;
};

// Pool entries handed out by CNewRenderer::CreateCodePointLight/CreateCodeSpotLight.
struct newCodeLight_Point_t : public newLightPoint_t
{
	virtual void Reset();

	float		m_flDieTime;		// the renderer frees the light after this time (-1: never)
	newCodeLightFade_t m_Fades[2];
	int			m_nUnknown7a0[7];
	int			m_nLightStyle;		// from CNewRenderer::GetLightPreset
	int			m_nPoolIndex;
};

struct newCodeLight_Spot_t : public newLightSpot_t
{
	virtual void Reset();

	float		m_flDieTime;
	newCodeLightFade_t m_Fades[2];
	int			m_nUnknown494[7];
	int			m_nLightStyle;
	int			m_nPoolIndex;
};

#define NEWRENDERER_MAX_LIGHTS		512
#define NEWRENDERER_MAX_CODE_LIGHTS	256

class CNewRenderer : CAutoGameSystem
{
public:
	CNewRenderer();
	virtual ~CNewRenderer();

	virtual bool Init();
	virtual void PostInit();
	virtual void Shutdown();
	virtual void LevelInitPreEntity();
	virtual void LevelInitPostEntity();
	virtual void LevelShutdownPreEntity();
	virtual void LevelShutdownPostEntity();

	// Renderer settings entity (C_NewRendererSettings)
	void SetNerf4Ways( bool bEnable );
	void SetDisableGbufferOnSecondaryCams( bool bEnable );
	void SetDisableGbufferOnRefractions( bool bEnable );
	void SetDisableGbufferOnReflections( bool bEnable );

	// Map light entities (C_NewLightPoint, C_NewLightSpot)
	void RemovePointLight( newLightPoint_t *pLight );
	void RemoveSpotLight( newLightSpot_t *pLight );

	// Code-created (dynamic) lights. Create returns NULL when procedural lights are off, the
	// quality level is above the current setting or the pool is empty; Free returns the entry
	// to the pool.
	newCodeLight_Point_t *CreateCodePointLight( int nQualityLevel );
	void	AddCodeLight( newLightPoint_t *pLight );
	void	RemoveCodeLight( newLightPoint_t *pLight );
	void	FreeCodePointLight( newCodeLight_Point_t *pLight );

	newCodeLight_Spot_t *CreateCodeSpotLight( int nQualityLevel );
	void	AddCodeSpotLight( newLightSpot_t *pLight );
	void	RemoveCodeSpotLight( newLightSpot_t *pLight );
	void	FreeCodeSpotLight( newCodeLight_Spot_t *pLight );

	// Named light presets (color, intensity, light style) from a KeyValues file.
	void	GetLightPreset( const char *pszName, color32 *pColor, float *pIntensity, int *pStyle );

	// Light editor: spheres around the selected lights and xog volumes
	void	DrawEditorSelection( const CViewSetup &view, bool bDraw, int nPass );

private:
	byte		m_Unknown00c[0x401];
	bool		m_bProceduralLights;			// 0x40d
	int			m_nProceduralLightQuality;		// 0x410
	byte		m_Unknown414[0x10c4];
	CUtlVectorFixed< newLightPoint_t *, NEWRENDERER_MAX_LIGHTS > m_PointLights;			// 0x14d8, map lights
	byte		m_Unknown1ce0[0x6040];
	CUtlVectorFixed< newLightSpot_t *, NEWRENDERER_MAX_CODE_LIGHTS > m_SpotLights;		// 0x7d20
	byte		m_Unknown8128[0x6040];
	CUtlVectorFixed< newLightPoint_t *, NEWRENDERER_MAX_CODE_LIGHTS > m_PointLightLists[3];	// 0xe168
	CUtlVectorFixed< int, NEWRENDERER_MAX_CODE_LIGHTS > m_FreeCodePointLights;			// 0xed80
	newCodeLight_Point_t m_CodePointLights[NEWRENDERER_MAX_CODE_LIGHTS];					// 0xf188
	CUtlVectorFixed< newLightSpot_t *, NEWRENDERER_MAX_CODE_LIGHTS > m_SpotLightLists[3];	// 0x8b588
	CUtlVectorFixed< int, NEWRENDERER_MAX_CODE_LIGHTS > m_FreeCodeSpotLights;			// 0x8c1a0
	newCodeLight_Spot_t m_CodeSpotLights[NEWRENDERER_MAX_CODE_LIGHTS];					// 0x8c5a8
	byte		m_Unknownd7da8[0xe78];
	KeyValues	*m_pLightPresets;				// 0xd8c20
	byte		m_Unknownd8c24[0x60];
};

extern CNewRenderer g_NewRenderer;

#endif // NEWRENDERER_H
