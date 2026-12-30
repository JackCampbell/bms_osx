//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: The client's copy of the player. The server side is in bms_player.h.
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
#include "particles_new.h"

class C_BlackMesaBaseWeapon;
class C_BlackMesaViewModel;
class CBlackMesaPlayerAnimState;
struct Beam_t;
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
	DECLARE_DATADESC();

	C_BlackMesaPlayer();
	virtual ~C_BlackMesaPlayer();

	static C_BlackMesaPlayer *GetLocalBlackMesaPlayer( void );

	C_BlackMesaBaseWeapon	*GetActiveBlackMesaWeapon( void ) const;
	C_BlackMesaViewModel	*GetBlackMesaViewModel( int iViewModel );
	bool					IsWeaponLowered( void ) const;
	bool					IsSprinting( void ) const;
	bool					CanSprint( void ) const;
	void					SetSprinting( bool bSprinting );
	void					StartWalking( void );
	void					StopWalking( void );
	bool					CanUseFlashlight( void ) const;
	void					UpdateFlashlightImpulse( void );
	bool					IsZooming( void ) { return m_bZooming; }
	CBlackMesaJumpData		*GetJumpData() { return &m_JumpData; }
	BMWeaponID				GetForcedWeaponDeployID( void );
	void					DoAnimationEvent( PlayerAnimEvent_t event, int nData = 0 );
	void					IncrementRecoil( const QAngle &angPunch, const QAngle &angSnap, const Vector &vecOffset );
	int						GetArmorValue( void );
	bool					GetTeamColor( Color &color );
	void					SimulateSprint( void );
	void					SimulateRecoil( void );
	void					ClearRecoil( bool bClearPunch );

	// Shared with CBlackMesaPlayer (bms_player_shared.cpp)
	virtual void			GetAimAngles( QAngle &angles );
	virtual bool			ShouldCollide( int collisionGroup, int contentsMask ) const;
	virtual void			SharedSpawn();
	virtual void			UpdateStepSound( surfacedata_t *psurface, const Vector &vecOrigin, const Vector &vecVelocity );
	virtual void			FireBullets( const FireBulletsInfo_t &info );
	virtual void			ItemPostFrame( void );
	virtual void			CalcViewRoll( QAngle& eyeAngles );
	virtual void			ExitLadder();
	virtual void			CalcPlayerView( Vector& eyeOrigin, QAngle& eyeAngles, float& fov );

	// C_BasePlayer overrides
	virtual void			TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	virtual void			Spawn( void );
	virtual const Vector	&GetRenderOrigin( void );
	virtual const QAngle	&GetRenderAngles( void );
	virtual Vector			GetObserverCamOrigin( void );
	virtual int				DrawModel( int flags );
	virtual void			GetRenderBounds( Vector &theMins, Vector &theMaxs );
	virtual void			GetShadowRenderBounds( Vector &mins, Vector &maxs, ShadowType_t shadowType );
	virtual void			NotifyShouldTransmit( ShouldTransmitState_t state );
	virtual void			ClientThink( void );
	virtual void			SetupWeights( const matrix3x4_t *pBoneToWorld, int nFlexWeightCount, float *pFlexWeights, float *pFlexDelayedWeights );
	virtual void			AddEntity( void );
	virtual void			Simulate( void );
	virtual void			OnDataChanged( DataUpdateType_t updateType );
	virtual void			OnPreDataChanged( DataUpdateType_t updateType );
	virtual CStudioHdr		*OnNewModel( void );
	virtual ShadowType_t	ShadowCastType( void );
	virtual const QAngle	&EyeAngles( void );
	virtual bool			GetShadowCastDirection( Vector *pDirection, ShadowType_t shadowType ) const;
	virtual void			BuildTransformations( CStudioHdr *pStudioHdr, Vector *pos, Quaternion q[], const matrix3x4_t &cameraTransform, int boneMask, CBoneBitList &boneComputed );
	virtual C_BaseAnimating	*BecomeRagdollOnClient( const SClientRagdollParams &params );
	virtual void			UpdateClientSideAnimation( void );
	virtual void			UnknownVirtual318( void );	// the local player's entity arrived
	virtual bool			CreateMove( float flInputSampleTime, CUserCmd *pCmd );
	virtual IRagdoll		*GetRepresentativeRagdoll( void ) const;
	virtual void			PreThink( void );
	virtual float			GetFOV( void );
	virtual bool			UnknownVirtual390( void );	// always false
	virtual void			CalcInEyeCamView( Vector &eyeOrigin, QAngle &eyeAngles, float &fov );
	virtual void			CalcDeathCamView( Vector &eyeOrigin, QAngle &eyeAngles, float &fov );

	// New in this class, not in C_BasePlayer
	virtual void			ResetFlexWeights( CStudioHdr *pStudioHdr );
	virtual void			ClientPlayerRespawn( void );
	virtual float			GetSpawnTime( void ) const;
	virtual void			UpdateCollisionBounds( void );
	virtual surfacedata_t	*GetLadderSurface( const Vector &origin );
	virtual const QAngle	&GetAnimEyeAngles( void );
	virtual Activity		TranslateActivity( Activity baseAct, bool *pRequired = NULL );
	virtual int				FlashlightIsOn( void );
	virtual bool			FlashlightTurnOn( bool bPlaySound = false );
	virtual void			FlashlightTurnOff( bool bPlaySound = false );
	virtual Vector			GetRagdollEyePosition( void );
	virtual int				Virtual_3b2120( void );		// always 0, nothing calls it
	virtual bool			TestMove( const Vector &pos, float fVertDist, float radius, const Vector &objPos, const Vector &objDir );
	virtual bool			ShouldDrawThisPlayer( void );

	void					InitBoneControllers( void );
	void					UpdateUnderwaterEffect( void );
	void					ReleaseFlashlight( void );
	void					UpdateFlashlightEffects( void );
	void					PerformClientSideNPCSpeedModifiers( CUserCmd *pCmd );
	void					AvoidPlayers( CUserCmd *pCmd );
	void					UpdateAutoAimView( void );
	void					UpdateCharacterFlexes( bool bFindControllers );
	void					PerformClientSideObstacleAvoidance( CUserCmd *pCmd );
	void					ApplyCharacterPreset( void );

	LadderMove_t			*GetLadderMove( void );
	C_BaseEntity			*GetLadderEntity( void );
	void					SetLadderEntity( C_BaseEntity *pLadder );
	void					ClearPlayUseDenySound( void ) {}
	NOINLINE bool			IsUsingClassicZoom( void ) const { return m_bIronSightsClassicZoom || g_pGameRules->IsMultiplayer(); }

