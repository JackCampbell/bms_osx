//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client lens flare entity (env_lensflare). Keyvalues are explained in lensflare.cpp.
//
//=============================================================================//

#ifndef C_LENSFLARE_H
#define C_LENSFLARE_H
#ifdef _WIN32
#pragma once
#endif

#include "c_pixel_visibility.h"
#include "materialsystem/MaterialSystemUtil.h"

class CEngineSprite;

struct LensflareData_t
{
	LensflareData_t();
	LensflareData_t( const char *pszTexture, const Vector &vecIntensity, const Vector &vecSizes, const char *pszParams, const color32 &color )
	{
		m_pszTexture = pszTexture;
		m_vecIntensity = vecIntensity;
		m_vecSizes = vecSizes;
		m_pszParams = pszParams;
		m_Color = color;
		m_bEnabled = false;
	}

	int					m_nShape;						// LensflareShape_t in lensflare.cpp
	const char			*m_pszTexture;
	Vector				m_vecIntensity;					// light at screen centre, 1/4 and 1/2 screen height away
	Vector				m_vecSizes;						// same three steps
	CMaterialReference	m_Material;
	const char			*m_pszParams;
	color32				m_Color;
	bool				m_bEnabled;
	union
	{
		struct
		{
			float		m_flPosition;
			float		m_flWidth;
			float		m_flHeight;
			bool		m_bRotate;						// turns with the direction to the light
		} m_Disk;

		struct
		{
			float		m_flPosition;
			float		m_flWidth;
			float		m_flHeight;
			float		m_flOffset;
		} m_DiskH;

		struct
		{
			float		m_flWidth;
		} m_Bow;

		struct
		{
			float		m_flWidth;
			float		m_flHeight;
		} m_Ray;
	} m_Params;
};

