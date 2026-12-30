//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: env_lensflare: up to 20 flare layers on the line from a light through the screen centre.
//
// FlareType 0 puts the light at the entity. FlareType 1 is a sun: the position is ignored and the light sits
// near the far plane in the direction set by the angles (yaw = the way the light travels, pitch -45 = sun
// 45 degrees above the horizon). CNewPostProcess draws it; a map can have four.
//
// Layer keys, NN = 01 to 20. A layer needs a texture and an intensity above 0:
//	FlareNN_texture		material
//	FlareNN_intensity	"a b c": with the light at the screen centre, a quarter of the screen height away
//						from it, and half the screen height or more away; linear in between
//	FlareNN_sizes		same three steps, multiplies width and height (not used by BOW)
//	FlareNN_params		shape, numbers separated by spaces; see ParseFlareParams below
// The client reads them once, when the entity first reaches it.
//
//=============================================================================//

#include "cbase.h"
#include "Sprite.h"
#include "model_types.h"
#include "engine/ivmodelinfo.h"

#ifndef CLIENT_DLL
#include "baseviewmodel_shared.h"
#else
#include "enginesprite.h"
#include "c_baseviewmodel.h"
#include "c_pixel_visibility.h"
#include "materialsystem/imesh.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "view.h"
#include "iviewrender.h"
#include "viewrender.h"
#include "ivrenderview.h"
#include "tier0/vprof.h"
#include "newpostprocess.h"
#include "newrenderer.h"
#include "bms_viewrender.h"
#include "c_lensflare.h"
#endif
#line 15

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifndef CLIENT_DLL

class CLensflare : public CBaseEntity
{
public:
	DECLARE_CLASS( CLensflare, CBaseEntity );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CLensflare();

	virtual void	SetModel( const char *szModelName );
	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual void	ComputeWorldSpaceSurroundingBox( Vector *pVecWorldMins, Vector *pVecWorldMaxs );

	virtual int		ShouldTransmit( const CCheckTransmitInfo *pInfo );
	virtual int		UpdateTransmitState( void );

	bool IsTemporary( void ) { return ( HasSpawnFlags( SF_SPRITE_TEMPORARY ) ); }

	int	ObjectCaps( void )
	{
		int flags = 0;

		if ( IsTemporary() )
		{
			flags = FCAP_DONT_SAVE;
		}

		return ( BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION ) | flags;
	}

	virtual void	OnRestore( void );

	void AnimateThink( void );
	void ExpandThink( void );
	void Animate( float frames );
	void Expand( float scaleSpeed, float fadeSpeed );
	void LensflareInit( const char *pSpriteName, const Vector &origin );

	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	// The three color inputs set the render color, which nothing in the drawing code reads: each layer
	// has its own FlareNN_color.
	void InputHideLensflare( inputdata_t &inputdata );
	void InputShowLensflare( inputdata_t &inputdata );
	void InputToggleLensflare( inputdata_t &inputdata );
	void InputColorRedValue( inputdata_t &inputdata );
	void InputColorBlueValue( inputdata_t &inputdata );
	void InputColorGreenValue( inputdata_t &inputdata );

	inline void SetAttachment( CBaseEntity *pEntity, int attachment )
	{
		if ( pEntity )
		{
			m_hAttachedToEntity = pEntity;
			m_nAttachment = attachment;
			FollowEntity( pEntity );
		}
	}

	void TurnOff( void );
	void TurnOn( void );

	inline void SetColor( int r, int g, int b ) { SetRenderColor( r, g, b, GetRenderColor().a ); }

	void SetBrightness( int brightness, float duration = 0.0f );
	void EnableWorldSpaceScale( bool bEnable );

	inline void FadeAndDie( float duration )
	{
		SetBrightness( 0, duration );
		SetThink( &CLensflare::AnimateUntilDead );
		m_flDieTime = gpGlobals->curtime + duration;
		SetNextThink( gpGlobals->curtime );
	}

	void BeginFadeOutThink( void )
	{
		FadeAndDie( 0.25f );
	}

	void AnimateUntilDead( void );

	static CLensflare *LensflareCreate( const char *pSpriteName, const Vector &origin, bool animate );
	static CLensflare *LensflareCreatePredictable( const char *module, int line, const char *pSpriteName, const Vector &origin, bool animate );

public:
	CNetworkHandle( CBaseEntity, m_hAttachedToEntity );
	CNetworkVar( int, m_nAttachment );
	CNetworkVar( float, m_flFrame );

	float		m_flDieTime;

private:
	CNetworkVar( int, m_nBrightness );
	CNetworkVar( float, m_flBrightnessTime );

	CNetworkVar( float, m_flFlareAttenuation );			// units; fades linearly to nothing at this distance, 0 = never
	CNetworkVar( int, m_iFlareType );
	CNetworkVar( float, m_flGlowProxySize );			// size of the visibility test at the light, units
	CNetworkVar( int, m_iFlareStyle );					// light style, flickers the whole flare

	CNetworkVar( string_t, m_strFlare01_texture );
	CNetworkVar( string_t, m_strFlare01_params );
	CNetworkVar( Vector, m_flFlare01_intensity );
	CNetworkVar( Vector, m_flFlare01_sizes );
	CNetworkVar( color32, m_flFlare01_color );
	CNetworkVar( string_t, m_strFlare02_texture );
	CNetworkVar( string_t, m_strFlare02_params );
	CNetworkVar( Vector, m_flFlare02_intensity );
	CNetworkVar( Vector, m_flFlare02_sizes );
	CNetworkVar( color32, m_flFlare02_color );
	CNetworkVar( string_t, m_strFlare03_texture );
	CNetworkVar( string_t, m_strFlare03_params );
	CNetworkVar( Vector, m_flFlare03_intensity );
	CNetworkVar( Vector, m_flFlare03_sizes );
	CNetworkVar( color32, m_flFlare03_color );
	CNetworkVar( string_t, m_strFlare04_texture );
	CNetworkVar( string_t, m_strFlare04_params );
	CNetworkVar( Vector, m_flFlare04_intensity );
	CNetworkVar( Vector, m_flFlare04_sizes );
	CNetworkVar( color32, m_flFlare04_color );
	CNetworkVar( string_t, m_strFlare05_texture );
	CNetworkVar( string_t, m_strFlare05_params );
	CNetworkVar( Vector, m_flFlare05_intensity );
	CNetworkVar( Vector, m_flFlare05_sizes );
	CNetworkVar( color32, m_flFlare05_color );
	CNetworkVar( string_t, m_strFlare06_texture );
	CNetworkVar( string_t, m_strFlare06_params );
	CNetworkVar( Vector, m_flFlare06_intensity );
	CNetworkVar( Vector, m_flFlare06_sizes );
	CNetworkVar( color32, m_flFlare06_color );
	CNetworkVar( string_t, m_strFlare07_texture );
	CNetworkVar( string_t, m_strFlare07_params );
	CNetworkVar( Vector, m_flFlare07_intensity );
	CNetworkVar( Vector, m_flFlare07_sizes );
	CNetworkVar( color32, m_flFlare07_color );
	CNetworkVar( string_t, m_strFlare08_texture );
	CNetworkVar( string_t, m_strFlare08_params );
	CNetworkVar( Vector, m_flFlare08_intensity );
	CNetworkVar( Vector, m_flFlare08_sizes );
	CNetworkVar( color32, m_flFlare08_color );
	CNetworkVar( string_t, m_strFlare09_texture );
	CNetworkVar( string_t, m_strFlare09_params );
	CNetworkVar( Vector, m_flFlare09_intensity );
	CNetworkVar( Vector, m_flFlare09_sizes );
	CNetworkVar( color32, m_flFlare09_color );
	CNetworkVar( string_t, m_strFlare10_texture );
	CNetworkVar( string_t, m_strFlare10_params );
	CNetworkVar( Vector, m_flFlare10_intensity );
	CNetworkVar( Vector, m_flFlare10_sizes );
	CNetworkVar( color32, m_flFlare10_color );
	CNetworkVar( string_t, m_strFlare11_texture );
	CNetworkVar( string_t, m_strFlare11_params );
	CNetworkVar( Vector, m_flFlare11_intensity );
	CNetworkVar( Vector, m_flFlare11_sizes );
	CNetworkVar( color32, m_flFlare11_color );
	CNetworkVar( string_t, m_strFlare12_texture );
	CNetworkVar( string_t, m_strFlare12_params );
	CNetworkVar( Vector, m_flFlare12_intensity );
	CNetworkVar( Vector, m_flFlare12_sizes );
	CNetworkVar( color32, m_flFlare12_color );
	CNetworkVar( string_t, m_strFlare13_texture );
	CNetworkVar( string_t, m_strFlare13_params );
	CNetworkVar( Vector, m_flFlare13_intensity );
	CNetworkVar( Vector, m_flFlare13_sizes );
	CNetworkVar( color32, m_flFlare13_color );
	CNetworkVar( string_t, m_strFlare14_texture );
	CNetworkVar( string_t, m_strFlare14_params );
	CNetworkVar( Vector, m_flFlare14_intensity );
	CNetworkVar( Vector, m_flFlare14_sizes );
	CNetworkVar( color32, m_flFlare14_color );
	CNetworkVar( string_t, m_strFlare15_texture );
	CNetworkVar( string_t, m_strFlare15_params );
	CNetworkVar( Vector, m_flFlare15_intensity );
	CNetworkVar( Vector, m_flFlare15_sizes );
	CNetworkVar( color32, m_flFlare15_color );
	CNetworkVar( string_t, m_strFlare16_texture );
	CNetworkVar( string_t, m_strFlare16_params );
	CNetworkVar( Vector, m_flFlare16_intensity );
	CNetworkVar( Vector, m_flFlare16_sizes );
	CNetworkVar( color32, m_flFlare16_color );
	CNetworkVar( string_t, m_strFlare17_texture );
	CNetworkVar( string_t, m_strFlare17_params );
	CNetworkVar( Vector, m_flFlare17_intensity );
	CNetworkVar( Vector, m_flFlare17_sizes );
	CNetworkVar( color32, m_flFlare17_color );
	CNetworkVar( string_t, m_strFlare18_texture );
	CNetworkVar( string_t, m_strFlare18_params );
	CNetworkVar( Vector, m_flFlare18_intensity );
	CNetworkVar( Vector, m_flFlare18_sizes );
	CNetworkVar( color32, m_flFlare18_color );
	CNetworkVar( string_t, m_strFlare19_texture );
	CNetworkVar( string_t, m_strFlare19_params );
	CNetworkVar( Vector, m_flFlare19_intensity );
	CNetworkVar( Vector, m_flFlare19_sizes );
	CNetworkVar( color32, m_flFlare19_color );
	CNetworkVar( string_t, m_strFlare20_texture );
	CNetworkVar( string_t, m_strFlare20_params );
	CNetworkVar( Vector, m_flFlare20_intensity );
	CNetworkVar( Vector, m_flFlare20_sizes );
	CNetworkVar( color32, m_flFlare20_color );

