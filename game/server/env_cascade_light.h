#ifndef ENV_CASCADE_LIGHT_H
#define ENV_CASCADE_LIGHT_H

#ifdef _WIN32
#pragma once
#endif

//------------------------------------------------------------------------------
// Purpose : Sunlight shadow control entity
//------------------------------------------------------------------------------
class CCascadeLight : public CBaseEntity
{
public:
	DECLARE_CLASS( CCascadeLight, CBaseEntity );

	CCascadeLight();
	virtual ~CCascadeLight();

	void Spawn( void );
	void Release( void );
	void OnActivate();
	void OnDeactivate();
	virtual void OnRestore();

	bool KeyValue( const char *szKeyName, const char *szValue );
	virtual bool GetKeyValue( const char *szKeyName, char *szValue, int iMaxLen );
	int  UpdateTransmitState();

	void MyThink();

	inline const Vector &GetShadowDirection() const { return m_shadowDirection; }
	inline const Vector &GetEnvLightShadowDirection() const { return m_envLightShadowDirection; }
	// Inputs
	void	InputSetAngles( inputdata_t &inputdata );
	void	InputEnable( inputdata_t &inputdata );
	void	InputDisable( inputdata_t &inputdata );
	void	InputSetLightColor( inputdata_t &inputdata );
	void	InputSetLightColorScale( inputdata_t &inputdata );
	void	InputSetCSMVolume( inputdata_t &inputdata );
	void	InputSetCSMVolumeToSceneBounds( inputdata_t &inputdata );
	void	InputSetCSMVolumeViaCSMVolumeEntity( inputdata_t &inputdata );

	virtual int	ObjectCaps( void ) { return BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	static void SetEnvLightShadowPitch( float flPitch );
	static void SetEnvLightShadowAngles( const QAngle &angles );
	static void SetLightColor( int r, int g, int b, int a );
	void SetEnabled( bool bEnable );

private:
	CNetworkVector( m_shadowDirection );
	CNetworkVector( m_envLightShadowDirection );

	CNetworkVar( bool, m_bEnabled );
	bool m_bStartDisabled;
	CNetworkVar( bool, m_bUseLightEnvAngles );

	CNetworkColor32( m_LightColor );
	CNetworkVar( int, m_LightColorScale );				// brightness, 255 = 1
	CNetworkVar( float, m_flMaxShadowDist );			// key "maxshadowdistance", units

	// Softness of the shadow edges in cascade 1, 2 and 3; the static shadows use the third.
	CNetworkVar( float, m_fLightRadius1 );
	CNetworkVar( float, m_fLightRadius2 );
	CNetworkVar( float, m_fLightRadius3 );
	CNetworkVar( float, m_fDepthbias1 );
	CNetworkVar( float, m_fDepthbias2 );
	CNetworkVar( float, m_fDepthbias3 );
	CNetworkVar( float, m_fSlopescaledepthbias1 );
	CNetworkVar( float, m_fSlopescaledepthbias2 );
	CNetworkVar( float, m_fSlopescaledepthbias3 );
	CNetworkVar( float, m_fViewModelDepthbias );
	CNetworkVar( float, m_fViewModelSlopescaledepthbias );

	CNetworkVar( bool, m_bBoundsReady );				// false in CSMVolumeMode 1 = no sun shadows at quality 0 to 3
	CNetworkVector( m_vecBounds_Min );
	CNetworkVector( m_vecBounds_Max );
	CNetworkVar( bool, m_bStaticCacheDirty );
	CNetworkVector( m_vecSceneBounds_Min );
	CNetworkVector( m_vecSceneBounds_Max );
	CNetworkVar( bool, m_bCSMVolumeManualMode );
	CNetworkVar( bool, m_bXenMap );						// map name starts with bm_c4 or bm_c5

	void UpdateEnvLight();

	static float m_flEnvLightShadowPitch;
	static QAngle m_EnvLightShadowAngles;
	static bool m_bEnvLightShadowValid;
	static color32 m_EnvLightColor;
	static int m_EnvLightColorScale;
};

extern CCascadeLight *g_pCascadeLight;

//------------------------------------------------------------------------------
// Purpose : Box that sets the cascade light's shadow bounds (SetCSMVolumeViaCSMVolumeEntity)
//------------------------------------------------------------------------------
class CCSMVolume : public CBaseEntity
{
public:
	DECLARE_CLASS( CCSMVolume, CBaseEntity );
	DECLARE_DATADESC();

	CCSMVolume();
	virtual ~CCSMVolume();

	virtual void Spawn( void );

	float m_fSizeX;
	float m_fSizeY;
	float m_fSizeZ;
};

#endif // #ifndef ENV_CASCADE_LIGHT_H