class C_Lensflare : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_Lensflare, C_BaseEntity );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_Lensflare();

	virtual void	SetModel( const char *szModelName );
	virtual void	Spawn( void );
	virtual void	Precache( void );

	virtual void	Release( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual void	ClientThink( void );
	virtual int		DrawModel( int flags );
	virtual const Vector &GetRenderOrigin( void );
	virtual void	GetRenderBounds( Vector &vecMins, Vector &vecMaxs );
	virtual int		GetRenderBrightness( void );

	void AnimateThink( void );
	void ExpandThink( void );
	void Animate( float frames );
	void Expand( float scaleSpeed, float fadeSpeed );
	void LensflareInit( const char *pSpriteName, const Vector &origin );
	void AnimateUntilDead( void );
	void SetBrightness( int brightness, float duration = 0.0f );
	void EnableWorldSpaceScale( bool bEnable );
	void TurnOff( void );
	void TurnOn( void );

	static C_Lensflare *LensflareCreatePredictable( const char *module, int line, const char *pSpriteName, const Vector &origin, bool animate );

	int DrawLensflare( int flags );

private:
	bool ParseFlareParams( LensflareData_t *pFlare );
	void DrawFlareQuad( IMaterial *pMaterial, int x, int y, int w, int h, const unsigned char *color, float flAngle );
	void DrawFlare( float flBrightness, Vector vecOrigin, LensflareData_t *pFlare, const Vector2D &vecScreen );
	float GetFlareVisibility( CEngineSprite *pSprite, const Vector &vecOrigin );
	float SpriteAspect( CEngineSprite *pSprite );

public:
	CNetworkHandle( CBaseEntity, m_hAttachedToEntity );
	CNetworkVar( int, m_nAttachment );
	CNetworkVar( float, m_flFrame );

	float		m_flDieTime;

private:
	CNetworkVar( int, m_nBrightness );
	CNetworkVar( float, m_flBrightnessTime );

	float		m_flLastTime;
	float		m_flMaxFrame;

	int			m_nStartBrightness;
	int			m_nDestBrightness;
	float		m_flBrightnessTimeStart;

	CUtlVector< LensflareData_t > m_Flares;
	bool		m_bInitialized;							// layers were set up; later key changes are ignored
	pixelvis_handle_t m_queryHandle;

	float		m_flFlareAttenuation;
	int			m_iFlareType;
	float		m_flGlowProxySize;
	int			m_iFlareStyle;

	char	m_strFlare01_texture[256];
	char	m_strFlare01_params[256];
	Vector	m_flFlare01_intensity;
	Vector	m_flFlare01_sizes;
	color32	m_flFlare01_color;
	char	m_strFlare02_texture[256];
	char	m_strFlare02_params[256];
	Vector	m_flFlare02_intensity;
	Vector	m_flFlare02_sizes;
	color32	m_flFlare02_color;
	char	m_strFlare03_texture[256];
	char	m_strFlare03_params[256];
	Vector	m_flFlare03_intensity;
	Vector	m_flFlare03_sizes;
	color32	m_flFlare03_color;
	char	m_strFlare04_texture[256];
	char	m_strFlare04_params[256];
	Vector	m_flFlare04_intensity;
	Vector	m_flFlare04_sizes;
	color32	m_flFlare04_color;
	char	m_strFlare05_texture[256];
	char	m_strFlare05_params[256];
	Vector	m_flFlare05_intensity;
	Vector	m_flFlare05_sizes;
	color32	m_flFlare05_color;
	char	m_strFlare06_texture[256];
	char	m_strFlare06_params[256];
	Vector	m_flFlare06_intensity;
	Vector	m_flFlare06_sizes;
	color32	m_flFlare06_color;
	char	m_strFlare07_texture[256];
	char	m_strFlare07_params[256];
	Vector	m_flFlare07_intensity;
	Vector	m_flFlare07_sizes;
	color32	m_flFlare07_color;
	char	m_strFlare08_texture[256];
	char	m_strFlare08_params[256];
	Vector	m_flFlare08_intensity;
	Vector	m_flFlare08_sizes;
	color32	m_flFlare08_color;
	char	m_strFlare09_texture[256];
	char	m_strFlare09_params[256];
	Vector	m_flFlare09_intensity;
	Vector	m_flFlare09_sizes;
	color32	m_flFlare09_color;
	char	m_strFlare10_texture[256];
	char	m_strFlare10_params[256];
	Vector	m_flFlare10_intensity;
	Vector	m_flFlare10_sizes;
	color32	m_flFlare10_color;
	char	m_strFlare11_texture[256];
	char	m_strFlare11_params[256];
	Vector	m_flFlare11_intensity;
	Vector	m_flFlare11_sizes;
	color32	m_flFlare11_color;
	char	m_strFlare12_texture[256];
	char	m_strFlare12_params[256];
	Vector	m_flFlare12_intensity;
	Vector	m_flFlare12_sizes;
	color32	m_flFlare12_color;
	char	m_strFlare13_texture[256];
	char	m_strFlare13_params[256];
	Vector	m_flFlare13_intensity;
	Vector	m_flFlare13_sizes;
	color32	m_flFlare13_color;
	char	m_strFlare14_texture[256];
	char	m_strFlare14_params[256];
	Vector	m_flFlare14_intensity;
	Vector	m_flFlare14_sizes;
	color32	m_flFlare14_color;
	char	m_strFlare15_texture[256];
	char	m_strFlare15_params[256];
	Vector	m_flFlare15_intensity;
	Vector	m_flFlare15_sizes;
	color32	m_flFlare15_color;
	char	m_strFlare16_texture[256];
	char	m_strFlare16_params[256];
	Vector	m_flFlare16_intensity;
	Vector	m_flFlare16_sizes;
	color32	m_flFlare16_color;
	char	m_strFlare17_texture[256];
	char	m_strFlare17_params[256];
	Vector	m_flFlare17_intensity;
	Vector	m_flFlare17_sizes;
	color32	m_flFlare17_color;
	char	m_strFlare18_texture[256];
	char	m_strFlare18_params[256];
	Vector	m_flFlare18_intensity;
	Vector	m_flFlare18_sizes;
	color32	m_flFlare18_color;
	char	m_strFlare19_texture[256];
	char	m_strFlare19_params[256];
	Vector	m_flFlare19_intensity;
	Vector	m_flFlare19_sizes;
	color32	m_flFlare19_color;
	char	m_strFlare20_texture[256];
	char	m_strFlare20_params[256];
	Vector	m_flFlare20_intensity;
	Vector	m_flFlare20_sizes;
	color32	m_flFlare20_color;
};

#endif // C_LENSFLARE_H
