//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Black Mesa's deferred renderer: gbuffer lights, shadow maps and the
//			pools of code-created (dynamic) point and spot lights.
//
// How a frame is lit: baked lightmaps and the cascaded shadows of the sun (c_env_cascade_light.cpp) are
// separate from this file. The scene is first drawn into a gbuffer (depth, normal, light warp), then
// every visible light adds its share to a light buffer that the world and model shaders read.
//
// Light kinds here, all of them only visible with this renderer on:
//   newlight_point, newlight_spot	map entities (c_newlights.cpp). Limits: 512 points, 256 spots
//   code lights					made by weapons, NPCs and items with CreateCodePointLight or
//									CreateCodeSpotLight. Pools of 256 points and 256 spots
//   the flashlight					one spot light with its own 1024x1024 shadow map
//   gb_point_*, gb_spot_*			debug lights set by console variables
//
// Cost: each light is one extra pass over the pixels it covers. Close to a light (about twice its range)
// that is the whole screen. Drawing a point light's shadow draws the scene six times, a spot light's once.
//
// Shadow maps share one atlas, 8192x8192 at nr_shadow_res 0 and half that size per step. It has 48 high
// (1024), 48 medium (512) and 47 low (256) slots and a point light needs six, so eight high point lights
// use up all high slots. A light that finds no slot stays on without a shadow.
//
// nr_lights_quality, nr_shadow_res and nr_shadow_active are read at map load, so changes need a new map.
//
//=============================================================================//

#ifndef NEWRENDERER_H
#define NEWRENDERER_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "mathlib/vmatrix.h"
#include "mathlib/vector4d.h"
#include "tier1/utlvector.h"

class KeyValues;
class IMaterialSystem;
class IMesh;
class C_BaseEntity;
class C_BasePlayer;
class CViewSetup;
class CBase3dView;

// Frame-time statistics of one render pass, printed when nr_fps_spam > 0.
struct NRTimer_t
{
	FORCEINLINE NRTimer_t()
	{
		m_flStart = Plat_FloatTime();
		m_flEnd = Plat_FloatTime();
	}

	double	m_flStart;
	double	m_flEnd;
};

struct NRPerfStats_t
{
	NRPerfStats_t( const char *pszName ) : m_flLast( 0.0f ), m_flAvg( 0.0f ), m_flAccum( 0.0f ), m_nCount( 0 )
	{
		m_flLast = 0.0f;
		m_flAvg = 0.0f;
		m_flAccum = 0.0f;
		m_Timer.m_flStart = 0.0f;
		m_Timer.m_flEnd = 0.0f;
		m_nCount = 0;
		V_strcpy( m_szName, pszName );
	}

	void Start()
	{
		m_Timer.m_flStart = Plat_FloatTime();
	}

	void End()
	{
		m_Timer.m_flEnd = Plat_FloatTime();
		m_flLast = ( m_Timer.m_flEnd - m_Timer.m_flStart ) * 1000.0f;
		m_nCount++;
		m_flAccum += m_flLast;
		if ( m_flAccum > 1.0 )
		{
			m_flAvg = m_flAccum / m_nCount;
			m_nCount = 0;
			m_flAccum = 0.0f;
		}
	}

	void Print()
	{
		DevMsg( " %s - ms : %g  Avg: %g \n", m_szName, m_flLast, m_flAvg );
	}

	double	m_flLast;
	double	m_flAvg;
	double	m_flAccum;
	int		m_nCount;
	NRTimer_t m_Timer;
	char	m_szName[256];
};

enum
{
	NEWLIGHT_SHADOW_NONE = 0,
	NEWLIGHT_SHADOW_STATIC,								// drawn once, never again, even if the light or the world moves
	NEWLIGHT_SHADOW_STATIONARY,							// world, doors and static props drawn once, moving models every update
	NEWLIGHT_SHADOW_DYNAMIC,							// everything drawn again at every update
};

enum
{
	NEWLIGHT_SHADOWRES_LOW = 0,
	NEWLIGHT_SHADOWRES_MEDIUM,
	NEWLIGHT_SHADOWRES_HIGH,
};

struct newLightShadowFace_t
{
	// What to draw into the slot. State0: draw into the static copy. State1: clear first. State2: start from
	// the static copy. State3: draw world, doors and static props. State4: draw NPCs and other moving models.
	void UpdateState()
	{
		switch ( m_nShadowType )
		{
		case NEWLIGHT_SHADOW_STATIC:
			m_bState0 = false;
			m_bState1 = true;
			m_bState2 = false;
			m_bState3 = true;
			m_bState4 = false;
			break;
		case NEWLIGHT_SHADOW_STATIONARY:
			m_bState0 = true;
			m_bState1 = true;
			m_bState2 = false;
			m_bState3 = true;
			m_bState4 = false;
			break;
		case NEWLIGHT_SHADOW_DYNAMIC:
			m_bState0 = false;
			m_bState1 = true;
			m_bState2 = false;
			m_bState3 = true;
			m_bState4 = true;
			break;
		default:
			m_bState0 = false;
			m_bState1 = false;
			m_bState2 = false;
			m_bState3 = false;
			m_bState4 = false;
			break;
		}
	}

