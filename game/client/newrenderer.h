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
class C_BaseEntity;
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
	newLightPoint_t() { Reset(); }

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
	C_BaseEntity *m_pOwner;
	bool		m_bUnknown4b8;
	bool		m_bUnknown4b9;
	bool		m_bDrawnThisFrame;
	bool		m_bUnknown4bb;
	char		m_Data[0x2c0];
};

struct newLightSpot_t
{
	newLightSpot_t() { Reset(); }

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
	int			m_nCookieFrames;
	int			m_nCookieFramesX;
	int			m_nCookieFramesY;
	float		m_flCookieFrameU;
	float		m_flCookieFrameV;
	float		m_flUnknown16c;
	float		m_flUnknown170;
	float		m_flCookieFps;
	float		m_flUnknown178;
	bool		m_bCookieScrollMode;
	float		m_flCookieScrollSpeedU;
	float		m_flCookieScrollSpeedV;
	Vector		m_vecUnknown188;
	Vector		m_vecUnknown194;
	int			m_nQualityLevel;	// compared with CNewRenderer's procedural light quality
	bool		m_bEditorSelected;
	C_BaseEntity *m_pOwner;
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

inline void newLightPoint_t::Reset()
{
	m_bActive = false;
	m_vecOrigin.Init( 0.0f, 0.0f, 0.0f );
	m_flRange = 1000.0f;
	m_vecUnknown18.Init( 0.0f, 0.0f, 0.0f );
	m_vecColor.Init( 1.0f, 1.0f, 1.0f );
	m_flMaxDist = FLT_MAX;
	m_nUnknown34[0] = 0;
	m_nUnknown34[1] = 0;

	for ( int i = 0; i < 6; i++ )
	{
		m_bFaceEnabled[i] = false;

		newLightShadowFace_t &face = m_Faces[i];
		face.m_nShadowType = 0;
		face.m_flParams[0] = 0.0f;
		face.m_flParams[1] = 0.0002f;
		face.m_flParams[2] = 2.0f;
		face.m_flParams[3] = 1.0f;
		face.m_flParams[4] = 0.0f;
		face.m_flParams[5] = 0.1f;
		face.m_flParams[6] = 90.0f;
		face.m_angAngles.Init();
		face.m_vecOrigin.Init();
		face.m_flMinusOne = -1.0f;
		face.m_nIndex = -1;
		face.m_vecUnknown4c.Init();
		MatrixSetIdentity( face.m_matShadow );
		face.m_bNeedsUpdate = false;
		face.m_bRendered = false;
		face.m_nUpdateCount = 100;
		face.m_bState[0] = false;
		face.m_bState[1] = false;
		face.m_bState[2] = false;
		face.m_bState[3] = false;
		face.m_bState[4] = false;
		face.m_bFlags[0] = true;
		face.m_bFlags[1] = true;
		face.m_bFlags[2] = true;
		face.m_bFlags[3] = true;
	}

	m_bHasCookie = false;
	m_CookieTexture.Shutdown( false );
	MatrixSetIdentity( m_matCookie );
	m_bEditorSelected = false;
	m_nQualityLevel = 1;
	m_bUnknown4b8 = false;
	m_bUnknown4b9 = false;
	memset( m_Data, 0, sizeof( m_Data ) );
	m_vecUnknown4a4 = vec3_origin;
	m_vecUnknown498 = vec3_origin;
	m_bDrawnThisFrame = false;
}

inline void newLightSpot_t::Reset()
{
	m_bActive = false;
	m_vecOrigin.Init( 0.0f, 0.0f, 0.0f );
	m_flRange = 1000.0f;
	m_vecUnknown18.Init( 0.0f, 0.0f, 0.0f );
	m_vecColor.Init( 1.0f, 1.0f, 1.0f );
	m_flMaxDist = FLT_MAX;
	m_nUnknown34 = 0;
	m_vecDirection = vec3_origin;
	m_flOuterAngle = DEG2RAD( 60.0f );
	m_flInnerAngle = DEG2RAD( 15.0f );
	m_flUnknown4c = 2.0f;
	m_bUnknown50 = false;
	m_nUnknown58 = 0;
	m_nUnknown54 = 0;
	m_nUnknown5c = 0;
	m_nUnknown60 = 0;

	newLightShadowFace_t &face = m_Face;
	face.m_nShadowType = 0;
	face.m_flParams[0] = 0.0f;
	face.m_flParams[1] = 0.0002f;
	face.m_flParams[2] = 2.0f;
	face.m_flParams[3] = 1.0f;
	face.m_flParams[4] = 0.0f;
	face.m_flParams[5] = 0.1f;
	face.m_flParams[6] = 90.0f;
	face.m_angAngles.Init();
	face.m_vecOrigin.Init();
	face.m_flMinusOne = -1.0f;
	face.m_nIndex = -1;
	face.m_vecUnknown4c.Init();
	MatrixSetIdentity( face.m_matShadow );
	face.m_bNeedsUpdate = false;
	face.m_bRendered = false;
	face.m_nUpdateCount = 100;
	face.m_bState[0] = false;
	face.m_bState[1] = false;
	face.m_bState[2] = false;
	face.m_bState[3] = false;
	face.m_bState[4] = false;
	face.m_bFlags[0] = true;
	face.m_bFlags[1] = true;
	face.m_bFlags[2] = true;
	face.m_bFlags[3] = true;

	m_bHasCookie = false;
	m_CookieTexture.Shutdown( false );
	MatrixSetIdentity( m_matCookie );
	m_nCookieFrames = 1;
	m_nCookieFramesX = 0;
	m_nCookieFramesY = 0;
	m_flCookieFrameU = 1.0f;
	m_flCookieFrameV = 1.0f;
	m_flUnknown16c = 0.0f;
	m_flUnknown170 = 0.0f;
	m_flCookieFps = 0.0f;
	m_flUnknown178 = 0.0f;
	m_bCookieScrollMode = false;
	m_flCookieScrollSpeedU = 0.0f;
	m_flCookieScrollSpeedV = 1.0f;
	m_bEditorSelected = false;
	m_nQualityLevel = 1;
	m_bUnknown1ac = false;
	m_bUnknown1ad = false;
	memset( m_Data, 0, sizeof( m_Data ) );
	m_vecUnknown194 = vec3_origin;
	m_vecUnknown188 = vec3_origin;
	m_bDrawnThisFrame = false;
}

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

