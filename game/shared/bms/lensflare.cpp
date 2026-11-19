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
#endif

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
