//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Lens flare entity (a sprite with up to 20 flare layers drawn by the client)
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

	CNetworkVar( float, m_flFlareAttenuation );
	CNetworkVar( int, m_iFlareType );
	CNetworkVar( float, m_flGlowProxySize );
	CNetworkVar( int, m_iFlareStyle );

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
ConVar bms_lf_enable_reflection( "bms_lf_enable_reflection", "1", 0 );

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

struct LensflareData_t
{
	LensflareData_t( const char *pszTexture, const Vector &vecIntensity, const Vector &vecSizes, const char *pszParams, const color32 &color )
	{
		m_pszTexture = pszTexture;
		m_vecIntensity = vecIntensity;
		m_vecSizes = vecSizes;
		m_pszParams = pszParams;
		m_Color = color;
		m_bEnabled = false;
	}

	int					m_nShape;
	const char			*m_pszTexture;
	Vector				m_vecIntensity;
	Vector				m_vecSizes;
	CMaterialReference	m_Material;
	const char			*m_pszParams;
	color32				m_Color;
	bool				m_bEnabled;
	float				m_flParams[3];
	union
	{
		float			m_flParam3;
		bool			m_bRotate;
	};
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
	void DrawFlareQuad( IMaterial *pMaterial, int x, int y, int w, int h, const color32 &color, float flAngle );
	void DrawFlare( float flBrightness, Vector vecOrigin, LensflareData_t *pFlare, const Vector2D &vecScreen );
	float GetFlareVisibility( CEngineSprite *pSprite, const Vector &vecOrigin );
	void DrawLensflareSprite( IMatRenderContext *pRenderContext, const model_t *model, const Vector &origin, const Vector &vecCamera, C_BaseEntity *attachedto, int attachmentindex );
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
	bool		m_bInitialized;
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

BEGIN_PREDICTION_DATA( C_Lensflare )
	DEFINE_PRED_FIELD( m_hAttachedToEntity, FIELD_EHANDLE, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_nAttachment, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flFrame, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_flBrightnessTime, FIELD_FLOAT, FTYPEDESC_INSENDTABLE ),
	DEFINE_PRED_FIELD( m_nBrightness, FIELD_INTEGER, FTYPEDESC_INSENDTABLE ),
	DEFINE_FIELD( m_flLastTime, FIELD_FLOAT ),
	DEFINE_FIELD( m_flMaxFrame, FIELD_FLOAT ),
	DEFINE_FIELD( m_flDieTime, FIELD_FLOAT ),
END_PREDICTION_DATA()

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

