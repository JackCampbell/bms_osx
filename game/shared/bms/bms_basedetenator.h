//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Base class of the Black Mesa grenades and projectiles ("detenators").
//			To add one: derive from a class below, add an ID to BMDetenatorID and its entity name at the same
//			place in the name list in bms_shareddefs.cpp, then launch it with one of the Create() functions.
//			CBlackMesaBaseProjectile: flies straight, no gravity, zero size, hits hitboxes.
//			bms_basegrenade.h has the physics grenade and the one that explodes on contact.
//
//=============================================================================//

#ifndef BMS_BASEDETENATOR_H
#define BMS_BASEDETENATOR_H
#ifdef _WIN32
#pragma once
#endif

#include "bms_shareddefs.h"

#ifdef CLIENT_DLL
#include "c_baseanimating.h"
#define CBlackMesaBaseDetonator C_BlackMesaBaseDetonator
#define CBlackMesaBaseProjectile C_BlackMesaBaseProjectile
#else
#include "baseanimating.h"
#include "utlvector.h"
#endif

class CBlackMesaBaseDetonator;
class CBaseCombatCharacter;

// Entities that want to hear about the death of a detonator they own (satchels, tripmines)
class iDetonatorDeathNotice
{
public:
	virtual void	DeathNotice( CBlackMesaBaseDetonator *pDetonator ) = 0;
};

#ifdef CLIENT_DLL

class C_BlackMesaBaseDetonator : public C_BaseAnimating
{
public:
	DECLARE_CLASS( C_BlackMesaBaseDetonator, C_BaseAnimating );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	C_BlackMesaBaseDetonator();
	virtual ~C_BlackMesaBaseDetonator();

	virtual void	ClientThink( void );
	virtual int		ObjectCaps( void );
	virtual void	OnDataChanged( DataUpdateType_t updateType );
	virtual bool	IsDetonator( void ) const;

	virtual bool	CanBePickedUp( void ) const;

	CBaseCombatCharacter *GetThrower( void ) const;
	void			SetThrower( CBaseCombatCharacter *pThrower );

	void			CheckNearMiss( void );

protected:
	CNetworkHandle( CBaseEntity, m_hThrower );
	CNetworkHandle( CBaseEntity, m_hOriginalThrower );
	CNetworkVar( bool, m_bShouldAttempNearMiss );
	float			m_flNextNearMissCheck;
	bool			m_bNearMissPlayed;
};

class C_BlackMesaBaseProjectile : public C_BlackMesaBaseDetonator
{
public:
	DECLARE_CLASS( C_BlackMesaBaseProjectile, C_BlackMesaBaseDetonator );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	C_BlackMesaBaseProjectile();
	virtual ~C_BlackMesaBaseProjectile();

	virtual void	Precache( void );
	virtual void	PostDataUpdate( DataUpdateType_t updateType );
	virtual unsigned int PhysicsSolidMaskForEntity( void ) const;

protected:
	CNetworkVector( m_vInitialVelocity );
};

#else // !CLIENT_DLL

class CBlackMesaBaseDetonator : public CBaseAnimating
{
public:
	DECLARE_CLASS( CBlackMesaBaseDetonator, CBaseAnimating );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	enum DETONATOR_THROW_ORIGIN_T
	{
		// DEFAULT = the thrower's eyes, EYES = halfway between eyes and hand, WEAPON = the hand itself
		DETONATOR_THROW_ORIGIN_DEFAULT = 0,
		DETONATOR_THROW_ORIGIN_EYES,
		DETONATOR_THROW_ORIGIN_WEAPON,
	};

	CBlackMesaBaseDetonator();
	virtual ~CBlackMesaBaseDetonator();

	// Careful: in this one and the next, the first vector is the point to fly TOWARDS. Here the second is the start.
	static CBlackMesaBaseDetonator *Create( BMDetenatorID iID, const Vector &vecOrigin, const Vector &vecDirection, float flSpeed, CBaseCombatCharacter *pOwner, CBaseAnimating *pLauncher );
	// This one and the next start at the weapon in the launcher's hand (the owner's if pLauncher is NULL).
	static CBlackMesaBaseDetonator *Create( BMDetenatorID iID, const Vector &vecOrigin, float flSpeed, CBaseCombatCharacter *pOwner, CBaseAnimating *pLauncher );
	// vecDirection is really the spin. It flies where the weapon points.
	static CBlackMesaBaseDetonator *Create( BMDetenatorID iID, float flSpeed, const Vector &vecDirection, CBaseCombatCharacter *pOwner, CBaseAnimating *pLauncher );
	static CBlackMesaBaseDetonator *Create( BMDetenatorID iID, const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pOwner, CBaseAnimating *pLauncher, DETONATOR_THROW_ORIGIN_T eOrigin );
	static CBlackMesaBaseDetonator *Create( BMDetenatorID iID, const Vector &vecOrigin, const QAngle &angAngles, const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pOwner );

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual int		ObjectCaps( void );
	virtual void	OnRestore( void );
	virtual void	Event_Killed( const CTakeDamageInfo &info );
	virtual bool	IsDetonator( void ) const;
	virtual void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	virtual void	UpdateOnRemove( void );
	virtual int		GetDamageType( void ) const;
	virtual float	GetDamage( void );
	virtual void	SetDamage( float flDamage );