public:
	EHANDLE					m_hClosestNPC;				// 0x16cc
	float					m_flSpeedMod;				// 0x16d0 cl_forwardspeed
	float					m_flSpeedModTime;			// 0x16d4
	float					m_flExitSpeedMod;			// 0x16d8
	Vector					m_vecReceivedOrigin;		// 0x16dc set by the origin proxies
	CNetworkHandle( C_BaseEntity, m_hAutoAimTarget );	// 0x16e8
	CNetworkVector( m_vecAutoAimPoint );				// 0x16ec
	CNetworkVar( bool, m_bAutoAimTarget );				// 0x16f8
	CBlackMesaJumpData		m_JumpData;					// 0x16fc
	QAngle					m_angEyeAngles;				// 0x1718
	CInterpolatedVar< QAngle > m_iv_angEyeAngles;		// 0x1724
	int						m_iOldSpawnCounter;			// 0x1754
	int						m_iOldHealth;				// 0x1758
	int						m_iOldTeam;					// 0x175c
	CNetworkVar( int, m_iSpawnCounter );				// 0x1760
	float					m_flSpawnTime;				// 0x1764
	CNetworkVar( float, m_flLastTimeHitEnemyPlayer );	// 0x1768
	CNetworkVar( bool, m_bIsSprinting );				// 0x176c
	CNetworkVar( EHANDLE, m_hLadder );					// 0x1770
	CNetworkVar( bool, m_bSprintEnabled );				// 0x1774
	bool					m_bIsWalking;				// 0x1775
	LadderMove_t			m_LadderMove;				// 0x1778
	int						m_ArmorValue;				// 0x17a4
	CBlackMesaPlayerAnimState *m_PlayerAnimState;		// 0x17a8
	bool					m_bZooming;					// 0x17ac
	Beam_t					*m_pFlashlightBeam;			// 0x17b0
	CUtlReference< CNewParticleEffect > m_hFlashlightEffect;		// 0x17b4 third-person beam
	CUtlReference< CNewParticleEffect > m_hLocalFlashlightEffect;	// 0x17c0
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
	bool					m_bDuckJumping;				// 0x1908
	float					m_flDuckJumpStartTime;		// 0x190c
	float					m_flDuckJumpTime;			// 0x1910
	float					m_flDuckJumpFraction;		// 0x1914
	CNetworkQAngle( m_recoilPunchAngles );				// 0x1918
	CNetworkVector( m_recoilPositionOffset );			// 0x1924
	CNetworkVar( float, m_recoilStartTime );			// 0x1930
	float					m_flRecoilSnapTime;			// 0x1934 view snap left (IncrementRecoil / SimulateRecoil)
	QAngle					m_angRecoilSnap;			// 0x1938
	CInterpolatedVar< QAngle > m_iv_recoilPunchAngles;	// 0x1944
	CInterpolatedVar< Vector > m_iv_recoilPositionOffset;	// 0x1974
	bool					m_bPlayerDominated[MAX_PLAYERS+1];		// 0x19a4
	bool					m_bPlayerDominatingMe[MAX_PLAYERS+1];	// 0x19c6
	CNewParticleEffect		*m_pUnderwaterEffect;		// 0x19e8
	float					m_flWaterSurfaceZ;			// 0x19ec
	PlayerPersistentData_t	m_persistentData;			// 0x19f0