	float		m_flLastTime;
	float		m_flMaxFrame;

	int			m_nStartBrightness;
	int			m_nDestBrightness;
	float		m_flBrightnessTimeStart;
};

BEGIN_DATADESC( CLensflare )
	DEFINE_FIELD( m_flLastTime, FIELD_TIME ),
	DEFINE_FIELD( m_flMaxFrame, FIELD_FLOAT ),
	DEFINE_FIELD( m_hAttachedToEntity, FIELD_EHANDLE ),
	DEFINE_FIELD( m_nAttachment, FIELD_INTEGER ),
	DEFINE_FIELD( m_flDieTime, FIELD_TIME ),
	DEFINE_FIELD( m_nBrightness, FIELD_INTEGER ),
	DEFINE_FIELD( m_flBrightnessTime, FIELD_FLOAT ),
	DEFINE_KEYFIELD( m_flFrame, FIELD_FLOAT, "frame" ),
	DEFINE_KEYFIELD( m_flFlareAttenuation, FIELD_FLOAT, "FlareAttenuation" ),
	DEFINE_KEYFIELD( m_iFlareType, FIELD_INTEGER, "FlareType" ),
	DEFINE_KEYFIELD( m_flGlowProxySize, FIELD_FLOAT, "GlowProxySize" ),
	DEFINE_KEYFIELD( m_iFlareStyle, FIELD_INTEGER, "FlareStyle" ),
	DEFINE_KEYFIELD( m_strFlare01_texture, FIELD_STRING, "Flare01_texture" ),
	DEFINE_KEYFIELD( m_strFlare01_params, FIELD_STRING, "Flare01_params" ),
	DEFINE_KEYFIELD( m_flFlare01_intensity, FIELD_VECTOR, "Flare01_intensity" ),
	DEFINE_KEYFIELD( m_flFlare01_sizes, FIELD_VECTOR, "Flare01_sizes" ),
	DEFINE_KEYFIELD( m_flFlare01_color, FIELD_COLOR32, "Flare01_color" ),
	DEFINE_KEYFIELD( m_strFlare02_texture, FIELD_STRING, "Flare02_texture" ),
	DEFINE_KEYFIELD( m_strFlare02_params, FIELD_STRING, "Flare02_params" ),
	DEFINE_KEYFIELD( m_flFlare02_intensity, FIELD_VECTOR, "Flare02_intensity" ),
	DEFINE_KEYFIELD( m_flFlare02_sizes, FIELD_VECTOR, "Flare02_sizes" ),
	DEFINE_KEYFIELD( m_flFlare02_color, FIELD_COLOR32, "Flare02_color" ),
	DEFINE_KEYFIELD( m_strFlare03_texture, FIELD_STRING, "Flare03_texture" ),
	DEFINE_KEYFIELD( m_strFlare03_params, FIELD_STRING, "Flare03_params" ),
	DEFINE_KEYFIELD( m_flFlare03_intensity, FIELD_VECTOR, "Flare03_intensity" ),
	DEFINE_KEYFIELD( m_flFlare03_sizes, FIELD_VECTOR, "Flare03_sizes" ),
	DEFINE_KEYFIELD( m_flFlare03_color, FIELD_COLOR32, "Flare03_color" ),
	DEFINE_KEYFIELD( m_strFlare04_texture, FIELD_STRING, "Flare04_texture" ),
	DEFINE_KEYFIELD( m_strFlare04_params, FIELD_STRING, "Flare04_params" ),
	DEFINE_KEYFIELD( m_flFlare04_intensity, FIELD_VECTOR, "Flare04_intensity" ),
	DEFINE_KEYFIELD( m_flFlare04_sizes, FIELD_VECTOR, "Flare04_sizes" ),
	DEFINE_KEYFIELD( m_flFlare04_color, FIELD_COLOR32, "Flare04_color" ),
	DEFINE_KEYFIELD( m_strFlare05_texture, FIELD_STRING, "Flare05_texture" ),
	DEFINE_KEYFIELD( m_strFlare05_params, FIELD_STRING, "Flare05_params" ),
	DEFINE_KEYFIELD( m_flFlare05_intensity, FIELD_VECTOR, "Flare05_intensity" ),
	DEFINE_KEYFIELD( m_flFlare05_sizes, FIELD_VECTOR, "Flare05_sizes" ),
	DEFINE_KEYFIELD( m_flFlare05_color, FIELD_COLOR32, "Flare05_color" ),
	DEFINE_KEYFIELD( m_strFlare06_texture, FIELD_STRING, "Flare06_texture" ),
	DEFINE_KEYFIELD( m_strFlare06_params, FIELD_STRING, "Flare06_params" ),
	DEFINE_KEYFIELD( m_flFlare06_intensity, FIELD_VECTOR, "Flare06_intensity" ),
	DEFINE_KEYFIELD( m_flFlare06_sizes, FIELD_VECTOR, "Flare06_sizes" ),
	DEFINE_KEYFIELD( m_flFlare06_color, FIELD_COLOR32, "Flare06_color" ),
	DEFINE_KEYFIELD( m_strFlare07_texture, FIELD_STRING, "Flare07_texture" ),
	DEFINE_KEYFIELD( m_strFlare07_params, FIELD_STRING, "Flare07_params" ),
	DEFINE_KEYFIELD( m_flFlare07_intensity, FIELD_VECTOR, "Flare07_intensity" ),
	DEFINE_KEYFIELD( m_flFlare07_sizes, FIELD_VECTOR, "Flare07_sizes" ),
	DEFINE_KEYFIELD( m_flFlare07_color, FIELD_COLOR32, "Flare07_color" ),
	DEFINE_KEYFIELD( m_strFlare08_texture, FIELD_STRING, "Flare08_texture" ),
	DEFINE_KEYFIELD( m_strFlare08_params, FIELD_STRING, "Flare08_params" ),
	DEFINE_KEYFIELD( m_flFlare08_intensity, FIELD_VECTOR, "Flare08_intensity" ),
	DEFINE_KEYFIELD( m_flFlare08_sizes, FIELD_VECTOR, "Flare08_sizes" ),
	DEFINE_KEYFIELD( m_flFlare08_color, FIELD_COLOR32, "Flare08_color" ),
	DEFINE_KEYFIELD( m_strFlare09_texture, FIELD_STRING, "Flare09_texture" ),
	DEFINE_KEYFIELD( m_strFlare09_params, FIELD_STRING, "Flare09_params" ),
	DEFINE_KEYFIELD( m_flFlare09_intensity, FIELD_VECTOR, "Flare09_intensity" ),
	DEFINE_KEYFIELD( m_flFlare09_sizes, FIELD_VECTOR, "Flare09_sizes" ),
	DEFINE_KEYFIELD( m_flFlare09_color, FIELD_COLOR32, "Flare09_color" ),
	DEFINE_KEYFIELD( m_strFlare10_texture, FIELD_STRING, "Flare10_texture" ),
	DEFINE_KEYFIELD( m_strFlare10_params, FIELD_STRING, "Flare10_params" ),
	DEFINE_KEYFIELD( m_flFlare10_intensity, FIELD_VECTOR, "Flare10_intensity" ),
	DEFINE_KEYFIELD( m_flFlare10_sizes, FIELD_VECTOR, "Flare10_sizes" ),
	DEFINE_KEYFIELD( m_flFlare10_color, FIELD_COLOR32, "Flare10_color" ),
	DEFINE_KEYFIELD( m_strFlare11_texture, FIELD_STRING, "Flare11_texture" ),
	DEFINE_KEYFIELD( m_strFlare11_params, FIELD_STRING, "Flare11_params" ),
	DEFINE_KEYFIELD( m_flFlare11_intensity, FIELD_VECTOR, "Flare11_intensity" ),
	DEFINE_KEYFIELD( m_flFlare11_sizes, FIELD_VECTOR, "Flare11_sizes" ),
	DEFINE_KEYFIELD( m_flFlare11_color, FIELD_COLOR32, "Flare11_color" ),
	DEFINE_KEYFIELD( m_strFlare12_texture, FIELD_STRING, "Flare12_texture" ),
	DEFINE_KEYFIELD( m_strFlare12_params, FIELD_STRING, "Flare12_params" ),
	DEFINE_KEYFIELD( m_flFlare12_intensity, FIELD_VECTOR, "Flare12_intensity" ),
	DEFINE_KEYFIELD( m_flFlare12_sizes, FIELD_VECTOR, "Flare12_sizes" ),
	DEFINE_KEYFIELD( m_flFlare12_color, FIELD_COLOR32, "Flare12_color" ),
	DEFINE_KEYFIELD( m_strFlare13_texture, FIELD_STRING, "Flare13_texture" ),
	DEFINE_KEYFIELD( m_strFlare13_params, FIELD_STRING, "Flare13_params" ),
	DEFINE_KEYFIELD( m_flFlare13_intensity, FIELD_VECTOR, "Flare13_intensity" ),
	DEFINE_KEYFIELD( m_flFlare13_sizes, FIELD_VECTOR, "Flare13_sizes" ),
	DEFINE_KEYFIELD( m_flFlare13_color, FIELD_COLOR32, "Flare13_color" ),
	DEFINE_KEYFIELD( m_strFlare14_texture, FIELD_STRING, "Flare14_texture" ),
	DEFINE_KEYFIELD( m_strFlare14_params, FIELD_STRING, "Flare14_params" ),
	DEFINE_KEYFIELD( m_flFlare14_intensity, FIELD_VECTOR, "Flare14_intensity" ),
	DEFINE_KEYFIELD( m_flFlare14_sizes, FIELD_VECTOR, "Flare14_sizes" ),
	DEFINE_KEYFIELD( m_flFlare14_color, FIELD_COLOR32, "Flare14_color" ),
	DEFINE_KEYFIELD( m_strFlare15_texture, FIELD_STRING, "Flare15_texture" ),
	DEFINE_KEYFIELD( m_strFlare15_params, FIELD_STRING, "Flare15_params" ),
	DEFINE_KEYFIELD( m_flFlare15_intensity, FIELD_VECTOR, "Flare15_intensity" ),
	DEFINE_KEYFIELD( m_flFlare15_sizes, FIELD_VECTOR, "Flare15_sizes" ),
	DEFINE_KEYFIELD( m_flFlare15_color, FIELD_COLOR32, "Flare15_color" ),
	DEFINE_KEYFIELD( m_strFlare16_texture, FIELD_STRING, "Flare16_texture" ),
	DEFINE_KEYFIELD( m_strFlare16_params, FIELD_STRING, "Flare16_params" ),
	DEFINE_KEYFIELD( m_flFlare16_intensity, FIELD_VECTOR, "Flare16_intensity" ),
	DEFINE_KEYFIELD( m_flFlare16_sizes, FIELD_VECTOR, "Flare16_sizes" ),
	DEFINE_KEYFIELD( m_flFlare16_color, FIELD_COLOR32, "Flare16_color" ),
	DEFINE_KEYFIELD( m_strFlare17_texture, FIELD_STRING, "Flare17_texture" ),
	DEFINE_KEYFIELD( m_strFlare17_params, FIELD_STRING, "Flare17_params" ),
	DEFINE_KEYFIELD( m_flFlare17_intensity, FIELD_VECTOR, "Flare17_intensity" ),
	DEFINE_KEYFIELD( m_flFlare17_sizes, FIELD_VECTOR, "Flare17_sizes" ),
	DEFINE_KEYFIELD( m_flFlare17_color, FIELD_COLOR32, "Flare17_color" ),
	DEFINE_KEYFIELD( m_strFlare18_texture, FIELD_STRING, "Flare18_texture" ),
	DEFINE_KEYFIELD( m_strFlare18_params, FIELD_STRING, "Flare18_params" ),
	DEFINE_KEYFIELD( m_flFlare18_intensity, FIELD_VECTOR, "Flare18_intensity" ),
	DEFINE_KEYFIELD( m_flFlare18_sizes, FIELD_VECTOR, "Flare18_sizes" ),
	DEFINE_KEYFIELD( m_flFlare18_color, FIELD_COLOR32, "Flare18_color" ),
	DEFINE_KEYFIELD( m_strFlare19_texture, FIELD_STRING, "Flare19_texture" ),
	DEFINE_KEYFIELD( m_strFlare19_params, FIELD_STRING, "Flare19_params" ),
	DEFINE_KEYFIELD( m_flFlare19_intensity, FIELD_VECTOR, "Flare19_intensity" ),
	DEFINE_KEYFIELD( m_flFlare19_sizes, FIELD_VECTOR, "Flare19_sizes" ),
	DEFINE_KEYFIELD( m_flFlare19_color, FIELD_COLOR32, "Flare19_color" ),
	DEFINE_KEYFIELD( m_strFlare20_texture, FIELD_STRING, "Flare20_texture" ),
	DEFINE_KEYFIELD( m_strFlare20_params, FIELD_STRING, "Flare20_params" ),
	DEFINE_KEYFIELD( m_flFlare20_intensity, FIELD_VECTOR, "Flare20_intensity" ),
	DEFINE_KEYFIELD( m_flFlare20_sizes, FIELD_VECTOR, "Flare20_sizes" ),
	DEFINE_KEYFIELD( m_flFlare20_color, FIELD_COLOR32, "Flare20_color" ),
	DEFINE_FIELD( m_nStartBrightness, FIELD_INTEGER ),
	DEFINE_FIELD( m_nDestBrightness, FIELD_INTEGER ),
	DEFINE_FIELD( m_flBrightnessTimeStart, FIELD_TIME ),
	DEFINE_FUNCTION( AnimateThink ),
	DEFINE_FUNCTION( ExpandThink ),
	DEFINE_FUNCTION( AnimateUntilDead ),
	DEFINE_FUNCTION( BeginFadeOutThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "HideLensflare", InputHideLensflare ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ShowLensflare", InputShowLensflare ),
	DEFINE_INPUTFUNC( FIELD_VOID, "ToggleLensflare", InputToggleLensflare ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "ColorRedValue", InputColorRedValue ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "ColorGreenValue", InputColorGreenValue ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "ColorBlueValue", InputColorBlueValue ),
END_DATADESC()

IMPLEMENT_SERVERCLASS_ST( CLensflare, DT_Lensflare )
	SendPropEHandle( SENDINFO( m_hAttachedToEntity ) ),
	SendPropInt( SENDINFO( m_nAttachment ), 8 ),
	SendPropFloat( SENDINFO( m_flFlareAttenuation ) ),
	SendPropInt( SENDINFO( m_iFlareType ) ),
	SendPropFloat( SENDINFO( m_flGlowProxySize ) ),
	SendPropInt( SENDINFO( m_iFlareStyle ) ),
	SendPropStringT( SENDINFO( m_strFlare01_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare01_params ) ),
	SendPropVector( SENDINFO( m_flFlare01_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare01_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare01_color ) ),
	SendPropStringT( SENDINFO( m_strFlare02_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare02_params ) ),
	SendPropVector( SENDINFO( m_flFlare02_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare02_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare02_color ) ),
	SendPropStringT( SENDINFO( m_strFlare03_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare03_params ) ),
	SendPropVector( SENDINFO( m_flFlare03_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare03_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare03_color ) ),
	SendPropStringT( SENDINFO( m_strFlare04_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare04_params ) ),
	SendPropVector( SENDINFO( m_flFlare04_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare04_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare04_color ) ),
	SendPropStringT( SENDINFO( m_strFlare05_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare05_params ) ),
	SendPropVector( SENDINFO( m_flFlare05_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare05_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare05_color ) ),
	SendPropStringT( SENDINFO( m_strFlare06_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare06_params ) ),
	SendPropVector( SENDINFO( m_flFlare06_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare06_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare06_color ) ),
	SendPropStringT( SENDINFO( m_strFlare07_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare07_params ) ),
	SendPropVector( SENDINFO( m_flFlare07_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare07_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare07_color ) ),
	SendPropStringT( SENDINFO( m_strFlare08_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare08_params ) ),
	SendPropVector( SENDINFO( m_flFlare08_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare08_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare08_color ) ),
	SendPropStringT( SENDINFO( m_strFlare09_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare09_params ) ),
	SendPropVector( SENDINFO( m_flFlare09_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare09_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare09_color ) ),
	SendPropStringT( SENDINFO( m_strFlare10_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare10_params ) ),
	SendPropVector( SENDINFO( m_flFlare10_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare10_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare10_color ) ),
	SendPropStringT( SENDINFO( m_strFlare11_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare11_params ) ),
	SendPropVector( SENDINFO( m_flFlare11_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare11_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare11_color ) ),
	SendPropStringT( SENDINFO( m_strFlare12_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare12_params ) ),
	SendPropVector( SENDINFO( m_flFlare12_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare12_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare12_color ) ),
	SendPropStringT( SENDINFO( m_strFlare13_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare13_params ) ),
	SendPropVector( SENDINFO( m_flFlare13_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare13_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare13_color ) ),
	SendPropStringT( SENDINFO( m_strFlare14_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare14_params ) ),
	SendPropVector( SENDINFO( m_flFlare14_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare14_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare14_color ) ),
	SendPropStringT( SENDINFO( m_strFlare15_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare15_params ) ),
	SendPropVector( SENDINFO( m_flFlare15_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare15_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare15_color ) ),
	SendPropStringT( SENDINFO( m_strFlare16_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare16_params ) ),
	SendPropVector( SENDINFO( m_flFlare16_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare16_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare16_color ) ),
	SendPropStringT( SENDINFO( m_strFlare17_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare17_params ) ),
	SendPropVector( SENDINFO( m_flFlare17_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare17_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare17_color ) ),
	SendPropStringT( SENDINFO( m_strFlare18_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare18_params ) ),
	SendPropVector( SENDINFO( m_flFlare18_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare18_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare18_color ) ),
	SendPropStringT( SENDINFO( m_strFlare19_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare19_params ) ),
	SendPropVector( SENDINFO( m_flFlare19_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare19_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare19_color ) ),
	SendPropStringT( SENDINFO( m_strFlare20_texture ) ),
	SendPropStringT( SENDINFO( m_strFlare20_params ) ),
	SendPropVector( SENDINFO( m_flFlare20_intensity ) ),
	SendPropVector( SENDINFO( m_flFlare20_sizes ) ),
	SendPropInt( SENDINFO( m_flFlare20_color ) ),
	SendPropFloat( SENDINFO( m_flFrame ), 20, SPROP_ROUNDDOWN, 0.0f, 256.0f ),
	SendPropFloat( SENDINFO( m_flBrightnessTime ), 0, SPROP_NOSCALE ),
	SendPropInt( SENDINFO( m_nBrightness ), 8, SPROP_UNSIGNED ),
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( env_lensflare, CLensflare );

CLensflare::CLensflare()
{
	SetRenderMode( kRenderWorldGlow );
	// Never drawn, but the client draws no flare unless the model is a sprite.
	SetModelName( MAKE_STRING( "sprites/glow02.spr" ) );
}

void CLensflare::Spawn( void )
{
	SetSolid( SOLID_NONE );
	SetMoveType( MOVETYPE_NONE );
	m_flFrame = 0;

	Precache();
	SetModel( STRING( GetModelName() ) );
	CollisionProp()->SetSurroundingBoundsType( USE_GAME_CODE );

	m_flMaxFrame = (float)modelinfo->GetModelFrameCount( GetModel() ) - 1;
	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );

	// With a name it starts off unless spawnflag 1 is set.
	if ( GetEntityName() != NULL_STRING && !( m_spawnflags & SF_SPRITE_STARTON ) )
	{
		TurnOff();
	}
	else
	{
		TurnOn();
	}

	// Worldcraft only sets y rotation, copy to Z
	if ( GetLocalAngles().y != 0 && GetLocalAngles().z == 0 )
	{
		QAngle angles = GetLocalAngles();

		angles.z = angles.y;
		angles.y = 0;

		SetLocalAngles( angles );
	}

	//Set our state
	SetBrightness( m_clrRender->a );
}