	bool NeedsUpdate() const { return m_bNeedsUpdate; }
	bool HasShadow() const { return m_nShadowType > NEWLIGHT_SHADOW_NONE; }

	int			m_nShadowType;				// NEWLIGHT_SHADOW_*
	int			m_nShadowRes;				// NEWLIGHT_SHADOWRES_*: shadow atlas slot size
	float		m_flDepthBias;							// this and the slope bias are ignored while nr_shadow_biasoverwrite_generic is 1
	float		m_flSlopeBias;
	float		m_flNormalBias;
	float		m_flNearZ;
	float		m_flFarZ;
	float		m_flFOV;								// degrees
	QAngle		m_angAngles;
	Vector		m_vecOrigin;
	// Blur in atlas texels until a slot is given out, then in atlas UV.
	float		m_flShadowRadius;			// < 0: the slot size's default
	struct newLightPoint_t *m_pPointLight;	// owner (CNewRenderer::AddPointLight/AddCodeLight)
	struct newLightSpot_t *m_pSpotLight;	// owner (CNewRenderer::AddSpotLight/AddCodeSpotLight)
	bool		m_bSRO_Brush;				// what the shadow map renders
	bool		m_bSRO_StaticProp;
	bool		m_bSRO_DynProps;
	bool		m_bSRO_Trans;
	int			m_nIndex;					// shadow atlas slot, -1: none
	Vector4D	m_vecUnknown4c;							// atlas UV rect of the slot
	VMatrix		m_matShadow;
	bool		m_bNeedsUpdate;
	bool		m_bRendered;							// drawn at least once; a static face is then finished
	int			m_nUpdateCount;							// frames spent waiting; the longest waiting faces are drawn first
	bool		m_bState0;					// CNewRenderer::RenderShadowFace arguments
	bool		m_bState1;
	bool		m_bState2;
	bool		m_bState3;
	bool		m_bState4;
};

// What the deferred light shaders read (point lights: one shadow map per cube face; spot lights: [0])
struct newLightShaderData_t
{
	Vector		m_vecCenter;
	float		m_flUnknown0c;
	Vector		m_vecExtents;
	float		m_flUnknown1c;
	Vector		m_vecOrigin;
	float		m_flRange;
	Vector		m_vecColor;					// color * intensity
	float		m_flSpecMul;							// scales highlights and rim light only
	Vector		m_vecAmbient;							// what shadowed pixels get instead of the light
	float		m_flCosInner;				// spot: cos( inner angle / 2 )
	Vector		m_vecDirection;
	float		m_flCosOuter;				// spot: cos( outer angle / 2 )
	Vector4D	m_vecUnknown60;							// yzw: quadratic, linear, constant falloff; only the flashlight sets them
	Vector4D	m_vecCookieFrame;			// u, v offset, frame u, v size
	VMatrix		m_matCookie;
	VMatrix		m_matShadow[6];
	Vector4D	m_vecShadowRect[6];			// shadow atlas UV rect
	float		m_flShadowRadius[6];
	float		m_flAngularFalloff;						// exponent of the fade from inner to outer cone
	float		m_flNormalBias;
};

struct newLightPoint_t
{
	newLightPoint_t() { Reset(); }

	virtual void Reset();

	void SetOrigin( Vector vecOrigin )
	{
		m_vecOrigin = vecOrigin;
		for ( int i = 0; i < 6; i++ )
		{
			m_Faces[i].m_vecOrigin = m_vecOrigin;
		}
	}

	bool IsCulled( const Frustum_t &frustum );
	bool IsInside( const Vector &vecEye, float flZNear, float flThreshold );

	// Bounding box of the light's range (m_vecUnknown498/m_vecUnknown4a4)
	void ComputeBounds()
	{
		m_vecUnknown498 = m_vecOrigin + Vector( -m_flRange, -m_flRange, -m_flRange );
		m_vecUnknown4a4 = m_vecOrigin + Vector( m_flRange, m_flRange, m_flRange );
	}

	void EnableShadows()
	{
		for ( int i = 0; i < 6; i++ )
		{
			m_bFaceEnabled[i] = true;
		}

		for ( int i = 0; i < 6; i++ )
		{
			newLightShadowFace_t &face = m_Faces[i];
#ifdef PLATFORM_64BITS
			face.m_vecOrigin = m_vecOrigin;
#else
			*reinterpret_cast< Vector * >( reinterpret_cast< byte * >( this ) + 0x70 + i * sizeof( newLightShadowFace_t ) ) = m_vecOrigin;
#endif
#ifdef _MSC_VER
			face.m_nShadowType = ( m_bFaceEnabled[i] && ( (void *)m_bFaceEnabled != NULL ) ) ? m_nUnknown34[1] + 1 : 0;
#else
			face.m_nShadowType = m_bFaceEnabled[i] ? m_nUnknown34[1] + 1 : 0;
#endif
			face.m_flNearZ = 10.0f;
			face.m_flFarZ = m_flRange;
			face.m_flFOV = 90.0f;
			m_bFaceEnabled[i] = m_Faces[i].m_nShadowType > 0;
		}
	}