		m_Flares.AddToTail( LensflareData_t( m_strFlare01_texture, m_flFlare01_intensity, m_flFlare01_sizes, m_strFlare01_params, m_flFlare01_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare02_texture, m_flFlare02_intensity, m_flFlare02_sizes, m_strFlare02_params, m_flFlare02_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare03_texture, m_flFlare03_intensity, m_flFlare03_sizes, m_strFlare03_params, m_flFlare03_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare04_texture, m_flFlare04_intensity, m_flFlare04_sizes, m_strFlare04_params, m_flFlare04_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare05_texture, m_flFlare05_intensity, m_flFlare05_sizes, m_strFlare05_params, m_flFlare05_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare06_texture, m_flFlare06_intensity, m_flFlare06_sizes, m_strFlare06_params, m_flFlare06_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare07_texture, m_flFlare07_intensity, m_flFlare07_sizes, m_strFlare07_params, m_flFlare07_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare08_texture, m_flFlare08_intensity, m_flFlare08_sizes, m_strFlare08_params, m_flFlare08_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare09_texture, m_flFlare09_intensity, m_flFlare09_sizes, m_strFlare09_params, m_flFlare09_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare10_texture, m_flFlare10_intensity, m_flFlare10_sizes, m_strFlare10_params, m_flFlare10_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare11_texture, m_flFlare11_intensity, m_flFlare11_sizes, m_strFlare11_params, m_flFlare11_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare12_texture, m_flFlare12_intensity, m_flFlare12_sizes, m_strFlare12_params, m_flFlare12_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare13_texture, m_flFlare13_intensity, m_flFlare13_sizes, m_strFlare13_params, m_flFlare13_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare14_texture, m_flFlare14_intensity, m_flFlare14_sizes, m_strFlare14_params, m_flFlare14_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare15_texture, m_flFlare15_intensity, m_flFlare15_sizes, m_strFlare15_params, m_flFlare15_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare16_texture, m_flFlare16_intensity, m_flFlare16_sizes, m_strFlare16_params, m_flFlare16_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare17_texture, m_flFlare17_intensity, m_flFlare17_sizes, m_strFlare17_params, m_flFlare17_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare18_texture, m_flFlare18_intensity, m_flFlare18_sizes, m_strFlare18_params, m_flFlare18_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare19_texture, m_flFlare19_intensity, m_flFlare19_sizes, m_strFlare19_params, m_flFlare19_color ) );
		m_Flares.AddToTail( LensflareData_t( m_strFlare20_texture, m_flFlare20_intensity, m_flFlare20_sizes, m_strFlare20_params, m_flFlare20_color ) );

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

bool C_Lensflare::ParseFlareParams( LensflareData_t *pFlare )
{
	const char *pszParams = pFlare->m_pszParams;

	int nLength = 0;
	while ( pszParams[nLength] )
	{
		nLength++;
		if ( nLength == 64 )
			return false;
	}

	if ( nLength == 0 )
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
				nTokens++;
				bInToken = false;
			}
		}
		else
		{
			if ( bInToken )
			{
				if ( nTokens > 4 )
					return false;
				if ( nChar > 14 )
					return false;
			}
			else
			{
				if ( nTokens > 4 )
					return false;
				nChar = 0;
			}

			szTokens[nTokens][nChar] = c;
			szTokens[nTokens][nChar + 1] = '\0';
			nChar++;
			bInToken = true;
		}
	}

	if ( bInToken )
		nTokens++;
	else if ( nTokens == 0 )
		return false;

	for ( int i = nTokens; i < 5; i++ )
		szTokens[i][0] = '\0';

	if ( !strcmp( szTokens[0], "CLA" ) || !strcmp( szTokens[0], "DISK" ) )
	{
		pFlare->m_nShape = LENSFLARE_SHAPE_CLA;
		if ( nTokens != 4 && nTokens != 5 )
			return false;

		pFlare->m_flParams[0] = atof( szTokens[1] );
		pFlare->m_flParams[1] = atof( szTokens[2] );
		pFlare->m_flParams[2] = atof( szTokens[3] );
		pFlare->m_bRotate = false;
		if ( nTokens == 5 && !strcmp( szTokens[4], "1" ) )
			pFlare->m_bRotate = true;
		return true;
	}
	else if ( !strcmp( szTokens[0], "DISKH" ) )
	{
		pFlare->m_nShape = LENSFLARE_SHAPE_DISKH;
		if ( nTokens != 5 )
			return false;

		pFlare->m_flParams[0] = atof( szTokens[1] );
		pFlare->m_flParams[1] = atof( szTokens[2] );
		pFlare->m_flParams[2] = atof( szTokens[3] );
		pFlare->m_flParam3 = atof( szTokens[4] );
		return true;
	}
	else if ( !strcmp( szTokens[0], "BOW" ) )
	{
		if ( nTokens != 2 )
			return false;

		pFlare->m_nShape = LENSFLARE_SHAPE_BOW;
		pFlare->m_flParams[0] = atof( szTokens[1] );
		return true;
	}
	else if ( !strcmp( szTokens[0], "RAY" ) )
	{
		pFlare->m_nShape = LENSFLARE_SHAPE_RAY;
		if ( nTokens != 3 )
			return false;

		pFlare->m_flParams[0] = atof( szTokens[1] );
		pFlare->m_flParams[1] = atof( szTokens[2] );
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

	Vector4D vecIn( vecWorld.x, vecWorld.y, vecWorld.z, 1.0f );
	Vector4D vecClip;
	Vector4DMultiply( matViewProj, vecIn, vecClip );

	vecOut.Init( vecScreen.x * 0.5f * ( vecClip.x / vecClip.w + 1.0f ), vecScreen.y - vecScreen.y * 0.5f * ( vecClip.y / vecClip.w + 1.0f ) );
}

void LensflareRotatePoint( float flCenterX, float flCenterY, float flAngle, Vector2D &vecPoint, Vector2D &vecOut )
{
	float s, c;
	sincosf( flAngle, &s, &c );

	float dx = vecPoint.x - flCenterX;
	float dy = vecPoint.y - flCenterY;
	vecPoint.x = c * dx + flCenterX - s * dy;
	vecPoint.y = dx * s + dy * c + flCenterY;
	vecOut = vecPoint;
}