void CLensflare::EnableWorldSpaceScale( bool bEnable )
{
}

void CLensflare::ComputeWorldSpaceSurroundingBox( Vector *pVecWorldMins, Vector *pVecWorldMaxs )
{
	pVecWorldMins->Init( -1.0f, -1.0f, -1.0f );
	pVecWorldMaxs->Init( 1.0f, 1.0f, 1.0f );
	*pVecWorldMins += GetAbsOrigin();
	*pVecWorldMaxs += GetAbsOrigin();
}

void CLensflare::SetModel( const char *szModelName )
{
	int index = modelinfo->GetModelIndex( szModelName );
	const model_t *model = modelinfo->GetModel( index );
	if ( model && modelinfo->GetModelType( model ) != mod_sprite )
	{
		Msg( "Setting CLensflare to non-lensflare model %s\n", szModelName ? szModelName : "NULL" );
	}

	UTIL_SetModel( this, szModelName );
}

void CLensflare::Precache( void )
{
	if ( GetModelName() != NULL_STRING )
	{
		PrecacheModel( STRING( GetModelName() ) );
	}
}

void CLensflare::LensflareInit( const char *pSpriteName, const Vector &origin )
{
	SetModelName( MAKE_STRING( pSpriteName ) );
	SetLocalOrigin( origin );
	Spawn();
}

