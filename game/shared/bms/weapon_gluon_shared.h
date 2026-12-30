//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Gluon gun class for both sides, plus the client-only beam renderer and its noise
//
//=============================================================================//

#ifndef WEAPON_GLUON_SHARED_H
#define WEAPON_GLUON_SHARED_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_weapon_base.h"

#ifdef CLIENT_DLL
#include "iclientrenderable.h"
#include "materialsystem/MaterialSystemUtil.h"
#include "tier1/utlobjectreference.h"
#include "particles_new.h"
#endif

#ifdef CLIENT_DLL
#define CWeapon_Gluon C_Weapon_Gluon
#endif

enum GluonFireState_t
{
	GLUON_FIRE_OFF = 0,
	GLUON_FIRE_STARTUP,									// 0.1 s wind-up, no damage yet
	GLUON_FIRE_CHARGING,								// beam is on and doing damage
};

#ifdef CLIENT_DLL
class CDecalTrail;

inline float GluonNoiseHash( int n )
{
	n = ( n << 13 ) ^ n;
	n = ( ( n * n * 19379 + 819233 ) * n + 1266122899 ) & 0x7fffffff;
	return n / 1073741824.0f - 1.0f;
}

// x is 16.16 fixed point
inline float GluonNoise( int x )
{
	float flNoise0 = GluonNoiseHash( x >> 16 );
	float flNoise1 = GluonNoiseHash( ( x >> 16 ) + 1 );
	float f = ( 1.0f - cosf( ( x & 0xffff ) / 65536.0f * M_PI ) ) * 0.5f;
	return flNoise0 * ( 1.0f - f ) + flNoise1 * f;
}

// 1D value noise scrolled by frame time
class CGluonNoise
{
public:
	CGluonNoise() : m_flFrequency( 0.0f ), m_flAmplitude( 0.0f ), m_nTime( 0 ), m_nSeed( 0 ) {}

	void Init( float flFrequency, float flAmplitude, int nSeed )
	{
		m_flFrequency = flFrequency;
		m_flAmplitude = flAmplitude;
		m_nSeed = nSeed;
	}

	float Sample( float flFrameTime )
	{
		float flValue = GluonNoise( m_nTime + m_nSeed ) * m_flAmplitude;
		m_nTime += RoundFloatToInt( flFrameTime * m_flFrequency * 65536.0f );
		return flValue;
	}

	float Sample( void )
	{
		float flValue = GluonNoise( m_nTime + m_nSeed ) * m_flAmplitude;
		m_nTime += RoundFloatToInt( gpGlobals->frametime * m_flFrequency * 65536.0f );
		return flValue;
	}

	float m_flFrequency;
	float m_flAmplitude;
	int m_nTime;
	int m_nSeed;
};

class C_GluonBeamFx : public CDefaultClientRenderable
{
public:
	C_GluonBeamFx();
	virtual ~C_GluonBeamFx();

	void Update( C_BasePlayer *pOwner, const Vector &vecStart, const Vector &vecControl, const Vector &vecEnd );
	void Deactivate( void );

	virtual const Vector &GetRenderOrigin( void );
	virtual const QAngle &GetRenderAngles( void );
	virtual const matrix3x4_t &RenderableToWorldTransform();
	virtual bool ShouldDraw( void );
	virtual bool IsTransparent( void );
	virtual bool ShouldReceiveProjectedTextures( int flags );
	virtual int DrawModel( int flags );
	virtual void GetRenderBounds( Vector &mins, Vector &maxs );

	bool m_bActive;
	Vector m_vecStart;
	Vector m_vecControl;
	Vector m_vecEnd;
	// 0 = your own beam in first person ("_noz" materials, drawn over walls), 1 = every other beam ("_z")
	int m_nMaterialSet;		// 1 when supercharged
	CMaterialReference m_MainBeamMaterial[2];
	CMaterialReference m_GlowMaterial[2];
	CMaterialReference m_SpiralBeamMaterial[2];

private:
	void AddGlobalNoise( const Vector &vecForward, const Vector &vecRight, const Vector &vecUp, float flLength, float t, Vector &vecPoint );
};
#endif

class CWeapon_Gluon : public CBlackMesaBaseWeapon
{
public:
	DECLARE_CLASS( CWeapon_Gluon, CBlackMesaBaseWeapon );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();
	DECLARE_ACTTABLE();