#ifdef PLATFORM_64BITS
	// Used by the HUD units, which include this header through hud_bms_player.h.
	bool IsPlayerDominated( int iPlayerIndex ) { return ( iPlayerIndex >= 1 && iPlayerIndex <= MAX_PLAYERS ) ? m_bPlayerDominated[iPlayerIndex] : false; }
	bool IsPlayerDominatingMe( int iPlayerIndex ) { return ( iPlayerIndex >= 1 && iPlayerIndex <= MAX_PLAYERS ) ? m_bPlayerDominatingMe[iPlayerIndex] : false; }
#endif

private:
	C_BlackMesaPlayer( const C_BlackMesaPlayer & );
};

#ifdef PLATFORM_64BITS
// i386 post-process overlay read byte 0x17e4. Pointer members move this bool.
static_assert( offsetof( C_BlackMesaPlayer, m_bIronSightsClassicZoom ) != 0x17e4, "i386 classic-zoom overlay" );
#endif

inline C_BlackMesaPlayer *ToBlackMesaPlayer( C_BaseEntity *pEntity )
{
	return static_cast< C_BlackMesaPlayer * >( pEntity );
}

inline C_BlackMesaPlayer *ToBlackMesaPlayer( C_BaseCombatCharacter *pCharacter )
{
	if ( !pCharacter || !pCharacter->IsPlayer() )
		return NULL;

	return static_cast< C_BlackMesaPlayer * >( pCharacter );
}

inline C_BlackMesaPlayer *ToBlackMesaPlayer( C_BasePlayer *pPlayer )
{
	return static_cast< C_BlackMesaPlayer * >( pPlayer );
}

// The local player, or the player it is spectating in first person.
C_BasePlayer *GetLocalOrObservedPlayer( void );
// The local player, or the player it is spectating in first person or chase mode.
C_BasePlayer *GetLocalOrObservedOrChasedPlayer( void );
// The local player if pEntity is the player it spectates in first person or chase mode, else pEntity.
C_BaseEntity *GetLocalPlayerIfObserved( C_BaseEntity *pEntity );
bool IsLocalPlayerEntity( const C_BaseEntity *pEntity );
bool IsLocalOrObservedPlayer( const C_BaseEntity *pEntity );
bool IsLocalOrObservedOrChasedPlayer( const C_BaseEntity *pEntity );

#endif // C_BMS_PLAYER_H