int CLensflare::UpdateTransmitState( void )
{
	if ( GetMoveParent() )
	{
		// we must call ShouldTransmit() if we have a move parent
		return SetTransmitState( FL_EDICT_FULLCHECK );
	}
	else
	{
		return SetTransmitState( FL_EDICT_ALWAYS );
	}
}

int CLensflare::ShouldTransmit( const CCheckTransmitInfo *pInfo )
{
	if ( GetMoveParent() )
	{
		CBaseViewModel *pViewModel = dynamic_cast<CBaseViewModel *>( GetMoveParent() );

		if ( pViewModel )
		{
			return pViewModel->ShouldTransmit( pInfo );
		}
	}

	return FL_EDICT_ALWAYS;
}

void CLensflare::OnRestore()
{
	BaseClass::OnRestore();

	// Reset attachment after save/restore
	if ( GetFollowedEntity() )
	{
		SetAttachment( GetFollowedEntity(), m_nAttachment );
	}
	else
	{
		// Clear attachment
		m_hAttachedToEntity = NULL;
		m_nAttachment = 0;
	}
}

CLensflare *CLensflare::LensflareCreate( const char *pSpriteName, const Vector &origin, bool animate )
{
	CLensflare *pLensflare = CREATE_ENTITY( CLensflare, "env_lensflare" );
	pLensflare->LensflareInit( pSpriteName, origin );
	pLensflare->SetSolid( SOLID_NONE );
	UTIL_SetSize( pLensflare, vec3_origin, vec3_origin );
	pLensflare->SetMoveType( MOVETYPE_NONE );
	if ( animate )
		pLensflare->TurnOn();

	return pLensflare;
}

CLensflare *CLensflare::LensflareCreatePredictable( const char *module, int line, const char *pSpriteName, const Vector &origin, bool animate )
{
	CLensflare *pLensflare = ( CLensflare * )CBaseEntity::CreatePredictedEntityByName( "env_lensflare", module, line );
	if ( pLensflare )
	{
		pLensflare->LensflareInit( pSpriteName, origin );
		pLensflare->SetSolid( SOLID_NONE );
		pLensflare->SetSize( vec3_origin, vec3_origin );
		pLensflare->SetMoveType( MOVETYPE_NONE );
		if ( animate )
			pLensflare->TurnOn();
	}

	return pLensflare;
}

void CLensflare::AnimateThink( void )
{
	SetNextThink( gpGlobals->curtime );
	m_flLastTime = gpGlobals->curtime;
}

void CLensflare::AnimateUntilDead( void )
{
	if ( gpGlobals->curtime > m_flDieTime )
	{
		Remove( );
	}
	else
	{
		AnimateThink();
		SetNextThink( gpGlobals->curtime );
	}
}

void CLensflare::Expand( float scaleSpeed, float fadeSpeed )
{
	m_flSpeed = scaleSpeed;
	m_iHealth = fadeSpeed;
	SetThink( &CLensflare::ExpandThink );

	SetNextThink( gpGlobals->curtime );
	m_flLastTime = gpGlobals->curtime;
}

void CLensflare::ExpandThink( void )
{
	float frametime = gpGlobals->curtime - m_flLastTime;

	int sub = (int)( m_iHealth * frametime );
	if ( sub > m_clrRender->a )
	{
		SetRenderColorA( 0 );
		Remove( );
	}
	else
	{
		SetRenderColorA( m_clrRender->a - sub );
		SetNextThink( gpGlobals->curtime );
		m_flLastTime = gpGlobals->curtime;
	}
}

void CLensflare::Animate( float frames )
{
	m_flFrame += frames;
	if ( m_flFrame > m_flMaxFrame )
	{
		if ( m_spawnflags & SF_SPRITE_ONCE )
		{
			TurnOff();
		}
		else
		{
			if ( m_flMaxFrame > 0 )
				m_flFrame = fmod( m_flFrame, m_flMaxFrame );
		}
	}
}

void CLensflare::SetBrightness( int brightness, float time )
{
	m_nBrightness = brightness;
	m_flBrightnessTime = time;
}

void CLensflare::TurnOff( void )
{
	AddEffects( EF_NODRAW );
	SetNextThink( TICK_NEVER_THINK );
}

void CLensflare::TurnOn( void )
{
	RemoveEffects( EF_NODRAW );
	if ( m_flMaxFrame > 1.0 || ( m_spawnflags & SF_SPRITE_ONCE ) )
	{
		SetThink( &CLensflare::AnimateThink );
		SetNextThink( gpGlobals->curtime );
		m_flLastTime = gpGlobals->curtime;
	}
	m_flFrame = 0;
}

void CLensflare::Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	int on = !IsEffectActive( EF_NODRAW );
	if ( ShouldToggle( useType, on ) )
	{
		if ( on )
		{
			TurnOff();
		}
		else
		{
			TurnOn();
		}
	}
}

void CLensflare::InputHideLensflare( inputdata_t &inputdata )
{
	TurnOff();
}

void CLensflare::InputShowLensflare( inputdata_t &inputdata )
{
	TurnOn();
}

void CLensflare::InputColorRedValue( inputdata_t &inputdata )
{
	int nNewColor = clamp( FastFloatToSmallInt( inputdata.value.Float() ), 0, 255 );
	SetColor( nNewColor, m_clrRender->g, m_clrRender->b );
}