	// Brightness at distance d is color * intensity * (1 - (d / range)^4)^2 / (d * d + 1), so intensity has
	// to be in the thousands to light a room (gblight_ps30_fxc.h).
	bool		m_bActive;
	Vector		m_vecOrigin;
	float		m_flRange;
	Vector		m_vecUnknown18;							// light colour seen in the shadowed parts; not used without a shadow
	Vector		m_vecColor;
	float		m_flMaxDist;							// intensity, not a distance; brightness is m_vecColor * this
	// [0]: a float, the specular multiplier. Reset leaves it 0, so set it or the light gives no highlights.
	// [1]: LightType 0 static, 1 stationary, 2 dynamic.
	int			m_nUnknown34[2];
	bool		m_bFaceEnabled[6];
	newLightShadowFace_t m_Faces[6];
	bool		m_bHasCookie;
	CTextureReference m_CookieTexture;
	VMatrix		m_matCookie;
	bool		m_bEditorSelected;
	Vector		m_vecUnknown498;						// bounding box mins
	Vector		m_vecUnknown4a4;						// bounding box maxs
	int			m_nQualityLevel;	// compared with CNewRenderer's procedural light quality
	C_BaseEntity *m_pOwner;
	bool		m_bShadowSlotsAssigned;
	bool		m_bRegistered;
	bool		m_bDrawnThisFrame;						// set when the light is visible, cleared again once it is drawn
	bool		m_bUnknown4bb;
	newLightShaderData_t m_ShaderData;
};

struct newLightSpot_t
{
	newLightSpot_t() { Reset(); }

	virtual void Reset();

	bool IsCulled( const Frustum_t &frustum );

	FORCEINLINE void	ComputeBounds();

#ifdef _MSC_VER
	__declspec(noinline)
#endif
	void EnableShadow()
	{
		newLightShadowFace_t &face = m_Face;
		face.m_vecOrigin = m_vecOrigin;
		int nShadowType = m_nUnknown60 + 1;
		face.m_flFarZ = m_flRange;
		face.m_nShadowType = nShadowType;
		face.m_flNearZ = 1.0f;
		face.m_flFOV = 90.0f;
	}

	void SetOriginAngles( Vector vecOrigin, QAngle angles )
	{
		m_vecOrigin = vecOrigin;
		Vector vecForward;
#ifdef _MSC_VER
		QAngle angCopy = angles;
		AngleVectors( angCopy, &vecForward );
#else
		AngleVectors( angles, &vecForward );
#endif
		vecForward.NormalizeInPlace();
		m_vecDirection = vecForward;
		m_Face.m_vecOrigin = m_vecOrigin;
		m_Face.m_angAngles = angles;
	}

	bool		m_bActive;
	Vector		m_vecOrigin;
	float		m_flRange;
	Vector		m_vecUnknown18;							// light colour seen in the shadowed parts; not used without a shadow
	Vector		m_vecColor;
	float		m_flMaxDist;							// intensity, not a distance
	int			m_nUnknown34;							// a float, the specular multiplier; 0 after Reset
	Vector		m_vecDirection;
	// Both are full cone angles. Full brightness inside the inner one, none outside the outer one.
	float		m_flOuterAngle;		// radians
	float		m_flInnerAngle;		// radians
	float		m_flUnknown4c;							// exponent of the fade between the two cones, default 2
	bool		m_bUnknown50;							// copied into m_vecUnknown60.x and never set to true
	float		m_flUnknown54;							// quadratic, linear, constant falloff: only read for the flashlight
	float		m_flUnknown58;
	float		m_flUnknown5c;
	int			m_nUnknown60;							// LightType 0 static, 1 stationary, 2 dynamic
	newLightShadowFace_t m_Face;
	bool		m_bHasCookie;
	CTextureReference m_CookieTexture;
	VMatrix		m_matCookie;
	int			m_nCookieFrames;
	int			m_nCookieFramesX;
	int			m_nCookieFramesY;
	float		m_flCookieFrameU;
	float		m_flCookieFrameV;
	float		m_flUnknown16c;							// current cookie offset: U here, V next
	float		m_flUnknown170;
	float		m_flCookieFps;
	float		m_flUnknown178;							// current cookie frame, advanced by m_flCookieFps
	bool		m_bCookieScrollMode;
	float		m_flCookieScrollSpeedU;					// texture widths per second
	float		m_flCookieScrollSpeedV;
	Vector		m_vecUnknown188;						// bounding box mins, next is maxs
	Vector		m_vecUnknown194;
	int			m_nQualityLevel;	// compared with CNewRenderer's procedural light quality
	bool		m_bEditorSelected;
	C_BaseEntity *m_pOwner;
	bool		m_bShadowSlotsAssigned;
	bool		m_bRegistered;
	bool		m_bDrawnThisFrame;
	bool		m_bUnknown1af;
	newLightShaderData_t m_ShaderData;
};

struct newCodeLightFade_t
{
	bool		m_bActive;
	float		m_flValue;								// change per second, negative to fade out
	float		m_flMax;								// lower bound: the name is swapped with m_flMin
	float		m_flMin;								// upper bound
};