	virtual bool	CanBePickedUp( void ) const;
	virtual void	SelectModel( void );
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );
	virtual void	DispatchExplosionFx( const Vector &vecOrigin, const Vector &vecNormal );
	virtual void	DispatchExplodeDecal( trace_t *pTrace );
	virtual void	DispatchExplodeSound( void );
	virtual void	Explode( trace_t *pTrace );
	virtual void	Detonate( void );
	virtual void	ExplodeTouch( CBaseEntity *pOther );
	virtual void	InvalidateTargetPos( void );
	virtual bool	UseInitialTarget( void );
	virtual CBaseEntity *FindPotentialTarget( void ) const;
	virtual void	CalculateTrackTargetPosition( Vector &vecTarget );
	virtual void	CalculateTrackVelocity( const Vector &vecTarget, Vector &vecVelocity );
	virtual bool	ShouldMakeDangerSound( void ) const;
	virtual bool	ShouldMakeDangerSoundThink( void ) const;
	virtual int		GetDangerSoundFlags( void ) const;
	virtual int		GetDangerSoundFlagsExplode( void ) const;

	CBaseCombatCharacter *GetThrower( void ) const;
	void			SetThrower( CBaseCombatCharacter *pThrower );
	// Seconds from now, 0 = at the next think, negative = never. Only fuses that think look at it: tripmines do not.
	void			SetDetonateTimer( float flTime );
	float			GetDamageRadius( void ) const { return m_flDamageRadius; }
	void			SetDamageRadius( float flRadius ) { m_flDamageRadius = flRadius; }
	BMDetenatorID	GetDetenatorID( void ) const { return (BMDetenatorID)m_nDetenatorID; }
	void			SetTargetPos( const Vector &vecTarget );
	Vector			GetTargetPos( void );

	void			AddNotifier( CBaseEntity *pNotifier );
	void			RemoveNotifier( CBaseEntity *pNotifier );
	void			NotifyDeathNotifiersOfDeath( void );

	void			DetonateThink( void );
	void			DetonateTrackThink( void );

protected:
	CNetworkHandle( CBaseEntity, m_hThrower );
	// First owner. Nothing reads it.
	CNetworkHandle( CBaseEntity, m_hOriginalThrower );
	CNetworkVar( bool, m_bShouldAttempNearMiss );
	float			m_flDamage;
	float			m_flDamageRadius;
	int				m_nDamageType;
	float			m_flShakeAmplitude;
	float			m_flShakeRadius;
	// Danger sound at the explosion itself. Either one at 0 = no sound.
	float			m_flAIWarnRadius;
	float			m_flAIWarnTime;
	// Game time of the explosion, -1 = never
	float			m_flDetonateTimer;
	int				m_nDetenatorID;
	// Used only while DetonateTrackThink() steers: speed = initial + acceleration * age, up to the maximum
	float			m_flTrackAcceleration;
public:		// written by CNPC_Nihilanth
	// Not drag but how hard it turns, per think (16 a second): 0 = never turns, 1 = faces the target at once
	float			m_flTrackDrag;
protected:
	float			m_flTrackInitialSpeed;
	float			m_flTrackMaxSpeed;
	float			m_flCreationTime;
	Vector			m_vecTargetPos;
	CUtlVector< CHandle< CBaseEntity > > m_DetenatorDeathNoticeList;
	// Closer to the target than this, it stops steering and flies on straight
	float			m_flTrackMinDistance;
	// Closer to the target than this, it explodes
	float			m_flTrackLeadDistance;
};

class CBlackMesaBaseProjectile : public CBlackMesaBaseDetonator
{
public:
	DECLARE_CLASS( CBlackMesaBaseProjectile, CBlackMesaBaseDetonator );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CBlackMesaBaseProjectile();
	virtual ~CBlackMesaBaseProjectile();

	virtual void	Spawn( void );
	virtual void	Precache( void );
	virtual unsigned int PhysicsSolidMaskForEntity( void ) const;
	virtual void	Init( const Vector &vecVelocity, const Vector &vecAngVelocity, CBaseCombatCharacter *pThrower );

protected:
	CNetworkVector( m_vInitialVelocity );
};

CBlackMesaBaseDetonator *ToBlackMesaBaseDetonator( CBaseEntity *pEntity );

#endif // CLIENT_DLL

#endif // BMS_BASEDETENATOR_H