void C_Lensflare::DrawFlareQuad( IMaterial *pMaterial, int x, int y, int w, int h, const color32 &color, float flAngle )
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
	IMesh *pMesh = pRenderContext->GetDynamicMesh( true );

	CMeshBuilder meshBuilder;
	meshBuilder.Begin( pMesh, MATERIAL_QUADS, 1 );

	float flRight = ( x + w ) - 0.5f;

	int vx, vy, vw, vh;
	pRenderContext->GetViewport( vx, vy, vw, vh );

	flRight = 2.0f * flRight / vw - 1.0f;
	float flLeft = 2.0f * ( x - 0.5f ) / vw - 1.0f;
	float flBottom = -2.0f * ( ( y + h ) - 0.5f ) / vh + 1.0f;
	float flTop = -2.0f * ( y - 0.5f ) / vh + 1.0f;

	float flCenterX = flLeft + ( flRight - flLeft ) * 0.5f;
	float flHeight = flTop - flBottom;

	for ( int i = 0; i < 4; i++ )
	{
		Vector2D vecPoint( ( i == 0 || i == 3 ) ? flLeft : flRight, ( i & 2 ) ? flBottom : flTop );
		Vector2D vecRotated;
		LensflareRotatePoint( flCenterX, flBottom, flAngle, vecPoint, vecRotated );

		meshBuilder.Position3f( vecRotated.x, vecRotated.y, 0.0f );
		meshBuilder.Color4ubv( (const unsigned char *)&color );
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

void C_Lensflare::DrawFlare( float flBrightness, Vector vecOrigin, LensflareData_t *pFlare, const Vector2D &vecScreen )
{
	color32 color = pFlare->m_Color;

	CMatRenderContextPtr pRenderContext( materials );

	float flPos = 0.0f;
	if ( pFlare->m_nShape == LENSFLARE_SHAPE_CLA || pFlare->m_nShape == LENSFLARE_SHAPE_DISKH )
		flPos = pFlare->m_flParams[0];

	Vector vecCamera;
	pRenderContext->GetWorldSpaceCameraPosition( &vecCamera );

	Vector2D vecFlare;
	LensflareWorldToScreen( vecOrigin, vecScreen, vecFlare );

	float flHalfHeight = vecScreen.y * 0.5f;
	float flHalfWidth = vecScreen.x * 0.5f;
	float dy = flHalfHeight - vecFlare.y;
	float dx = flHalfWidth - vecFlare.x;
	float flQuarter = vecScreen.y * 0.25f;
	float flDist = sqrt( dx * dx + dy * dy );

	float flIntensity = pFlare->m_vecIntensity.z;
	float flSize = pFlare->m_vecSizes.z;
	if ( flDist < flQuarter )
	{
		flIntensity = ( ( pFlare->m_vecIntensity.y - pFlare->m_vecIntensity.x ) / flQuarter ) * flDist + pFlare->m_vecIntensity.x;
		flSize = ( ( pFlare->m_vecSizes.y - pFlare->m_vecSizes.x ) / flQuarter ) * flDist + pFlare->m_vecSizes.x;
	}
	else if ( flDist <= flHalfHeight )
	{
		float flSlope = ( pFlare->m_vecIntensity.z - pFlare->m_vecIntensity.y ) / flQuarter;
		flIntensity = ( pFlare->m_vecIntensity.y - flSlope * flQuarter ) + flSlope * flDist;
		flSlope = ( pFlare->m_vecSizes.z - pFlare->m_vecSizes.y ) / flQuarter;
		flSize = ( pFlare->m_vecSizes.y - flQuarter * flSlope ) + flSlope * flDist;
	}

	if ( flIntensity <= 0.0f )
		flIntensity = 0.0f;

	color32 drawColor;
	drawColor.a = 255;

	float flY = ( vecScreen.y - vecFlare.y ) - flPos * dy;

	flIntensity *= flBrightness;
	float r = color.r * flIntensity;
	float g = color.g * flIntensity;
	float b = color.b * flIntensity;
	if ( r >= 255.0f )
		r = 255.0f;
	if ( g >= 255.0f )
		g = 255.0f;
	if ( b >= 255.0f )
		b = 255.0f;
	drawColor.r = (int)r;
	drawColor.g = (int)g;
	drawColor.b = (int)b;

	float flAngle = 0.0f;
	float flWidth, flHeight;
	float y;

	switch ( pFlare->m_nShape )
	{
	case LENSFLARE_SHAPE_CLA:
		flWidth = pFlare->m_flParams[1] * vecScreen.y * 0.01f * flSize;
		flHeight = pFlare->m_flParams[2] * vecScreen.y * 0.01f * flSize;
		if ( pFlare->m_bRotate )
		{
			flAngle = atan2f( vecFlare.y - flHalfHeight, vecFlare.x - flHalfWidth );
			if ( pFlare->m_flParams[0] < 0.0f )
				flAngle += 1.5708f;
			else
				flAngle -= 1.5708f;
			y = ( vecScreen.y - flY ) - flHeight;
		}
		else
		{
			y = ( vecScreen.y - flY ) - flHeight * 0.5f;
		}
		break;

	case LENSFLARE_SHAPE_BOW:
		flWidth = flDist * pFlare->m_flParams[0];
		flHeight = flWidth;
		flAngle = atan2f( vecFlare.y - flHalfHeight, vecFlare.x - flHalfWidth ) - 1.5708f;
		y = ( vecScreen.y - flY ) - flWidth;
		break;

	case LENSFLARE_SHAPE_RAY:
		flSize = vecScreen.y * 0.01f * flSize;
		flWidth = pFlare->m_flParams[0] * flSize;
		flHeight = flSize * pFlare->m_flParams[1];
		y = ( vecScreen.y - flY ) - flHeight * 0.5f;
		break;

	case LENSFLARE_SHAPE_DISKH:
		flSize = vecScreen.y * 0.01f * flSize;
		flWidth = pFlare->m_flParams[1] * flSize;
		flHeight = flSize * pFlare->m_flParams[2];
		y = vecFlare.y - vecScreen.y * pFlare->m_flParam3 * 0.01f;
		break;

	default:
		return;
	}

	DrawFlareQuad( pFlare->m_Material, (int)( ( flPos * dx + vecFlare.x ) - flWidth * 0.5f ), (int)y, (int)flWidth, (int)flHeight, drawColor, -flAngle );
}

float C_Lensflare::GetFlareVisibility( CEngineSprite *pSprite, const Vector &vecOrigin )
{
	pixelvis_queryparams_t params;
	params.Init( vecOrigin, m_flGlowProxySize, SpriteAspect( pSprite ) );
	return PixelVisibility_FractionVisible( params, &m_queryHandle );
}

FORCEINLINE void C_Lensflare::DrawLensflareSprite( IMatRenderContext *pRenderContext, const model_t *model, const Vector &origin, const Vector &vecCamera, C_BaseEntity *attachedto, int attachmentindex )
{
	CEngineSprite *psprite = ( CEngineSprite * )modelinfo->GetModelExtraData( model );
	if ( !psprite )
		return;

	Vector effect_origin;
	VectorCopy( origin, effect_origin );

	// Use attachment point
	if ( attachedto )
	{
		C_BaseEntity *ent = attachedto->GetBaseEntity();
		if ( ent )
		{
			// don't draw viewmodel effects in reflections
			if ( CurrentViewID() == VIEW_REFLECTION )
			{
				int group = ent->GetRenderGroup();
				if ( group == RENDER_GROUP_VIEW_MODEL_TRANSLUCENT || group == RENDER_GROUP_VIEW_MODEL_OPAQUE )
					return;
			}
			QAngle temp;
			ent->GetAttachment( attachmentindex, effect_origin, temp );
		}
	}

	float blend = render->GetBlend();
	float flVisibility = GetFlareVisibility( psprite, effect_origin );
	blend *= flVisibility;
	render->SetBlend( blend );
	if ( blend <= 0.0f )
		return;

	float flStyle = CNewRenderer::GetLightStyleValue( m_iFlareStyle );

	int nUnusedWidth, nUnusedHeight;
	pRenderContext->GetRenderTargetDimensions( nUnusedWidth, nUnusedHeight );

	float flAttenuation;
	if ( m_flFlareAttenuation <= 0.0001f )
	{
		flAttenuation = 1.0f;
	}
	else
	{
		flAttenuation = 1.0f - origin.DistTo( vecCamera ) / m_flFlareAttenuation;
		if ( flAttenuation < 0.0f )
			return;
	}

	int nWidth, nHeight;
	pRenderContext->GetRenderTargetDimensions( nWidth, nHeight );
	Vector2D vecScreen( nWidth, nHeight );

	MaterialHeightClipMode_t nClipMode = pRenderContext->GetHeightClipMode();
	pRenderContext->SetHeightClipMode( MATERIAL_HEIGHTCLIPMODE_DISABLE );

	for ( int i = 0; i < m_Flares.Count(); i++ )
	{
		if ( m_Flares[i].m_bEnabled )
			DrawFlare( flStyle * flVisibility * flAttenuation, origin, &m_Flares[i], vecScreen );
	}

	pRenderContext->SetHeightClipMode( nClipMode );
}

int C_Lensflare::DrawLensflare( int flags )
{
	VPROF_BUDGET( "CLensflare::DrawModel", VPROF_BUDGETGROUP_PARTICLE_RENDERING );

	//See if we should draw
	if ( !IsVisible() || ( m_bReadyToDraw == false ) )
		return 0;

	if ( GetBlackMesaViewRender()->IsScopeZoomed() || !bms_lf_enabled.GetInt() )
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
	if ( modelinfo->GetModelType( GetModel() ) != mod_sprite || !m_bInitialized )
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

	DrawLensflareSprite( pRenderContext, GetModel(), vecOrigin, vecCamera, m_hAttachedToEntity, m_nAttachment );

	return 0;
}

int C_Lensflare::DrawModel( int flags )
{
	if ( m_iFlareType != 0 )
		return 0;

	if ( flags & 0x400 )
		return 0;

	return DrawLensflare( flags );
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