#ifdef _MSC_VER
__declspec(noinline)
#endif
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
		face.m_nShadowRes = 0;
		face.m_flDepthBias = 0.0002f;
		face.m_flSlopeBias = 2.0f;
		face.m_flNormalBias = 1.0f;
		face.m_flNearZ = 0.0f;
		face.m_flFarZ = 0.1f;
		face.m_flFOV = 90.0f;
		face.m_angAngles.Init();
		face.m_vecOrigin.Init();
		face.m_flShadowRadius = -1.0f;
		face.m_nIndex = -1;
		face.m_vecUnknown4c.Init();
		MatrixSetIdentity( face.m_matShadow );
		face.m_bNeedsUpdate = false;
		face.m_bRendered = false;
		face.m_nUpdateCount = 100;
		face.m_bState0 = false;
		face.m_bState1 = false;
		face.m_bState2 = false;
		face.m_bState3 = false;
		face.m_bState4 = false;
		face.m_bSRO_Brush = true;
		face.m_bSRO_StaticProp = true;
		face.m_bSRO_DynProps = true;
		face.m_bSRO_Trans = true;
	}

	m_bHasCookie = false;
	m_CookieTexture.Shutdown( false );
	MatrixSetIdentity( m_matCookie );
	m_bEditorSelected = false;
	m_nQualityLevel = 1;
	m_bShadowSlotsAssigned = false;
	m_bRegistered = false;
	memset( &m_ShaderData, 0, sizeof( m_ShaderData ) );
	m_vecUnknown4a4 = vec3_origin;
	m_vecUnknown498 = vec3_origin;
	m_bDrawnThisFrame = false;
}

#ifdef _MSC_VER
__declspec(noinline)
#endif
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
	m_flUnknown58 = 0.0f;
	m_flUnknown54 = 0.0f;
	m_flUnknown5c = 0.0f;
	m_nUnknown60 = 0;

	newLightShadowFace_t &face = m_Face;
	face.m_nShadowType = 0;
	face.m_nShadowRes = 0;
	face.m_flDepthBias = 0.0002f;
	face.m_flSlopeBias = 2.0f;
	face.m_flNormalBias = 1.0f;
	face.m_flNearZ = 0.0f;
	face.m_flFarZ = 0.1f;
	face.m_flFOV = 90.0f;
	face.m_angAngles.Init();
	face.m_vecOrigin.Init();
	face.m_flShadowRadius = -1.0f;
	face.m_nIndex = -1;
	face.m_vecUnknown4c.Init();
	MatrixSetIdentity( face.m_matShadow );
	face.m_bNeedsUpdate = false;
	face.m_bRendered = false;
	face.m_nUpdateCount = 100;
	face.m_bState0 = false;
	face.m_bState1 = false;
	face.m_bState2 = false;
	face.m_bState3 = false;
	face.m_bState4 = false;
	face.m_bSRO_Brush = true;
	face.m_bSRO_StaticProp = true;
	face.m_bSRO_DynProps = true;
	face.m_bSRO_Trans = true;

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
	m_bShadowSlotsAssigned = false;
	m_bRegistered = false;
	memset( &m_ShaderData, 0, sizeof( m_ShaderData ) );
	m_vecUnknown194 = vec3_origin;
	m_vecUnknown188 = vec3_origin;
	m_bDrawnThisFrame = false;
}

extern ConVar nr_debug_light_mesh_volumesize_large;

// Bounding box of the cone (m_vecUnknown188/m_vecUnknown194)
FORCEINLINE void newLightSpot_t::ComputeBounds()
{
	float flRange = m_flRange;
	float flRadius = flRange;
	if ( !nr_debug_light_mesh_volumesize_large.GetBool() )
	{
		float flHalfAngle = m_flOuterAngle * 0.5f;
		if ( !( flHalfAngle > DEG2RAD( 88.0f ) && flHalfAngle < DEG2RAD( 92.0f ) ) )
		{
			float flAngle = flHalfAngle + DEG2RAD( 1.0f );
			flRadius = ( flRange / ( fabsf( cosf( flAngle ) ) + FLT_MIN ) ) * fabsf( sinf( flAngle ) ) + 1.0f;
		}
	}

	Vector &vecMins = m_vecUnknown188;
	vecMins = m_vecOrigin;
	Vector &vecMaxs = m_vecUnknown194;
	vecMaxs = m_vecOrigin;

	Vector vecEnd;
	Vector vecDir = m_vecDirection;
	vecDir.NormalizeInPlace();
	Vector vecRight = CrossProduct( Vector( 0.0f, 0.0f, 1.0f ), vecDir );
	VectorNormalize( vecRight );
	VectorNormalize( vecRight );
	Vector vecUp = CrossProduct( vecDir, vecRight );
	vecEnd = m_vecOrigin + vecDir * flRange;

	AddPointToBounds( vecEnd + m_vecOrigin, vecMins, vecMaxs );
	vecUp *= flRadius;
	vecRight *= flRadius;
	AddPointToBounds( m_vecOrigin + vecRight + vecUp, vecMins, vecMaxs );
	AddPointToBounds( m_vecOrigin + vecRight - vecUp, vecMins, vecMaxs );
	AddPointToBounds( m_vecOrigin - vecRight + vecUp, vecMins, vecMaxs );
	AddPointToBounds( m_vecOrigin - vecRight - vecUp, vecMins, vecMaxs );
	AddPointToBounds( vecEnd + vecRight + vecUp, vecMins, vecMaxs );
	AddPointToBounds( vecEnd + vecRight - vecUp, vecMins, vecMaxs );
	AddPointToBounds( vecEnd - vecRight + vecUp, vecMins, vecMaxs );
	AddPointToBounds( vecEnd - vecRight - vecUp, vecMins, vecMaxs );
}

