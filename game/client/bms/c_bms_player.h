//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Client side of the Black Mesa player.
//
//=============================================================================//

#ifndef C_BMS_PLAYER_H
#define C_BMS_PLAYER_H
#ifdef _WIN32
#pragma once
#endif

#include "c_baseplayer.h"
#include "hl_movedata.h"
#include "bms_movedata.h"
#include "Multiplayer/multiplayer_animstate.h"

class C_BlackMesaBaseWeapon;
class C_BlackMesaViewModel;
class CBlackMesaPlayerAnimState;
enum BMWeaponID : unsigned int;

//-----------------------------------------------------------------------------
// Purpose: Per-player state that survives level transitions (nothing of it is
//			networked to the client; DT_PlayerPersistentData is empty here).
//-----------------------------------------------------------------------------
struct PlayerPersistentData_t
{
	DECLARE_CLASS_NOBASE( PlayerPersistentData_t );
	DECLARE_EMBEDDED_NETWORKVAR();
};

class C_BlackMesaPlayer : public C_BasePlayer
{
public:
	DECLARE_CLASS( C_BlackMesaPlayer, C_BasePlayer );
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_BlackMesaPlayer();
	virtual ~C_BlackMesaPlayer();

	static C_BlackMesaPlayer *GetLocalBlackMesaPlayer( void );

	C_BlackMesaBaseWeapon	*GetActiveBlackMesaWeapon( void ) const;
	C_BlackMesaViewModel	*GetBlackMesaViewModel( int iViewModel );
	bool					IsWeaponLowered( void ) const;
	bool					IsSprinting( void ) const;
	bool					IsZooming( void );
	BMWeaponID				GetForcedWeaponDeployID( void );
	void					DoAnimationEvent( PlayerAnimEvent_t event, int nData = 0 );
	void					IncrementRecoil( const QAngle &angPunch, const QAngle &angSnap, const Vector &vecOffset );
	int						GetArmorValue( void );
	void					GetTeamColor( Color &color );

	// New virtuals of retail slots 408-421; the Virtual_<addr> ones are not identified yet.
	virtual void			ResetFlexWeights( CStudioHdr *pStudioHdr );
	virtual void			ClientPlayerRespawn( void );
	virtual float			GetSpawnTime( void ) const;
	virtual void			UpdateCollisionBounds( void );
	virtual surfacedata_t	*GetLadderSurface( const Vector &origin );
	virtual const QAngle	&GetAnimEyeAngles( void );
	virtual Activity		TranslateActivity( Activity baseAct, bool *pRequired = NULL );
	virtual bool			FlashlightIsOn( void );
	virtual bool			FlashlightTurnOn( bool bPlaySound = false );
	virtual void			FlashlightTurnOff( bool bPlaySound = false );
	virtual Vector			GetRagdollEyePosition( void );
	virtual int				Virtual_3b2120( void );
	virtual void			Virtual_3b0150( void );
	virtual bool			ShouldDrawThisPlayer( void );

	void					Function_3b52c0( void );