	CWeapon_Gluon();
#ifdef CLIENT_DLL
	virtual ~CWeapon_Gluon();
#endif

	virtual int		GetWeaponID( void ) const;
	virtual const Vector &GetBulletSpread( WeaponAttackMode_t mode ) const;
	virtual void	ItemPostFrame( void );
	virtual void	PrimaryAttack( void );
#ifndef CLIENT_DLL
	virtual void	SecondaryAttack( void );
#endif
	virtual void	Drop( const Vector &vecVelocity );
	virtual bool	Holster( CBaseCombatWeapon *pSwitchingTo = NULL );
	virtual void	Precache( void );
#ifndef CLIENT_DLL
	virtual void	Delete( void );
#else
	virtual void	Spawn( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual void	ClientThink( void );
	virtual void	DrawCrosshair( void );
#endif

	void			PrecacheGluonParticle( const char *pszName );
	void			PrecacheGluonParticleWithCharge( const char *pszName );
	void			CancelPrimaryAttack( void );
	bool			IsFireState( int iState ) const;
	bool			FireGluonBeam( void );
	void			WeaponPerformGluonTrace( CBlackMesaPlayer *pPlayer, trace_t &tr );

#ifndef CLIENT_DLL
	void			SetRadiationChargeState( bool bCharged );
#endif
	void			ResetGluonAmmo( void );
	void			TakeGluonAmmo( void );
	void			CancelPrimaryAttack_DLL( void );
#ifndef CLIENT_DLL
	bool			UpdateAmmoTake( void );
	void			PerformBeamDamage( trace_t &tr, float flDamage );
#endif
	void			FireGluonBeam_DLL( CBlackMesaPlayer *pPlayer );
	void			WeaponPerformGluonTrace_DLL( Vector &vecStart, Vector &vecEnd, Vector &vecDir );
#ifdef CLIENT_DLL
	void			KillEffect( CNewParticleEffect **ppEffect );
	void			CreateBeamEndEffect( C_BaseAnimating *pEntity, int iAttachment, const Vector &vecStart, const Vector &vecEnd );
	void			DispatchGluonEffect( const char *pszName, ParticleAttachment_t iAttachType, C_BaseEntity *pEntity, int iAttachment );
	void			StartupEffects( C_BaseAnimating *pEntity, int iAttachment, const Vector &vecStart );
	CNewParticleEffect *CreateGluonEffect( CParticleProperty *pParticleProp, const char *pszName, ParticleAttachment_t iAttachType );
	void			StopGluonEffect( CParticleProperty *pParticleProp, const char *pszName );
	void			StopGluonEffects( C_BaseEntity *pEntity );
#endif

protected:
	CNetworkVar( int, m_iFiringState );
	CNetworkVar( float, m_flStartFireTime );
	CNetworkVar( bool, m_bHitSomething );
	CNetworkVar( bool, m_bIsChargedByRadiation );
#ifdef CLIENT_DLL
	bool			m_bSuperchargeEffects;
	CUtlReference<CNewParticleEffect> m_hSuperchargeArc1;
	CUtlReference<CNewParticleEffect> m_hSuperchargeArc2;
	CUtlReference<CNewParticleEffect> m_hSuperchargeArc3;
#endif
	float			m_flNextDamageTime;
#ifndef CLIENT_DLL
	float			m_flNextAmmoTake;
	int				m_iAmmoUsed;						// ammo spent in this burst, sent with the weapon_gluon_fired event
#else
	CGluonNoise		m_EndNoiseX;
	CGluonNoise		m_EndNoiseY;
	CGluonNoise		m_MiddleNoiseX;
	CGluonNoise		m_MiddleNoiseY;
	C_GluonBeamFx	m_BeamFx;
	int				m_iLastFiringState;
	bool			m_bFiringStateChanged;
	int				m_nUnknownB88[2];
	CUtlReference<CNewParticleEffect> m_hBeamEnd;
	int				m_nUnknownB9C[9];
	CDecalTrail		*m_pDecalTrail1;
	CDecalTrail		*m_pDecalTrail2;
	Color			m_LightColor;
	float			m_flLightIntensity;
	int				m_nLightStyle;
#endif
};

#endif // WEAPON_GLUON_SHARED_H