void CLensflare::InputColorGreenValue( inputdata_t &inputdata )
{
	int nNewColor = clamp( FastFloatToSmallInt( inputdata.value.Float() ), 0, 255 );
	SetColor( m_clrRender->r, nNewColor, m_clrRender->b );
}

void CLensflare::InputColorBlueValue( inputdata_t &inputdata )
{
	int nNewColor = clamp( FastFloatToSmallInt( inputdata.value.Float() ), 0, 255 );
	SetColor( m_clrRender->r, m_clrRender->g, nNewColor );
}

void CLensflare::InputToggleLensflare( inputdata_t &inputdata )
{
	if ( !IsEffectActive( EF_NODRAW ) )
	{
		TurnOff();
	}
	else
	{
		TurnOn();
	}
}

#endif // !CLIENT_DLL

#ifdef CLIENT_DLL

ConVar bms_lf_enabled( "bms_lf_enabled", "1", FCVAR_ARCHIVE );
ConVar bms_lf_enable_reflection( "bms_lf_enable_reflection", "1", 0 );	// not used

extern bool g_bRenderingScreenshot;
extern ConVar r_drawviewmodel;

enum LensflareShape_t
{
	LENSFLARE_SHAPE_NONE = 0,
	LENSFLARE_SHAPE_CLA,
	LENSFLARE_SHAPE_BOW,
	LENSFLARE_SHAPE_RAY,
	LENSFLARE_SHAPE_DISKH,
};

#line 991

#define CLensflare C_Lensflare

BEGIN_PREDICTION_DATA( CLensflare )
	DEFINE_PRED_FIELD( m_hAttachedToEntity, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_nAttachment, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flFrame, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flBrightnessTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_nBrightness, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_FIELD( m_flLastTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxFrame, FIELD_FLOAT ),
	DEFINE_FIELD( m_flDieTime, FIELD_FLOAT ),
END_PREDICTION_DATA()
#undef CLensflare

IMPLEMENT_CLIENTCLASS( C_Lensflare, DT_Lensflare, CLensflare )

BEGIN_RECV_TABLE( C_Lensflare, DT_Lensflare )
	RecvPropEHandle( RECVINFO( m_hAttachedToEntity ) ),
	RecvPropInt( RECVINFO( m_nAttachment ) ),
	RecvPropFloat( RECVINFO( m_flFlareAttenuation ) ),
	RecvPropInt( RECVINFO( m_iFlareType ) ),
	RecvPropFloat( RECVINFO( m_flGlowProxySize ) ),
	RecvPropInt( RECVINFO( m_iFlareStyle ) ),
	RecvPropString( RECVINFO( m_strFlare01_texture ) ),
	RecvPropString( RECVINFO( m_strFlare01_params ) ),
	RecvPropVector( RECVINFO( m_flFlare01_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare01_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare01_color ) ),
	RecvPropString( RECVINFO( m_strFlare02_texture ) ),
	RecvPropString( RECVINFO( m_strFlare02_params ) ),
	RecvPropVector( RECVINFO( m_flFlare02_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare02_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare02_color ) ),
	RecvPropString( RECVINFO( m_strFlare03_texture ) ),
	RecvPropString( RECVINFO( m_strFlare03_params ) ),
	RecvPropVector( RECVINFO( m_flFlare03_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare03_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare03_color ) ),
	RecvPropString( RECVINFO( m_strFlare04_texture ) ),
	RecvPropString( RECVINFO( m_strFlare04_params ) ),
	RecvPropVector( RECVINFO( m_flFlare04_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare04_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare04_color ) ),
	RecvPropString( RECVINFO( m_strFlare05_texture ) ),
	RecvPropString( RECVINFO( m_strFlare05_params ) ),
	RecvPropVector( RECVINFO( m_flFlare05_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare05_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare05_color ) ),
	RecvPropString( RECVINFO( m_strFlare06_texture ) ),
	RecvPropString( RECVINFO( m_strFlare06_params ) ),
	RecvPropVector( RECVINFO( m_flFlare06_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare06_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare06_color ) ),
	RecvPropString( RECVINFO( m_strFlare07_texture ) ),
	RecvPropString( RECVINFO( m_strFlare07_params ) ),
	RecvPropVector( RECVINFO( m_flFlare07_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare07_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare07_color ) ),
	RecvPropString( RECVINFO( m_strFlare08_texture ) ),
	RecvPropString( RECVINFO( m_strFlare08_params ) ),
	RecvPropVector( RECVINFO( m_flFlare08_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare08_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare08_color ) ),
	RecvPropString( RECVINFO( m_strFlare09_texture ) ),
	RecvPropString( RECVINFO( m_strFlare09_params ) ),
	RecvPropVector( RECVINFO( m_flFlare09_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare09_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare09_color ) ),
	RecvPropString( RECVINFO( m_strFlare10_texture ) ),
	RecvPropString( RECVINFO( m_strFlare10_params ) ),
	RecvPropVector( RECVINFO( m_flFlare10_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare10_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare10_color ) ),
	RecvPropString( RECVINFO( m_strFlare11_texture ) ),
	RecvPropString( RECVINFO( m_strFlare11_params ) ),
	RecvPropVector( RECVINFO( m_flFlare11_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare11_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare11_color ) ),
	RecvPropString( RECVINFO( m_strFlare12_texture ) ),
	RecvPropString( RECVINFO( m_strFlare12_params ) ),
	RecvPropVector( RECVINFO( m_flFlare12_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare12_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare12_color ) ),
	RecvPropString( RECVINFO( m_strFlare13_texture ) ),
	RecvPropString( RECVINFO( m_strFlare13_params ) ),
	RecvPropVector( RECVINFO( m_flFlare13_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare13_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare13_color ) ),
	RecvPropString( RECVINFO( m_strFlare14_texture ) ),
	RecvPropString( RECVINFO( m_strFlare14_params ) ),
	RecvPropVector( RECVINFO( m_flFlare14_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare14_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare14_color ) ),
	RecvPropString( RECVINFO( m_strFlare15_texture ) ),
	RecvPropString( RECVINFO( m_strFlare15_params ) ),
	RecvPropVector( RECVINFO( m_flFlare15_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare15_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare15_color ) ),
	RecvPropString( RECVINFO( m_strFlare16_texture ) ),
	RecvPropString( RECVINFO( m_strFlare16_params ) ),
	RecvPropVector( RECVINFO( m_flFlare16_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare16_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare16_color ) ),
	RecvPropString( RECVINFO( m_strFlare17_texture ) ),
	RecvPropString( RECVINFO( m_strFlare17_params ) ),
	RecvPropVector( RECVINFO( m_flFlare17_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare17_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare17_color ) ),
	RecvPropString( RECVINFO( m_strFlare18_texture ) ),
	RecvPropString( RECVINFO( m_strFlare18_params ) ),
	RecvPropVector( RECVINFO( m_flFlare18_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare18_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare18_color ) ),
	RecvPropString( RECVINFO( m_strFlare19_texture ) ),
	RecvPropString( RECVINFO( m_strFlare19_params ) ),
	RecvPropVector( RECVINFO( m_flFlare19_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare19_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare19_color ) ),
	RecvPropString( RECVINFO( m_strFlare20_texture ) ),
	RecvPropString( RECVINFO( m_strFlare20_params ) ),
	RecvPropVector( RECVINFO( m_flFlare20_intensity ) ),
	RecvPropVector( RECVINFO( m_flFlare20_sizes ) ),
	RecvPropInt( RECVINFO( m_flFlare20_color ) ),
	RecvPropFloat( RECVINFO( m_flFrame ) ),
	RecvPropFloat( RECVINFO( m_flBrightnessTime ) ),
	RecvPropInt( RECVINFO( m_nBrightness ) ),
END_RECV_TABLE()

LINK_ENTITY_TO_CLASS( env_lensflare, C_Lensflare );

C_Lensflare::C_Lensflare()
{
	m_bInitialized = false;
	SetRenderMode( kRenderWorldGlow );
	SetModelName( MAKE_STRING( "sprites/glow02.spr" ) );
}

void C_Lensflare::Spawn( void )
{
	SetSolid( SOLID_NONE );
	SetMoveType( MOVETYPE_NONE );
	m_flFrame = 0;

	Precache();
	SetModel( STRING( GetModelName() ) );
	CollisionProp()->SetSurroundingBoundsType( USE_GAME_CODE );

	m_flMaxFrame = (float)modelinfo->GetModelFrameCount( GetModel() ) - 1;
	AddEffects( EF_NOSHADOW | EF_NORECEIVESHADOW );

	SetNextClientThink( CLIENT_THINK_ALWAYS );

	TurnOn();

	// Worldcraft only sets y rotation, copy to Z
	if ( GetLocalAngles().y != 0 && GetLocalAngles().z == 0 )
	{
		QAngle angles = GetLocalAngles();

		angles.z = angles.y;
		angles.y = 0;

		SetLocalAngles( angles );
	}

	//Set our state
	SetBrightness( m_clrRender->a );

	m_nStartBrightness = m_nDestBrightness = m_nBrightness;
}

void C_Lensflare::EnableWorldSpaceScale( bool bEnable )
{
}

void C_Lensflare::SetModel( const char *szModelName )
{
	int index = modelinfo->GetModelIndex( szModelName );
	const model_t *model = modelinfo->GetModel( index );
	if ( model && modelinfo->GetModelType( model ) != mod_sprite )
	{
		Msg( "Setting CLensflare to non-lensflare model %s\n", szModelName ? szModelName : "NULL" );
	}

	BaseClass::SetModel( szModelName );
}

void C_Lensflare::Precache( void )
{
	if ( GetModelName() != NULL_STRING )
	{
		PrecacheModel( STRING( GetModelName() ) );
	}
}

void C_Lensflare::LensflareInit( const char *pSpriteName, const Vector &origin )
{
	SetModelName( MAKE_STRING( pSpriteName ) );
	SetLocalOrigin( origin );
	Spawn();
}

C_Lensflare *C_Lensflare::LensflareCreatePredictable( const char *module, int line, const char *pSpriteName, const Vector &origin, bool animate )
{
	C_Lensflare *pLensflare = ( C_Lensflare * )C_BaseEntity::CreatePredictedEntityByName( "env_lensflare", module, line );
	if ( pLensflare )
	{
		pLensflare->LensflareInit( pSpriteName, origin );
		pLensflare->SetSolid( SOLID_NONE );
		pLensflare->SetSize( vec3_origin, vec3_origin );
		pLensflare->SetMoveType( MOVETYPE_NONE );
		if ( animate )
			pLensflare->TurnOn();
	}

	return pLensflare;
}

void C_Lensflare::AnimateThink( void )
{
	SetNextThink( gpGlobals->curtime );
	m_flLastTime = gpGlobals->curtime;
}

void C_Lensflare::AnimateUntilDead( void )
{
	if ( gpGlobals->curtime > m_flDieTime )
	{
		Remove( );
	}
	else
	{
		AnimateThink();
		SetNextThink( gpGlobals->curtime );
	}
}

void C_Lensflare::Expand( float scaleSpeed, float fadeSpeed )
{
	m_flSpeed = scaleSpeed;
	m_iHealth = fadeSpeed;
	SetThink( &C_Lensflare::ExpandThink );

	SetNextThink( gpGlobals->curtime );
	m_flLastTime = gpGlobals->curtime;
}

void C_Lensflare::ExpandThink( void )
{
	float frametime = gpGlobals->curtime - m_flLastTime;

	int sub = (int)( m_iHealth * frametime );
	if ( sub > m_clrRender->a )
	{
		SetRenderColorA( 0 );
		Remove( );
	}
	else
	{
		SetRenderColorA( m_clrRender->a - sub );
		SetNextThink( gpGlobals->curtime );
		m_flLastTime = gpGlobals->curtime;
	}
}

void C_Lensflare::Animate( float frames )
{
	m_flFrame += frames;
	if ( m_flFrame > m_flMaxFrame )
	{
		if ( m_flMaxFrame > 0 )
			m_flFrame = fmod( m_flFrame, m_flMaxFrame );
	}
}

void C_Lensflare::SetBrightness( int brightness, float time )
{
	m_nBrightness = brightness;
	m_flBrightnessTime = time;
}

void C_Lensflare::TurnOff( void )
{
	AddEffects( EF_NODRAW );
	SetNextThink( TICK_NEVER_THINK );
}

void C_Lensflare::TurnOn( void )
{
	RemoveEffects( EF_NODRAW );
	if ( m_flMaxFrame > 1.0 )
	{
		SetThink( &C_Lensflare::AnimateThink );
		SetNextThink( gpGlobals->curtime );
		m_flLastTime = gpGlobals->curtime;
	}
	m_flFrame = 0;
}

void C_Lensflare::GetRenderBounds( Vector &vecMins, Vector &vecMaxs )
{
	vecMins.Init( -1.0f, -1.0f, -1.0f );
	vecMaxs.Init( 1.0f, 1.0f, 1.0f );
}

int C_Lensflare::GetRenderBrightness( void )
{
	//See if we're done scaling
	if ( ( m_flBrightnessTime == 0 ) || ( ( m_flBrightnessTimeStart + m_flBrightnessTime ) < gpGlobals->curtime ) )
	{
		return m_nBrightness;
	}

	//Get our percentage
	float timeDelta = ( gpGlobals->curtime - m_flBrightnessTimeStart ) / m_flBrightnessTime;

	float brightness = ( (float) m_nStartBrightness + ( (float) ( m_nDestBrightness - m_nStartBrightness ) * timeDelta ) );

	//Return the result
	return (int) brightness;
}

LensflareData_t::LensflareData_t()
{
	m_pszTexture = "";
	m_vecIntensity.Init( 0.0f, 0.0f, 0.0f );
	m_vecSizes.Init( 0.0f, 0.0f, 0.0f );
	m_pszParams = "";
	m_Color.r = 0;
	m_Color.g = 0;
	m_Color.b = 0;
	m_Color.a = 255;
	m_bEnabled = false;
}

void C_Lensflare::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	SetNextClientThink( CLIENT_THINK_ALWAYS );
	if ( updateType == DATA_UPDATE_CREATED )
	{
		m_nStartBrightness = m_nDestBrightness = m_nBrightness;
	}

	UpdateVisibility();

	if ( !m_bInitialized )
	{
		m_bInitialized = true;

#define ADD_LENSFLARE_DATA( idx ) \
		{ \
			LensflareData_t flare; \
			flare.m_pszTexture = m_strFlare##idx##_texture; \
			flare.m_vecIntensity = m_flFlare##idx##_intensity; \
			flare.m_vecSizes = m_flFlare##idx##_sizes; \
			flare.m_pszParams = m_strFlare##idx##_params; \
			flare.m_Color = m_flFlare##idx##_color; \
			m_Flares.AddToTail( flare ); \
		}

		ADD_LENSFLARE_DATA( 01 );
		ADD_LENSFLARE_DATA( 02 );
		ADD_LENSFLARE_DATA( 03 );
		ADD_LENSFLARE_DATA( 04 );
		ADD_LENSFLARE_DATA( 05 );
		ADD_LENSFLARE_DATA( 06 );
		ADD_LENSFLARE_DATA( 07 );
		ADD_LENSFLARE_DATA( 08 );
		ADD_LENSFLARE_DATA( 09 );
		ADD_LENSFLARE_DATA( 10 );
		ADD_LENSFLARE_DATA( 11 );
		ADD_LENSFLARE_DATA( 12 );
		ADD_LENSFLARE_DATA( 13 );
		ADD_LENSFLARE_DATA( 14 );
		ADD_LENSFLARE_DATA( 15 );
		ADD_LENSFLARE_DATA( 16 );
		ADD_LENSFLARE_DATA( 17 );
		ADD_LENSFLARE_DATA( 18 );
		ADD_LENSFLARE_DATA( 19 );
		ADD_LENSFLARE_DATA( 20 );
#undef ADD_LENSFLARE_DATA

		for ( int i = 0; i < m_Flares.Count(); i++ )
		{
			if ( m_Flares[i].m_pszTexture[0] && ( m_Flares[i].m_vecIntensity.x > 0.00001f || m_Flares[i].m_vecIntensity.y > 0.00001f || m_Flares[i].m_vecIntensity.z > 0.00001f ) )
			{
				m_Flares[i].m_bEnabled = true;
				m_Flares[i].m_Material.Init( m_Flares[i].m_pszTexture, TEXTURE_GROUP_CLIENT_EFFECTS );
				if ( !m_Flares[i].m_Material.IsValid() )
					m_Flares[i].m_bEnabled = false;
				else
					m_Flares[i].m_Material->Refresh();

				if ( !ParseFlareParams( &m_Flares[i] ) )
					m_Flares[i].m_bEnabled = false;
			}
			else
			{
				m_Flares[i].m_bEnabled = false;
			}
		}

		if ( m_iFlareType == 1 )
			g_NewPostProcess.AddLensflare( this );
	}
}