	LadderMove_t			*GetLadderMove( void ) { return &m_LadderMove; }
	C_BaseEntity			*GetLadderEntity( void ) { return m_hLadder.Get(); }
	void					SetLadderEntity( C_BaseEntity *pLadder ) { m_hLadder.Set( pLadder ); }
	void					ClearPlayUseDenySound( void ) { m_bPlayUseDenySound = false; }

public:
	EHANDLE					m_hClosestNPC;				// 0x16cc
	float					m_flSpeedMod;				// 0x16d0 cl_forwardspeed
	float					m_flExitSpeedMod;			// 0x16d4
	float					m_flSpeedModTime;			// 0x16d8
	Vector					m_vecReceivedOrigin;		// 0x16dc set by the origin proxies
	CNetworkHandle( C_BaseEntity, m_hAutoAimTarget );	// 0x16e8
	CNetworkVector( m_vecAutoAimPoint );				// 0x16ec
	CNetworkVar( bool, m_bAutoAimTarget );				// 0x16f8
	CBlackMesaJumpData		m_JumpData;					// 0x16fc
	QAngle					m_angEyeAngles;				// 0x1718
	CInterpolatedVar< QAngle > m_iv_angEyeAngles;		// 0x1724
	int						m_iUnknown1754;				// 0x1754
	int						m_iUnknown1758;				// 0x1758
	int						m_iUnknown175c;				// 0x175c
	CNetworkVar( int, m_iSpawnCounter );				// 0x1760
	float					m_flSpawnTime;				// 0x1764
	CNetworkVar( float, m_flLastTimeHitEnemyPlayer );	// 0x1768
	CNetworkVar( bool, m_bIsSprinting );				// 0x176c
	CNetworkHandle( C_BaseEntity, m_hLadder );			// 0x1770
	CNetworkVar( bool, m_bSprintEnabled );				// 0x1774
	bool					m_bPlayUseDenySound;		// 0x1775
	LadderMove_t			m_LadderMove;				// 0x1778
	int						m_ArmorValue;				// 0x17a4
	CBlackMesaPlayerAnimState *m_PlayerAnimState;		// 0x17a8
	bool					m_bZooming;					// 0x17ac
	float					m_flUnknown17b0;			// 0x17b0
	void					*m_pUnknownLink17b4[3];		// 0x17b4 intrusive list node (owner list head at +0x1b4c)
	void					*m_pUnknownLink17c0[3];		// 0x17c0 intrusive list node
	CNetworkVar( bool, m_bFlashlightEnabled );			// 0x17cc
	CNetworkVar( int, m_nPlayerState );					// 0x17d0
	int						m_iUnknown17d4;				// 0x17d4
	EHANDLE					m_hRagdoll;					// 0x17d8
	CNetworkHandle( C_BaseEntity, m_hDeathCamera );		// 0x17dc
	CNetworkVar( float, m_flViewRoll );					// 0x17e0
	CNetworkVar( bool, m_bIronSightsClassicZoom );		// 0x17e4
	CNetworkVar( bool, m_bIronSightsSticky );			// 0x17e5
	CNetworkVar( bool, m_bAutoCrouchJump );				// 0x17e6
	CNetworkArray( float, m_flCharacterFlexData, 36 );	// 0x17e8
	LocalFlexController_t	m_CharacterFlexControllers[36];	// 0x1878
	bool					m_bUnknown1908;				// 0x1908
	Vector					m_vecUnknown190c;			// 0x190c
	CNetworkQAngle( m_recoilPunchAngles );				// 0x1918
	CNetworkVector( m_recoilPositionOffset );			// 0x1924
	CNetworkVar( float, m_recoilStartTime );			// 0x1930
	QAngle					m_angUnknown1934;			// 0x1934
	float					m_flUnknown1940;			// 0x1940
	CInterpolatedVar< QAngle > m_iv_recoilPunchAngles;	// 0x1944
	CInterpolatedVar< Vector > m_iv_recoilPositionOffset;	// 0x1974
	bool					m_bPlayerDominated[MAX_PLAYERS+1];		// 0x19a4
	bool					m_bPlayerDominatingMe[MAX_PLAYERS+1];	// 0x19c6
	int						m_iUnknown19e8;				// 0x19e8
	int						m_iUnknown19ec;				// 0x19ec
	PlayerPersistentData_t	m_persistentData;			// 0x19f0

private:
	C_BlackMesaPlayer( const C_BlackMesaPlayer & );
};

inline C_BlackMesaPlayer *ToBlackMesaPlayer( C_BaseEntity *pEntity )
{
	return static_cast< C_BlackMesaPlayer * >( pEntity );
}

// The local player, or the player it is spectating in first person.
C_BasePlayer *GetLocalOrObservedPlayer( void );
// The local player, or the player it is spectating in first person or chase mode.
C_BasePlayer *GetLocalOrObservedOrChasedPlayer( void );
bool IsLocalPlayerEntity( const C_BaseEntity *pEntity );
bool IsLocalOrObservedPlayer( const C_BaseEntity *pEntity );

#endif // C_BMS_PLAYER_H