// Pool entries handed out by CNewRenderer::CreateCodePointLight/CreateCodeSpotLight.
// Once m_flDieTime has passed the renderer removes and frees the light itself, and the slot can go to
// someone else: don't keep using or freeing a pointer to a light you gave a die time.
struct newCodeLight_Point_t : public newLightPoint_t
{
	newCodeLight_Point_t() { Reset(); m_pAttachEntity = NULL; m_nPoolIndex = -1; }

	virtual void Reset();

	// Moves the light with the entity it is attached to
	void FollowAttachEntity()
	{
		SetOrigin( m_pAttachEntity->GetAbsOrigin() + *reinterpret_cast< Vector * >( m_nUnknown7a0 ) );
	}

	void FadeOut( float flStartTime, float flDuration )
	{
		m_flDieTime = flStartTime + flDuration;
		const float flIntensity = m_flMaxDist;
		m_IntensityFade.m_bActive = true;
		m_IntensityFade.m_flValue = -flIntensity / flDuration;
		m_IntensityFade.m_flMax = 0.0f;
		m_IntensityFade.m_flMin = flIntensity;
	}

	float		m_flDieTime;		// the renderer frees the light after this time (-1: never)
	newCodeLightFade_t m_RangeFade;
	newCodeLightFade_t m_IntensityFade;
	int			m_nUnknown7a0[6];		// [0..2]: Vector offset from the attach entity's origin
	C_BaseEntity *m_pAttachEntity;		// non-NULL: the renderer moves the light with this entity (third code-light list)
	int			m_nLightStyle;		// from CNewRenderer::GetLightPreset
	int			m_nPoolIndex;
};

struct newCodeLight_Spot_t : public newLightSpot_t
{
	newCodeLight_Spot_t() { Reset(); m_pAttachEntity = NULL; m_nPoolIndex = -1; }

	virtual void Reset();

	float		m_flDieTime;
	newCodeLightFade_t m_Fades[2];						// [0]: range. [1]: intensity
	int			m_nUnknown494[6];						// [0..2]: Vector offset from the attach entity's origin
	C_BaseEntity *m_pAttachEntity;		// non-NULL: also in the renderer's third code-light list
	int			m_nLightStyle;
	int			m_nPoolIndex;
};

inline void newCodeLight_Point_t::Reset()
{
	m_flDieTime = -1.0f;
	m_RangeFade.m_bActive = false;
	m_RangeFade.m_flValue = 0.0f;
	m_RangeFade.m_flMin = FLT_MAX;
	m_RangeFade.m_flMax = -FLT_MIN;
	m_IntensityFade.m_bActive = false;
	m_IntensityFade.m_flValue = 0.0f;
	m_IntensityFade.m_flMin = FLT_MAX;
	m_IntensityFade.m_flMax = -FLT_MIN;
	for ( int i = 0; i < 6; i++ )
	{
		m_nUnknown7a0[i] = 0;
	}
	m_pAttachEntity = NULL;
	m_nLightStyle = 0;
	newLightPoint_t::Reset();
}

inline void newCodeLight_Spot_t::Reset()
{
	m_flDieTime = -1.0f;
	for ( int i = 0; i < 2; i++ )
	{
		m_Fades[i].m_bActive = false;
		m_Fades[i].m_flValue = 0.0f;
		m_Fades[i].m_flMin = FLT_MAX;
		m_Fades[i].m_flMax = -FLT_MIN;
	}
	for ( int i = 0; i < 6; i++ )
	{
		m_nUnknown494[i] = 0;
	}
	m_pAttachEntity = NULL;
	m_nLightStyle = 0;
	newLightSpot_t::Reset();
}

// Nothing checks these when a map light is added: one light too many writes past the end of its list.
#define NEWRENDERER_MAX_LIGHTS		512					// newlight_point per map
#define NEWRENDERER_MAX_CODE_LIGHTS	256					// size of each code light pool, and newlight_spot per map
#define NEWRENDERER_MAX_SHADOW_SLOTS	48				// per slot size; low has one less
#define NEWRENDERER_MAX_VISIBLE_LIGHTS	768