void C_Lensflare::Release( void )
{
	if ( m_iFlareType == 1 )
		g_NewPostProcess.RemoveLensflare( this );

	for ( int i = 0; i < m_Flares.Count(); i++ )
	{
		if ( m_Flares[i].m_Material.IsValid() )
			m_Flares[i].m_Material.Shutdown();
	}

	BaseClass::Release();
}

void C_Lensflare::ClientThink( void )
{
	BaseClass::ClientThink();

	if ( m_nBrightness != m_nDestBrightness )
	{
		m_nStartBrightness		= m_nDestBrightness;
		m_nDestBrightness		= m_nBrightness;
		m_flBrightnessTimeStart = gpGlobals->curtime;
	}
}

const Vector& C_Lensflare::GetRenderOrigin()
{
	static Vector vOrigin;
	vOrigin = GetAbsOrigin();

	if ( m_hAttachedToEntity )
	{
		C_BaseEntity *ent = m_hAttachedToEntity->GetBaseEntity();
		if ( ent )
		{
			QAngle dummyAngles;
			ent->GetAttachment( m_nAttachment, vOrigin, dummyAngles );
		}
	}

	return vOrigin;
}

static inline bool GetFlareParamsLength( const char *pszParams, int &nLength )
{
	for ( nLength = 0; nLength != 64; nLength++ )
	{
		if ( pszParams[nLength] == '\0' )
			return true;
	}
	return false;
}

