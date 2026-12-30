//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa's client mode (hl2_clientmode.cpp).
//
//=============================================================================//

#ifndef CLIENTMODE_BMSNORMAL_H
#define CLIENTMODE_BMSNORMAL_H
#ifdef _WIN32
#pragma once
#endif

#include "clientmode_shared.h"
#include "utlmap.h"
#include "fx_interpvalue.h"
#include "colorcorrectionmgr.h"

class CHudViewport;

// The BMSPostProcessProxy material proxy (init_0261) copies these into dev/bms_postprocess
enum BmsPostProcessChannel_t
{
	BMS_POSTPROCESS_GEIGER_NOISE = 0,					// $NOISE_STRENGTH
	BMS_POSTPROCESS_GEIGER_GRAIN,						// $NOISE_LUMINANCE_WEIGHT
	BMS_POSTPROCESS_DAMAGE_FLASH,						// $CHROMATIC_STRENGTH
	BMS_POSTPROCESS_DAMAGE_SHIFT_Y,						// $CHROMATIC_LENS_DISTORTION
	BMS_POSTPROCESS_DAMAGE_SHIFT_X,						// $CHROMATIC_CUBIC_DISTORTION

	BMS_POSTPROCESS_COUNT
};

class ClientModeBlackMesaNormal : public ClientModeShared
{
public:
	DECLARE_CLASS( ClientModeBlackMesaNormal, ClientModeShared );

	ClientModeBlackMesaNormal();
	~ClientModeBlackMesaNormal();

	virtual void	InitViewport();
	virtual void	Init();
	virtual void	VGui_Shutdown();
	virtual void	Shutdown();
	virtual void	LevelInit( const char *newmap );
	virtual void	LevelShutdown( void );
	virtual void	Update();
	virtual void	OverrideView( CViewSetup *pSetup );
	virtual bool	CreateMove( float flInputSampleTime, CUserCmd *cmd );
	virtual bool	ShouldDrawCrosshair( void );
	virtual bool	ShouldDrawFog( void );
	virtual void	ProcessInput( bool bActive );
	virtual int		KeyInput( int down, ButtonCode_t keynum, const char *pszCurrentBinding );
	virtual int		HudElementKeyInput( int down, ButtonCode_t keynum, const char *pszCurrentBinding );
	virtual int		HandleSpectatorKeyInput( int down, ButtonCode_t keynum, const char *pszCurrentBinding );
	virtual void	ActivateInGameVGuiContext( vgui::Panel *pPanel );
	virtual float	GetViewModelFOV( void );
	virtual void	FireGameEvent( IGameEvent *event );

	virtual wchar_t	*GetServerName() { return m_wszServerName; }
	virtual void	SetServerName( wchar_t *name );
	virtual wchar_t	*GetMapName() { return m_wszMapName; }
	virtual void	SetMapName( wchar_t *name );

	virtual void	UnknownVirtual55() {}
	virtual void	UnknownVirtual56();

	void			UpdatePickupColorCorrection( void );
	void			SetGeigerRange( float flRange );
	bool			IsPostProcessActive( void );
	void			OnPlayerDamaged( void );
	float			GetPostProcessValue( int iChannel ) const { return m_PostProcess[iChannel].m_flValue; }
	// True only in the extra pass that draws the HUD's glow (CBlackMesaViewRender::RenderHudPostProcessing())
	bool			IsFading( void ) const { return m_bFading; }
#if defined( PLATFORM_64BITS ) || ( defined( BMS_WIN32 ) && defined( CLIENT_DLL ) && defined( _M_IX86 ) )
	void			SetFading( bool bFading ) { m_bFading = bFading; }
#endif

private:
	struct PostProcessFade_t
	{
		float	m_flTimeLeft;
		float	m_flDuration;
		float	m_flStart;
		float	m_flEnd;
	};

	struct PostProcessChannel_t
	{
		PostProcessChannel_t()
		{
			m_Values.SetLessFunc( DefLessFunc( int ) );
			Clear();
		}

		void Clear( void )
		{
			m_Fades.RemoveAll();
			m_Values.RemoveAll();
		}

		float	m_flValue;
		CUtlMap< int, float > m_Values;
		void SetValue( int nKey, float flVal )
		{
			int i = m_Values.Find( nKey );
			if ( m_Values.IsValidIndex( i ) )
			{
				m_Values[i] = flVal;
			}
			else
			{
				m_Values.Insert( nKey, flVal );
			}
		}
		CUtlVector< PostProcessFade_t > m_Fades;
	};

	struct PostProcessMgr_t
	{
#if defined( BMS_WIN32 ) && defined( CLIENT_DLL ) && defined( _M_IX86 )
		__declspec(noinline) PostProcessMgr_t()
#else
		PostProcessMgr_t()
#endif
		{
			Clear();
		}

		void Clear( void )
		{
			for ( int i = BMS_POSTPROCESS_COUNT - 1; i >= 0; i-- )
			{
				m_Channels[i].Clear();
			}
		}

		void Update( float flFrameTime );

		PostProcessChannel_t &operator[]( int i ) { return m_Channels[i]; }
		const PostProcessChannel_t &operator[]( int i ) const { return m_Channels[i]; }

		PostProcessChannel_t m_Channels[BMS_POSTPROCESS_COUNT];
	};

	void			UpdatePickupFades( void );
	void			UpdateGeiger( float flFrameTime );
	void			UpdatePostProcess( void );

	friend void __MsgFunc_Geiger( bf_read &msg );
#ifdef PLATFORM_64BITS
	friend struct ClientModeBlackMesaLayoutCheck;
#endif

	wchar_t			m_wszServerName[256];
	wchar_t			m_wszMapName[256];
	bool			m_bFading;
	PostProcessMgr_t m_PostProcess;
	float			m_flGeigerRange;
	float			m_flGeigerRangeCurrent;
	float			m_flBatteryCCWeight;
	ClientCCHandle_t m_hBatteryCC;
	CInterpolatedValue m_BatteryCCInterp;
	float			m_flMedkitCCWeight;
	ClientCCHandle_t m_hMedkitCC;
	CInterpolatedValue m_MedkitCCInterp;
};

extern IClientMode *GetClientModeNormal();
extern ClientModeBlackMesaNormal *GetClientModeBlackMesaNormal();

#ifdef PLATFORM_64BITS
struct ClientModeBlackMesaLayoutCheck
{
	static size_t FadeOffset() { return offsetof( ClientModeBlackMesaNormal, m_bFading ); }
	static size_t PostProcessOffset() { return offsetof( ClientModeBlackMesaNormal, m_PostProcess ); }
	static_assert( offsetof( ClientModeBlackMesaNormal, m_bFading ) != 0x824, "i386 fade overlay" );
	static_assert( offsetof( ClientModeBlackMesaNormal, m_PostProcess ) != 0x828, "i386 postprocess overlay" );
};
#endif

#endif // CLIENTMODE_BMSNORMAL_H