class CNewRenderer : CAutoGameSystem
{
public:	friend class CBaseWorldView;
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
	// nQualityLevel is the lowest nr_lights_quality that still shows the light. Always check for NULL, and
	// call Remove AND Free when done: Remove alone keeps the pool entry taken until the map ends.
	newCodeLight_Point_t *CreateCodePointLight( int nQualityLevel );
	void	AddCodeLight( newCodeLight_Point_t *pLight );
	void	RemoveCodeLight( newCodeLight_Point_t *pLight );
	void	FreeCodePointLight( newCodeLight_Point_t *pLight );

	newCodeLight_Spot_t *CreateCodeSpotLight( int nQualityLevel );
	void	AddCodeSpotLight( newCodeLight_Spot_t *pLight );
	void	RemoveCodeSpotLight( newCodeLight_Spot_t *pLight );
	void	FreeCodeSpotLight( newCodeLight_Spot_t *pLight );

	// Named light presets (color, intensity, light style) from cfg/dynlightscript.txt. An unknown name gives
	// magenta at intensity 2048.
	void	GetLightPreset( const char *pszName, color32 *pColor, float *pIntensity, int *pStyle );

	// Light style brightness (0..2) at the current time; the debug variant honours nr_debug_force_lightstyle_custom_string for styles above 12
	static float GetLightStyleValue( int nStyle );
	static float GetDebugLightStyleValue( int nStyle );

	// Light editor: spheres around the selected lights and xog volumes
	void	DrawEditorSelection( const CViewSetup &view, bool bDraw, int nPass );

	// Per-frame light updates (0x689e80, called by the view render)
	void	UpdatePerFrame( const CViewSetup &view );

	// Per-view gbuffer state and visible light lists (CDepthViewNew::Draw)
	void	UpdatePerCamera( CBase3dView *pView, const CViewSetup &view, bool bMainView, int nViewID );

	// Light accumulation pass of a gbuffer view (CDepthViewNew::Draw); the last two arguments are unused
	void	RenderLightBuffer( CViewSetup &view, bool bMainView, int nPass, int nUnused, bool *pUnused );

	// Frame time between two calls ("WholeScene"), printed when nr_fps_spam > 0
	static void UpdateWholeSceneStats();

	// Shadow atlas updates of the frame (CViewRender::RenderView)
	void	RenderShadows( const CViewSetup &view );

	// Flashlight shadow map (IViewRender::UpdateDeferredShadowDepthTexture)
	void	RenderFlashlightShadowMap();

	// Flashlight position and direction (C_BasePlayer::UpdateFlashlight)
	void	UpdateFlashlight( const Vector &vecPos, C_BasePlayer *pPlayer, const Vector &vecForward, const Vector &vecRight, const Vector &vecUp );

private:
	friend class CNewPostProcess; friend class CBlackMesaViewRender; friend class CViewRender;

	void	SetupRendererCaps();
	void	UpdateDebugLights();
	bool	SetupDeferredLighting();
	void	UpdatePointLights( const CViewSetup &view );
	void	DrawPointLights( const CViewSetup &view, CMatRenderContextPtr &pRenderContext );
	void	DrawSpotLights( const CViewSetup &view, CMatRenderContextPtr &pRenderContext );
	void	RenderShadowFace( newLightShadowFace_t *pFace, bool bStatic, bool bFlag5, bool bClear, bool bFlags01, bool bFlag2 );
	void	UpdateSpotLights( const CViewSetup &view );
	void	SetupShadowAtlas();
	void	ComputeShadowSlotRects();
	void	InitCustomRenderTargets( IMaterialSystem *pMaterialSystem );
	void	ShutdownCustomRenderTargets();

	// Shadow atlas: render targets and the free slot lists of each slot size
	bool	InitShadowRenderTargets( IMaterialSystem *pMaterialSystem );
	void	ShutdownShadowRenderTargets();
	void	ResetLightLists();
	void	EnableGBuffer();
	void	DisableGBuffer();
	void	ShutdownLightMeshes();
	void	SortShadowUpdateQueue();
	void	ClearGBufferTargets();
	void	ClearSecondaryGBufferTargets();
	Vector4D GetShadowSlotRect( int nSlot, int nShadowRes );
	Vector4D GetAtlasRect( int nIndex, int nGrid );
	bool	AllocSpotShadowSlot( newLightShadowFace_t *pFace );
	bool	FreeSpotShadowSlot( newLightShadowFace_t *pFace );
	bool	ClearShadowSlot( newLightShadowFace_t *pFace );
	bool	AllocPointShadowSlots( newLightPoint_t *pLight, int nSlots );
	bool	FreePointShadowSlots( newLightPoint_t *pLight );

public:
	int		NumFreeMediumShadowSlots() const { return m_FreeShadowSlotsMedium.Count(); }