// Shapes of FlareNN_params. Widths, heights and offsets are in percent of the screen height.
//	DISK pos width height [1]		pos: 0 = on the light, 1 = screen centre, 2 = mirrored. A last "1" turns
//									the quad with the light, around the middle of its bottom edge. CLA = DISK.
//	DISKH pos width height offset	top edge stays offset above the light, only the sideways place follows pos
//	BOW width						square, side = width * distance from light to screen centre, stands on the light
//	RAY width height				centred on the light
// Anything else hides the layer without a message, as do 64 or more characters or a word of 16 or more.
bool C_Lensflare::ParseFlareParams( LensflareData_t *pFlare )
{
	const char *pszParams = pFlare->m_pszParams;

	int nLength;
	if ( !GetFlareParamsLength( pszParams, nLength ) )
		return false;

	char szTokens[5][16];
	int nTokens = 0;
	int nChar = 0;
	bool bInToken = false;

	for ( int i = 0; i < nLength; i++ )
	{
		char c = pszParams[i];
		if ( c == ' ' )
		{
			if ( bInToken )
			{
				bInToken = false;
				nTokens++;
			}
		}
		else
		{
			if ( !bInToken )
			{
				bInToken = true;
				nChar = 0;
			}

			if ( nTokens >= 5 )
				return false;
			if ( nChar + 1 >= 16 )
				return false;

			szTokens[nTokens][nChar] = c;
			szTokens[nTokens][nChar + 1] = '\0';
			nChar++;
		}
	}

	if ( bInToken )
		nTokens++;

	if ( nTokens <= 0 )
		return false;

	for ( int i = nTokens; i < 5; i++ )
		szTokens[i][0] = '\0';

	if ( !strcmp( "CLA", szTokens[0] ) || !strcmp( "DISK", szTokens[0] ) )
	{
		pFlare->m_nShape = LENSFLARE_SHAPE_CLA;
		if ( nTokens < 4 || nTokens > 5 )
			return false;

		pFlare->m_Params.m_Disk.m_flPosition = atof( szTokens[1] );
		pFlare->m_Params.m_Disk.m_flWidth = atof( szTokens[2] );
		pFlare->m_Params.m_Disk.m_flHeight = atof( szTokens[3] );
		pFlare->m_Params.m_Disk.m_bRotate = false;
		if ( nTokens == 5 && szTokens[4][0] == '1' && szTokens[4][1] == '\0' )
			pFlare->m_Params.m_Disk.m_bRotate = true;
		return true;
	}
	else if ( !strcmp( "DISKH", szTokens[0] ) )
	{
		pFlare->m_nShape = LENSFLARE_SHAPE_DISKH;
		if ( nTokens != 5 )
			return false;

		pFlare->m_Params.m_DiskH.m_flPosition = atof( szTokens[1] );
		pFlare->m_Params.m_DiskH.m_flWidth = atof( szTokens[2] );
		pFlare->m_Params.m_DiskH.m_flHeight = atof( szTokens[3] );
		pFlare->m_Params.m_DiskH.m_flOffset = atof( szTokens[4] );
		return true;
	}
	else if ( !strcmp( "BOW", szTokens[0] ) )
	{
		if ( nTokens != 2 )
			return false;

		pFlare->m_nShape = LENSFLARE_SHAPE_BOW;
		pFlare->m_Params.m_Bow.m_flWidth = atof( szTokens[1] );
		return true;
	}
	else if ( !strcmp( "RAY", szTokens[0] ) )
	{
		pFlare->m_nShape = LENSFLARE_SHAPE_RAY;
		if ( nTokens != 3 )
			return false;

		pFlare->m_Params.m_Ray.m_flWidth = atof( szTokens[1] );
		pFlare->m_Params.m_Ray.m_flHeight = atof( szTokens[2] );
		return true;
	}

	pFlare->m_nShape = LENSFLARE_SHAPE_NONE;
	return false;
}

void LensflareWorldToScreen( const Vector &vecWorld, const Vector2D &vecScreen, Vector2D &vecOut )
{
	CMatRenderContextPtr pRenderContext( materials );

	VMatrix matView, matProj, matViewProj;
	pRenderContext->GetMatrix( MATERIAL_VIEW, &matView );
	pRenderContext->GetMatrix( MATERIAL_PROJECTION, &matProj );
	MatrixMultiply( matProj, matView, matViewProj );

	Vector4D vecIn;
	vecIn.x = vecWorld.x;
	vecIn.y = vecWorld.y;
	vecIn.z = vecWorld.z;
	vecIn.w = 1.0f;
	Vector4D vecClip;
	Vector4DMultiply( matViewProj, vecIn, vecClip );

	float x = vecClip.x / vecClip.w;
	float y = vecClip.y / vecClip.w;
	vecOut = Vector2D( ( x + 1.0f ) * 0.5f * vecScreen.x, vecScreen.y - ( y + 1.0f ) * 0.5f * vecScreen.y );
}

void LensflareRotatePoint( float flCenterX, float flCenterY, float flAngle, Vector2D &vecPoint, Vector2D &vecOut )
{
	float s, c;
#ifdef WIN32
	SinCos( flAngle, &s, &c );
#elif defined(OSX)
	__sincosf( flAngle, &s, &c );
#else
	sincosf( flAngle, &s, &c );
#endif

	float dx = vecPoint.x - flCenterX;
	float dy = vecPoint.y - flCenterY;
	vecPoint.x = c * dx + flCenterX - s * dy;
	vecPoint.y = dx * s + dy * c + flCenterY;
	vecOut = vecPoint;
}

void C_Lensflare::DrawFlareQuad( IMaterial *pMaterial, int x, int y, int w, int h, const unsigned char *color, float flAngle )
{
	CMatRenderContextPtr pRenderContext( g_pMaterialSystem );

	if ( w <= 0 || h <= 0 )
		return;

	pRenderContext->MatrixMode( MATERIAL_VIEW );
	pRenderContext->PushMatrix();
	pRenderContext->LoadIdentity();

	pRenderContext->MatrixMode( MATERIAL_PROJECTION );
	pRenderContext->PushMatrix();
	pRenderContext->LoadIdentity();

	pRenderContext->Bind( pMaterial );
	CMeshBuilder meshBuilder;
	IMesh *pMesh = pRenderContext->GetDynamicMesh( true );
	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

	float flLeft = x - 0.5f;
	float flRight = ( x + w ) - 0.5f;
	float flTop = y - 0.5f;
	float flBottom = ( y + h ) - 0.5f;

	int vx, vy, vw, vh;
	pRenderContext->GetViewport( vx, vy, vw, vh );

	flRight = 2.0f * flRight / vw - 1.0f;
	flLeft = 2.0f * flLeft / vw - 1.0f;
	float flCenterX = flLeft + ( flRight - flLeft ) * 0.5;
	flBottom = -2.0f * flBottom / vh + 1.0f;
	flTop = -2.0f * flTop / vh + 1.0f;

	for ( int i = 0; i < 4; i++ )
	{
		Vector2D vecPoint;
		vecPoint.x = ( i == 0 || i == 3 ) ? flLeft : flRight;
		if ( !( i & 2 ) )
			vecPoint.y = flTop;
		else
			vecPoint.y = flBottom;
		Vector2D vecRotated;
		LensflareRotatePoint( flCenterX, flBottom, flAngle, vecPoint, vecRotated );

		meshBuilder.Position3f( vecRotated.x, vecRotated.y, 0.0f );
		meshBuilder.Color4ubv( color );
		meshBuilder.Normal3f( 0.0f, 0.0f, 1.0f );
		meshBuilder.TexCoord2f( 0, ( i == 0 || i == 3 ) ? 0.0f : 1.0f, ( i & 2 ) ? 1.0f : 0.0f );
		meshBuilder.TangentS3f( 0.0f, 1.0f, 0.0f );
		meshBuilder.TangentT3f( 1.0f, 0.0f, 0.0f );
		meshBuilder.AdvanceVertex();
	}

	meshBuilder.End();
	pMesh->Draw();

	pRenderContext->MatrixMode( MATERIAL_VIEW );
	pRenderContext->PopMatrix();

	pRenderContext->MatrixMode( MATERIAL_PROJECTION );
	pRenderContext->PopMatrix();
}

static float InterpolateFlareValue( float flDist, float flQuarter, float flHalfHeight, float flNear, float flMiddle, float flFar )
{
	if ( flDist < flQuarter )
	{
		return ( ( flMiddle - flNear ) / flQuarter ) * flDist + flNear;
	}
	else if ( flDist >= flQuarter && flDist <= flHalfHeight )
	{
		float flSlope = ( flFar - flMiddle ) / flQuarter;
		return ( flMiddle - flSlope * flQuarter ) + flSlope * flDist;
	}
	return flFar;
}