	// Console commands
	void PrintInfo();

	// Renderer settings entity (C_NewRendererSettings)
	void SetNerf4Ways( bool bEnable );
	void SetDisableGbufferOnSecondaryCams( bool bEnable );
	void SetDisableGbufferOnRefractions( bool bEnable );
	void SetDisableGbufferOnReflections( bool bEnable );

	// The directional light and its light_environment proxy (one of each)
	void SetLightEnvProxy( C_BaseEntity *pEntity );
	void SetDirLight( C_BaseEntity *pEntity );
	void RemoveLightEnvProxy( C_BaseEntity *pEntity );
	void RemoveDirLight( C_BaseEntity *pEntity );

	// Map light entities (C_NewLightPoint, C_NewLightSpot)
	void AddPointLight( newLightPoint_t *pLight );
	void RemovePointLight( newLightPoint_t *pLight );
	void AddSpotLight( newLightSpot_t *pLight );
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

	// Light style brightness (0..2) at the current time; the debug variant honours nr_debug_force_lightstyle_custom_string for styles above 12
	static float GetLightStyleValue( int nStyle );
	static float GetDebugLightStyleValue( int nStyle );

	// Light editor: spheres around the selected lights and xog volumes
	void	DrawEditorSelection( const CViewSetup &view, bool bDraw, int nPass );

private:
	int			m_nNerf4Ways;					// 0xc
	int			m_nGbufferOnSecondaryCams;		// 0x10
	int			m_nGbufferOnRefractions;		// 0x14
	int			m_nGbufferOnReflections;		// 0x18
	byte		m_Unknown01c[0x3f1];
	bool		m_bProceduralLights;			// 0x40d
	int			m_nProceduralLightQuality;		// 0x410
	byte		m_Unknown414[0x60];
	C_BaseEntity *m_pLightEnvProxy;				// 0x474
	C_BaseEntity *m_pDirLight;					// 0x478
	byte		m_Unknown47c[0x105c];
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