	int			m_nNerf4Ways;					// 0xc
	// The next three are 1 when the map asks to turn the light buffer OFF there, despite their names.
	int			m_nGbufferOnSecondaryCams;		// 0x10
	int			m_nGbufferOnRefractions;		// 0x14
	int			m_nGbufferOnReflections;		// 0x18
	bool		m_bUnknown01c[4];						// mapper's savings in force: 4-way blends, monitors, refraction, reflection
	GPU_GBufferState_t m_GBufferState;			// 0x20
	bool		m_bUnknown408;					// 0x408	// shadow maps still need their first clear
	bool		m_bUnknown409;					// 0x409	// gbuffer render targets exist
	bool		m_bUnknown40a;					// 0x40a	// shadow atlas and light pools are set up
	bool		m_bLightMeshesReady;			// 0x40b
	bool		m_bUnknown40c;					// 0x40c	// the renderer is on
	bool		m_bProceduralLights;			// 0x40d
	int			m_nProceduralLightQuality;		// 0x410
	bool		m_bShadowRenderTargetsReady;	// 0x414
	bool		m_bShadowsEnabled;				// 0x415
	bool		m_bUnknown416;					// 0x416	// a map is loaded
	int			m_nGBufferQuality;				// 0x418
	int			m_nUnknown41c;							// gbuffer quality 0-2
	int			m_nUnknown420;							// light buffer quality 0-2: 0 has no specular and no rim light
	bool		m_bUnknown424;							// monitors, reflections and refractions may use a gbuffer
	bool		m_bUnknown425;							// lit in monitors
	bool		m_bUnknown426;							// lit in water reflections
	bool		m_bUnknown427;							// lit in water refraction
	int			m_nSecondaryGBufferQuality;		// 0x428
	int			m_nUnknown42c;							// same as m_nUnknown41c and 420, for the extra views
	int			m_nUnknown430;
	CTextureReference m_GBufDepth;				// 0x434 _rt_gbDepth
	CTextureReference m_GBufDepthRT;			// 0x438 _rt_gbDepthRT
	CTextureReference m_GBufNormal;				// 0x43c _rt_gbNormal
	CTextureReference m_GBufWarp;				// 0x440 _rt_gbWarp
	CTextureReference m_GBufLightDiff;			// 0x444 _rt_gbLightDiff
	CTextureReference m_GBufUnknown448;
	CTextureReference m_GBufLightSpec;			// 0x44c _rt_gbLightSpec
	CTextureReference m_GBufLightRim;			// 0x450 _rt_gbLightRim
	CTextureReference m_GBufDepth2;				// 0x454 _rt_gbDepth2 (secondary cameras, 1024x1024)
	CTextureReference m_GBufDepthRT2;			// 0x458
	CTextureReference m_GBufNormal2;			// 0x45c
	CTextureReference m_GBufWarp2;				// 0x460
	CTextureReference m_GBufLightDiff2;			// 0x464
	CTextureReference m_GBufUnknown468;
	CTextureReference m_GBufLightSpec2;			// 0x46c
	CTextureReference m_GBufLightRim2;			// 0x470
	C_BaseEntity *m_pLightEnvProxy;				// 0x474
	C_BaseEntity *m_pDirLight;					// 0x478
	newLightPoint_t m_PointLight47c;			// 0x47c	// gb_point_* debug light
	newLightSpot_t m_SpotLightbf8;				// 0xbf8	// gb_spot_* debug light
	newLightSpot_t m_SpotLight1068;				// 0x1068	// the flashlight
	CUtlVectorFixed< newLightPoint_t *, NEWRENDERER_MAX_LIGHTS > m_PointLights;			// 0x14d8, map lights
	CUtlVectorFixed< newLightPoint_t *, NEWRENDERER_MAX_VISIBLE_LIGHTS > m_VisiblePointLights0[4];	// 0x1ce0
	CUtlVectorFixed< newLightPoint_t *, NEWRENDERER_MAX_VISIBLE_LIGHTS > m_VisiblePointLights1[4];	// 0x4d00
	CUtlVectorFixed< newLightSpot_t *, NEWRENDERER_MAX_CODE_LIGHTS > m_SpotLights;		// 0x7d20
	CUtlVectorFixed< newLightSpot_t *, NEWRENDERER_MAX_VISIBLE_LIGHTS > m_VisibleSpotLights0[4];	// 0x8128
	CUtlVectorFixed< newLightSpot_t *, NEWRENDERER_MAX_VISIBLE_LIGHTS > m_VisibleSpotLights1[4];	// 0xb148
	// Code lights: List0 has all of them, List1 those with a die time, List2 those attached to an entity.
	CUtlVectorFixed< newCodeLight_Point_t *, NEWRENDERER_MAX_CODE_LIGHTS > m_PointLightList0;	// 0xe168
	CUtlVectorFixed< newCodeLight_Point_t *, NEWRENDERER_MAX_CODE_LIGHTS > m_PointLightList1;	// 0xe570
	CUtlVectorFixed< newCodeLight_Point_t *, NEWRENDERER_MAX_CODE_LIGHTS > m_PointLightList2;	// 0xe978
	CUtlVectorFixed< int, NEWRENDERER_MAX_CODE_LIGHTS > m_FreeCodePointLights;			// 0xed80
	newCodeLight_Point_t m_CodePointLights[NEWRENDERER_MAX_CODE_LIGHTS];					// 0xf188
	CUtlVectorFixed< newCodeLight_Spot_t *, NEWRENDERER_MAX_CODE_LIGHTS > m_SpotLightList0;	// 0x8b588
	CUtlVectorFixed< newCodeLight_Spot_t *, NEWRENDERER_MAX_CODE_LIGHTS > m_SpotLightList1;
	CUtlVectorFixed< newCodeLight_Spot_t *, NEWRENDERER_MAX_CODE_LIGHTS > m_SpotLightList2;
	CUtlVectorFixed< int, NEWRENDERER_MAX_CODE_LIGHTS > m_FreeCodeSpotLights;			// 0x8c1a0
	newCodeLight_Spot_t m_CodeSpotLights[NEWRENDERER_MAX_CODE_LIGHTS];					// 0x8c5a8
	CTextureReference m_ShadowMapRT;			// 0xd7da8 _rt_gbShadowMapRT
	CTextureReference m_ShadowMap;				// 0xd7dac _rt_gbShadowMap
	CTextureReference m_ShadowMapStaticRT;		// 0xd7db0 _rt_gbShadowMapStaticRT
	CTextureReference m_ShadowMapFlashlight;	// 0xd7db4 _rt_gbShadowMapFlashLight
	CTextureReference m_ShadowMapFlashlightRT;	// 0xd7db8 _rt_gbShadowMapFlashLightRT
	CTextureReference m_FlashlightTexture;		// 0xd7dbc effects/flashlight001
	CUtlVectorFixed< int, NEWRENDERER_MAX_SHADOW_SLOTS > m_FreeShadowSlotsHigh;		// 0xd7dc0
	CUtlVectorFixed< int, NEWRENDERER_MAX_SHADOW_SLOTS > m_FreeShadowSlotsMedium;	// 0xd7e88
	CUtlVectorFixed< int, NEWRENDERER_MAX_SHADOW_SLOTS > m_FreeShadowSlotsLow;		// 0xd7f50
	CUtlVectorFixed< newLightShadowFace_t *, NEWRENDERER_MAX_SHADOW_SLOTS * 3 + 1 > m_ShadowUpdateQueue;	// 0xd8018
	Vector4D	m_ShadowSlotRects[3][NEWRENDERER_MAX_SHADOW_SLOTS];	// 0xd8264 atlas UV rects: high, medium, low
	bool		m_bUnknownd8b64;						// static props and doors cast shadows (nr_shadow_quality 2 and up)
	bool		m_bUnknownd8b65;						// moving models cast shadows (nr_shadow_quality 4 only)
	int			m_nShadowAtlasWidth;			// 0xd8b68
	int			m_nShadowAtlasHeight;			// 0xd8b6c
	Vector4D	m_vecShadowTexelOffset[3];		// 0xd8b70 half a texel of each slot size: low, medium, high
	float		m_flShadowSlotSize[3];			// 0xd8ba0 pixels: low, medium, high
	float		m_flShadowSlotUV[3];			// 0xd8bac
	float		m_flDefaultShadowRadius[3];		// 0xd8bb8 low, medium, high
	bool		m_bUnknownd8bc4;						// draw the view model
	IMesh		*m_pLightMesh0;					// 0xd8bc8
	IMaterial	*m_pPointLightMaterials[4];		// 0xd8bcc __GBLightPoint<n>: [shadowed | textured << 1]
	IMaterial	*m_pPointLightInsideMaterials[4];	// 0xd8bdc __GBLightPointInside<n>
	IMesh		*m_pLightMesh1;					// 0xd8bec
	IMaterial	*m_pSpotLightMaterials[4];		// 0xd8bf0 __GBLightSpot<n>
	IMaterial	*m_pSpotLightInsideMaterials[4];	// 0xd8c00 __GBLightSpotInside<n>
	IMaterial	*m_pDebugModeMaterial;			// 0xd8c10 __GBLightDebugModeMat
	IMaterial	*m_pFlashlightMaterial;			// 0xd8c14 __GBLightSpot_FlashLight[_Shadowed]
	IMesh		*m_pLightMesh2;					// 0xd8c18
	IMaterial	*m_pDepthCopyMaterial;			// 0xd8c1c __depthCopy0
	KeyValues	*m_pLightPresets;				// 0xd8c20

	// The flashlight follows a jittered copy of the view axes and the player's speed, both
	// sampled every m_flInterval seconds and interpolated in between.
	struct FlashlightAxes_t
	{
		Vector	m_vecForward;
		Vector	m_vecRight;
		Vector	m_vecUp;
	};
	struct Throttle_t
	{
		Throttle_t( float flInterval ) { Init( flInterval ); }
		void Init( float flInterval ) { m_flLastTime = -86400.0f; m_flInterval = flInterval; }
		float	m_flLastTime;
		float	m_flInterval;
	};
	FlashlightAxes_t m_FlashlightAxesPrev;		// 0xd8c24
	FlashlightAxes_t m_FlashlightAxesTarget;	// 0xd8c48
	Throttle_t	m_FlashlightAxesUpdate;			// 0xd8c6c
	float		m_flFlashlightSpeedPrev;		// 0xd8c74
	float		m_flFlashlightSpeedTarget;		// 0xd8c78
	Throttle_t	m_FlashlightSpeedUpdate;		// 0xd8c7c
};

extern CNewRenderer g_NewRenderer;

#endif // NEWRENDERER_H