void C_Lensflare::DrawFlare( float flBrightness, Vector vecOrigin, LensflareData_t *pFlare, const Vector2D &vecScreen )
{
	color32 color = pFlare->m_Color;

	CMatRenderContextPtr pRenderContext( materials );

	float flPos;
	if ( pFlare->m_nShape == LENSFLARE_SHAPE_CLA )
		flPos = pFlare->m_Params.m_Disk.m_flPosition;
	else if ( pFlare->m_nShape == LENSFLARE_SHAPE_DISKH )
		flPos = pFlare->m_Params.m_DiskH.m_flPosition;
	else
		flPos = 0.0f;

	Vector vecCamera;
	pRenderContext->GetWorldSpaceCameraPosition( &vecCamera );

	Vector2D vecFlare;
	LensflareWorldToScreen( vecOrigin, vecScreen, vecFlare );

	Vector2D vecCenter( vecScreen.x * 0.5f, vecScreen.y * 0.5f );
	float dx = vecCenter.x - vecFlare.x;
	float dy = vecCenter.y - vecFlare.y;
	float flX = flPos * dx + vecFlare.x;
	float flY = flPos * dy + vecFlare.y;
	float flDist = sqrt( dx * dx + dy * dy );
	float flQuarter = vecScreen.y * 0.25f;

	float flIntensityX = pFlare->m_vecIntensity.x;
	float flIntensityY = pFlare->m_vecIntensity.y;
	float flIntensityZ = pFlare->m_vecIntensity.z;
	float flSizeX = pFlare->m_vecSizes.x;
	float flSizeY = pFlare->m_vecSizes.y;
	float flSizeZ = pFlare->m_vecSizes.z;
	float flIntensity = InterpolateFlareValue( flDist, flQuarter, vecCenter.y, flIntensityX, flIntensityY, flIntensityZ );
	float flSize = InterpolateFlareValue( flDist, flQuarter, vecCenter.y, flSizeX, flSizeY, flSizeZ );
	if ( flIntensity < 0.0f )
		flIntensity = 0.0f;

	unsigned char drawColor[4];

	flY = vecScreen.y - flY;

	flIntensity *= flBrightness;
	float r = (float)(unsigned int)color.r * flIntensity;
	float g = (float)(unsigned int)color.g * flIntensity;
	float b = (float)(unsigned int)color.b * flIntensity;
	if ( r > 255.0f )
		r = 255.0f;
	if ( g > 255.0f )
		g = 255.0f;
	if ( b > 255.0f )
		b = 255.0f;
	drawColor[0] = (int)r;
	drawColor[1] = (int)g;
	drawColor[2] = (int)b;
	drawColor[3] = 255;

	if ( pFlare->m_nShape == LENSFLARE_SHAPE_CLA || pFlare->m_nShape == LENSFLARE_SHAPE_RAY || pFlare->m_nShape == LENSFLARE_SHAPE_DISKH )
	{
		float flWidth = 0.0f;
		float flHeight = 0.0f;
		float flAngle = 0.0f;

		if ( pFlare->m_nShape == LENSFLARE_SHAPE_CLA )
		{
			flWidth = pFlare->m_Params.m_Disk.m_flWidth;
			flHeight = pFlare->m_Params.m_Disk.m_flHeight;
		}
		else if ( pFlare->m_nShape == LENSFLARE_SHAPE_DISKH )
		{
			flWidth = pFlare->m_Params.m_DiskH.m_flWidth;
			flHeight = pFlare->m_Params.m_DiskH.m_flHeight;
		}
		else if ( pFlare->m_nShape == LENSFLARE_SHAPE_RAY )
		{
			flWidth = pFlare->m_Params.m_Ray.m_flWidth;
			flHeight = pFlare->m_Params.m_Ray.m_flHeight;
		}
		flWidth = vecScreen.y * flWidth * 0.01f * flSize;
		flHeight = vecScreen.y * flHeight * 0.01f * flSize;

		float y;
		if ( pFlare->m_nShape == LENSFLARE_SHAPE_CLA && pFlare->m_Params.m_Disk.m_bRotate )
		{
			flAngle = atan2f( vecFlare.y - vecCenter.y, vecFlare.x - vecCenter.x );
			if ( pFlare->m_Params.m_Disk.m_flPosition >= 0.0f )
				flAngle -= 1.5708f;
			else
				flAngle += 1.5708f;
			y = ( vecScreen.y - flY ) - flHeight;
		}
		else if ( pFlare->m_nShape == LENSFLARE_SHAPE_DISKH )
		{
			y = vecFlare.y - pFlare->m_Params.m_DiskH.m_flOffset * vecScreen.y * 0.01f;
		}
		else
		{
			y = ( vecScreen.y - flY ) - flHeight * 0.5f;
		}

		DrawFlareQuad( pFlare->m_Material, (int)( flX - flWidth * 0.5f ), (int)y, (int)flWidth, (int)flHeight, drawColor, -flAngle );
	}
	else if ( pFlare->m_nShape == LENSFLARE_SHAPE_BOW )
	{
		float flWidth = flDist * pFlare->m_Params.m_Bow.m_flWidth;
		float flAngle = atan2f( vecFlare.y - vecCenter.y, vecFlare.x - vecCenter.x ) - 1.5708f;
		DrawFlareQuad( pFlare->m_Material, (int)( flX - flWidth * 0.5f ), (int)( ( vecScreen.y - flY ) - flWidth ), (int)flWidth, (int)flWidth, drawColor, -flAngle );
	}
}

float C_Lensflare::GetFlareVisibility( CEngineSprite *pSprite, const Vector &vecOrigin )
{
	pixelvis_queryparams_t params;
	params.Init( vecOrigin, m_flGlowProxySize, SpriteAspect( pSprite ) );
	return PixelVisibility_FractionVisible( params, &m_queryHandle );
}

int C_Lensflare::DrawLensflare( int flags )
{
	VPROF_BUDGET( "CLensflare::DrawModel", VPROF_BUDGETGROUP_PARTICLE_RENDERING );

	//See if we should draw
	// IsScopeZoomed never returns true, see bms_viewrender.h.
	if ( !IsVisible() || !m_bReadyToDraw || GetBlackMesaViewRender()->IsScopeZoomed() )
		return 0;

	if ( !bms_lf_enabled.GetBool() )
		return 0;

	if ( g_bRenderingScreenshot || !r_drawviewmodel.GetBool() )
	{
		C_BaseViewModel *vm = dynamic_cast< C_BaseViewModel * >( GetMoveParent() );
		if ( vm )
		{
			return 0;
		}
	}

	//Must be a sprite
	if ( modelinfo->GetModelType( GetModel() ) != mod_sprite )
		return 0;

	if ( !m_bInitialized )
		return 0;

	CMatRenderContextPtr pRenderContext( materials );

	Vector vecCamera;
	pRenderContext->GetWorldSpaceCameraPosition( &vecCamera );

	Vector vecOrigin;
	if ( m_iFlareType == 0 )
	{
		vecOrigin = GetAbsOrigin();
	}
	else if ( m_iFlareType == 1 )
	{
		QAngle angles = GetAbsAngles();
		angles.x = -angles.x;
		angles.y = angles.z;
		angles.z = 0;

		Vector vecForward;
		AngleVectors( angles, &vecForward );

		float flZFar = view->GetZFar();
		float flDist = MAX( flZFar - 32.0f, flZFar * 0.875f );
		vecOrigin = vecCamera - vecForward * flDist;
	}
	else
	{
		return 0;
	}

	float flVisibility;
	{
		const model_t *pModel = GetModel();
		C_BaseEntity *pAttach = m_hAttachedToEntity.Get();
		int nAttachment = m_nAttachment;
		CEngineSprite *psprite = ( CEngineSprite * )modelinfo->GetModelExtraData( pModel );
		if ( !psprite )
			return 0;

		Vector effect_origin;
		VectorCopy( vecOrigin, effect_origin );

		// Use attachment point
		if ( pAttach )
		{
			C_BaseEntity *ent = pAttach->GetBaseEntity();
			if ( ent )
			{
				// don't draw viewmodel effects in reflections
				if ( CurrentViewID() == VIEW_REFLECTION )
				{
					int group = ent->GetRenderGroup();
					if ( group == RENDER_GROUP_VIEW_MODEL_TRANSLUCENT || group == RENDER_GROUP_VIEW_MODEL_OPAQUE )
						return 0;
				}
				QAngle temp;
				ent->GetAttachment( nAttachment, effect_origin, temp );
			}
		}

		float blend = render->GetBlend();
		flVisibility = GetFlareVisibility( psprite, effect_origin );
		blend *= flVisibility;
		render->SetBlend( blend );
		if ( blend <= 0.0f )
			return 0;
	}

	float flStyle = CNewRenderer::GetLightStyleValue( m_iFlareStyle );

	int nUnusedWidth, nUnusedHeight;
	pRenderContext->GetRenderTargetDimensions( nUnusedWidth, nUnusedHeight );

	float flDist = sqrt( vecOrigin.DistToSqr( vecCamera ) );

	float flAttenuation = ( m_flFlareAttenuation > 0.0001f ) ? ( ( -1.0f / m_flFlareAttenuation ) * flDist + 1.0f ) : 1.0f;
	if ( flAttenuation < 0.0f )
	{
		return 0;
	}
	else
	{
		int nWidth, nHeight;
		pRenderContext->GetRenderTargetDimensions( nWidth, nHeight );
		Vector2D vecScreen;
		vecScreen.x = nWidth;
		vecScreen.y = nHeight;

		MaterialHeightClipMode_t nClipMode = pRenderContext->GetHeightClipMode();
		pRenderContext->SetHeightClipMode( MATERIAL_HEIGHTCLIPMODE_DISABLE );

		for ( int i = 0; i < m_Flares.Count(); i++ )
		{
			if ( m_Flares[i].m_bEnabled )
				DrawFlare( flStyle * flVisibility * flAttenuation, vecOrigin, &m_Flares[i], vecScreen );
		}

		pRenderContext->SetHeightClipMode( nClipMode );
	}

	return 0;
}

int C_Lensflare::DrawModel( int flags )
{
	if ( !m_iFlareType && !( flags & 0x400 ) )
		return DrawLensflare( flags );

	return 0;
}

float C_Lensflare::SpriteAspect( CEngineSprite *pSprite )
{
	if ( pSprite )
	{
		float x = fabsf( pSprite->GetRight() - pSprite->GetLeft() );
		float y = fabsf( pSprite->GetDown() - pSprite->GetUp() );
		if ( y != 0 && x != 0 )
		{
			return x / y;
		}
	}

	return 1.0f;
}

#endif // CLIENT_DLL
