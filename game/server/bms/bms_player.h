//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: The server side of the player. The client's copy is in c_bms_player.h.
//
//=============================================================================//

#ifndef BMS_PLAYER_H
#define BMS_PLAYER_H
#ifdef _WIN32
#pragma once
#endif

#include "player.h"
#include "ai_speech.h"
#include "hl_movedata.h"
#include "bms_movedata.h"
#include "utldict.h"
#include "Multiplayer/multiplayer_animstate.h"

class CBlackMesaPlayerAnimState;
class CBlackMesaBaseWeapon;
class CBlackMesaViewModel;
class CMultiplayer_Expresser;
class CSoundPatch;
class CBlackMesaPlayer;
class CLogicPlayerProxy;
struct SPlayerModelData;
enum BMWeaponID : unsigned int;

struct SDroppedAmmo
{
	SDroppedAmmo() : m_iAmmoType( 0 ), m_iAmount( 0 ) {}

	int m_iAmmoType;
	int m_iAmount;
};

enum BlackMesaPlayerState
{
	STATE_ACTIVE = 0,
	STATE_INTRO,										// joined, waiting to be allowed to spawn
	STATE_OBSERVER,
	STATE_DYING,										// dead: death camera and freeze camera
	STATE_CONNECTING,
	NUM_PLAYER_STATES
};

struct CBlackMesaPlayerStateInfo
{
	BlackMesaPlayerState m_nPlayerState;
	const char *m_pStateName;

	void (CBlackMesaPlayer::*pfnEnterState)();
	void (CBlackMesaPlayer::*pfnLeaveState)();
	void (CBlackMesaPlayer::*pfnThink)();
};

enum SpeechPriorityType
{
	SPEECH_PRIORITY_LOW,
	SPEECH_PRIORITY_NORMAL,
	SPEECH_PRIORITY_MANUAL,
	SPEECH_PRIORITY_UNINTERRUPTABLE,
};

//-----------------------------------------------------------------------------
// Purpose: Per-player state that survives level transitions.
//-----------------------------------------------------------------------------
struct PlayerPersistentData_t
{
	DECLARE_CLASS_NOBASE( PlayerPersistentData_t );
	DECLARE_EMBEDDED_NETWORKVAR();
	DECLARE_SIMPLE_DATADESC();

	bool m_bPlayedWeaponPickup[MAX_WEAPONS];
};

class CBlackMesaPlayer : public CAI_ExpresserHost<CBasePlayer>
{
public:
	DECLARE_CLASS( CBlackMesaPlayer, CAI_ExpresserHost<CBasePlayer> );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CBlackMesaPlayer();
	virtual ~CBlackMesaPlayer();

	static CBlackMesaPlayer *CreatePlayer( const char *className, edict_t *ed );

	// CBaseEntity
	virtual bool			TestHitboxes( const Ray_t &ray, unsigned int fContentsMask, trace_t& tr );
	virtual bool			ShouldCollide( int collisionGroup, int contentsMask ) const;
	virtual void			Spawn( void );
	virtual void			Precache( void );
	virtual void			PostConstructor( const char *szClassname );
	virtual void			Activate( void );
	virtual void			OnRestore( void );
	virtual IResponseSystem *GetResponseSystem();
	virtual bool			PassesDamageFilter( const CTakeDamageInfo &info );
	virtual void			TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator );
	virtual int				OnTakeDamage( const CTakeDamageInfo &info );
	virtual void			Event_Killed( const CTakeDamageInfo &info );
	virtual void			Event_KilledOther( CBaseEntity *pVictim, const CTakeDamageInfo &info );
	virtual void			ChangeTeam( int iTeamNum ) { ChangeTeam( iTeamNum, false, false ); }
	virtual void			FireBullets( const FireBulletsInfo_t &info );
	virtual void			ModifyOrAppendCriteria( AI_CriteriaSet& set );
	virtual void			GetAimAngles( QAngle &angles );
	virtual void			Splash();
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_flGravity );

	// CBaseAnimating / CBaseFlex / CBaseCombatCharacter
	virtual bool			BecomeRagdollOnClient( const Vector &force );
	virtual void			SetupBones( matrix3x4_t *pBoneToWorld, int boneMask );
	virtual float			PlayScene( const char *pszScene, float flDelay = 0.0f, AI_Response *response = NULL, IRecipientFilter *filter = NULL );
	virtual const impactdamagetable_t &GetPhysicsImpactDamageTable( void );
	virtual bool			ShouldShootMissTarget( CBaseCombatCharacter *pAttacker );
	virtual bool			HandleInteraction( int interactionType, void *data, CBaseCombatCharacter* sourceEnt );
	virtual void			Weapon_Drop( CBaseCombatWeapon *pWeapon, const Vector *pvecTarget = NULL, const Vector *pVelocity = NULL );
	virtual bool			Weapon_Switch( CBaseCombatWeapon *pWeapon, int viewmodelindex = 0 );
	virtual Vector			Weapon_ShootPosition( );
	virtual bool			Weapon_CanSwitchTo( CBaseCombatWeapon *pWeapon );
	virtual int				OnTakeDamage_Alive( const CTakeDamageInfo &info );
	virtual void			NotifyFriendsOfDamage( CBaseEntity *pAttackerEntity );
	virtual Disposition_t	IRelationType( CBaseEntity *pTarget );
	virtual void			RemoveAllWeapons();
	virtual WeaponProficiency_t CalcWeaponProficiency( CBaseCombatWeapon *pWeapon );

	// CBasePlayer
	virtual void			CreateViewModel( int viewmodelindex = 0 );
	virtual void			SetupVisibility( CBaseEntity *pViewEntity, unsigned char *pvs, int pvssize );
	virtual bool			WantsLagCompensationOnEntity( const CBaseEntity *pEntity, const CUserCmd *pCmd, const CBitVec<MAX_EDICTS> *pEntityTransmitBits ) const;
	virtual void			SharedSpawn();
	virtual void			ForceRespawn( void );
	virtual void			InitialSpawn( void );
	virtual void			PlayerDeathThink( void );
	virtual void			PreThink( void );
	virtual void			PostThink( void );
	virtual void			CalcViewRoll( QAngle& eyeAngles );
	virtual void			RemoveAllItems( bool removeSuit );
	virtual void			ExitLadder();
	virtual surfacedata_t	*GetLadderSurface( const Vector &origin );
	virtual void			SetFlashlightEnabled( bool bState );
	virtual int				FlashlightIsOn( void );
	virtual bool			FlashlightTurnOn( bool playSound = false );
	virtual void			FlashlightTurnOff( bool playSound = false );
	virtual bool			IsIlluminatedByFlashlight( CBaseEntity *pEntity, float *flReturnDot );
	virtual void			UpdateStepSound( surfacedata_t *psurface, const Vector &vecOrigin, const Vector &vecVelocity );
	virtual void			DeathSound( const CTakeDamageInfo &info );
	virtual void			SetAnimation( PLAYER_ANIM playerAnim );
	virtual void			CheatImpulseCommands( int iImpulse );
	virtual bool			ClientCommand( const CCommand &args );
	virtual bool			ModeWantsSpectatorGUI( int iMode );
	virtual bool			SetObserverMode( int mode );
	virtual bool			SetObserverTarget( CBaseEntity * target );
	virtual CBaseEntity		*FindNextObserverTarget( bool bReverse );
	virtual int				GetNextObserverSearchStartPoint( bool bReverse );
	virtual bool			IsValidObserverTarget( CBaseEntity * target );
	virtual void			CheckObserverSettings();
	virtual void			ValidateCurrentObserverTarget( void );
	virtual void			AttemptToExitFreezeCam( void );
	virtual bool			BumpWeapon( CBaseCombatWeapon *pWeapon );
	virtual void			ItemPostFrame( void );
	virtual void			GiveNamedItemPreSpawn( CBaseEntity *pItem, bool bForce );
	virtual void			WaterMove( void );
	virtual void			PlayerUse( void );
	virtual void			PlayUseDenySound();
	virtual void			PickupObject( CBaseEntity *pObject, bool bLimitMassAndSize = true );
	virtual void			ForceDropOfCarriedPhysObjects( CBaseEntity *pOnlyIfHoldindThis = NULL );
	virtual float			GetHeldObjectMass( IPhysicsObject *pHeldObject );
	virtual void			PlayerRunCommand( CUserCmd *ucmd, IMoveHelper *moveHelper );
	virtual void			ChangeTeam( int iTeamNum, bool bAutoTeam, bool bSilent );
	virtual void			ModifyOrAppendPlayerCriteria( AI_CriteriaSet& set );
	virtual bool			IsFollowingPhysics( void );
	virtual void			InitVCollision( const Vector &vecAbsOrigin, const Vector &vecAbsVelocity );
	virtual bool			IsReadyToPlay( void );
	virtual void			EquipSuit( bool bPlayEffects = true );
	virtual void			UpdateCollisionBounds( void );
	virtual const char		*GetBurnPainSound( void );
	virtual const char		*GetFallPainSound( void );
	virtual const char		*GetDrownStartSound( void );
	virtual const char		*GetDrownContinueSound( void );
	virtual CAI_Expresser	*GetExpresser();
	virtual void			CalcPlayerView( Vector& eyeOrigin, QAngle& eyeAngles, float& fov );
	IMPLEMENT_NETWORK_VAR_FOR_DERIVED( m_ArmorValue );

	// CAI_ExpresserHost / CAI_ExpresserSink
	virtual bool			Speak( AIConcept_t concept, const char *modifiers = NULL, char *pszOutResponseChosen = NULL, size_t bufsize = 0, IRecipientFilter *filter = NULL );
	virtual void			OnSpokeConcept( AIConcept_t concept, AI_Response *response );

	// CBlackMesaPlayer
	virtual bool			SpeakIfAllowed( AIConcept_t concept, SpeechPriorityType priority, const char *modifiers = NULL, char *pszOutResponseChosen = NULL, size_t bufsize = 0, IRecipientFilter *filter = NULL );
	virtual CMultiplayer_Expresser *GetMultiplayerExpresser();
	virtual void			CheckTimeBasedDamage( void );
	virtual float			GetSpawnTime() const;
	virtual bool			TryToPutPlayerInGame( void );
	virtual bool			IsPlayerAbleToSpawn() const;
	void					GiveDefaultItems( void );
	void					ClearAllDominations( void );
	void					RemoveDominationIndex( CBlackMesaPlayer *pPlayer );
	bool					RemoveLongJump( void );
	void					OnClientSettingsChanged( void );
	void					NoteWeaponFired( void );
	void					DoAnimationEvent( PlayerAnimEvent_t event, int nData = 0 );
	CBlackMesaBaseWeapon	*GetActiveBlackMesaWeapon( void ) const;
	bool					IsWeaponLowered( void ) const;
	CBlackMesaViewModel		*GetBlackMesaViewModel( int iViewModel );

	virtual bool			UsesSpawnpointWeapons() const;
	virtual void			SetUsesSpawnpointWeapons( bool bUses );
	virtual float			GetHitgroupDamageScale( int iHitGroup, const CTakeDamageInfo &info );
	virtual bool			ShouldPlayerGib( const CTakeDamageInfo &info );
	virtual void			PainSound( const CTakeDamageInfo &info );
	virtual void			SpeakSeizeDrowning( void );
	virtual void			StartAdmireGlovesAnimation( void );
	virtual void			HandleAdmireGlovesAnimation( void );
	virtual int				GetMaxBattery() const;
	virtual Activity		TranslateActivity( Activity baseAct, bool *pRequired = NULL );
	virtual bool			CanBeAutoBalanced() const;
	virtual void			UpdateAutoBalanceScore( void );
	virtual int				GetAutoBalanceScore() const;
	virtual bool			IsHoldingEntity( CBaseEntity *pEnt );
	virtual CBaseEntity		*GetHeldObject( void );
	virtual void			ToggleZoom( void );
	virtual void			StartZooming( void );
	virtual void			StopZooming( void );
	virtual bool			IsZooming( void );
	virtual void			CheckSuitZoom( void );
	virtual bool			ShouldKeepLockedAutoaimTarget( EHANDLE hLockedTarget );
	virtual void			SuspendUse( float flDuration );
	virtual void			CreateAmmoBox( void );

	void					PlayerThink( void );
	bool					EquipLongJump( bool bSilent );
	bool					ApplyBattery( float flPower, bool bSilent );
	void					DestroyRagdoll( void );
	void					ClearRecoil( bool bClearPunch );
	void					IncrementRecoil( const QAngle &angPunch, const QAngle &angSnap, const Vector &vecOffset );

	void					InputForceDropPhysObjects( inputdata_t &data );
	void					InputPerformForcedWeaponDeploy( inputdata_t &inputdata );

	CBlackMesaJumpData		*GetJumpData() { return &m_JumpData; }
	bool					IsSprinting( void ) const;
	bool					IsWalking( void ) const { return m_bIsWalking; }
	void					OnFullyConnected( void );

	void					StateEnter( int nState );
	void					StateLeave( void );
	void					StateTransition( int nState );
	CBlackMesaPlayerStateInfo *StateLookupInfo( int nState );
	void					StateEnter_ACTIVE( void );
	void					StateThink_ACTIVE( void );
	void					StateEnter_INTRO( void );
	void					StateThink_INTRO( void );
	void					StateEnter_OBSERVER( void );
	void					StateThink_OBSERVER( void );
	void					StateEnter_DYING( void );
	void					StateThink_DYING( void );

	CAI_Expresser			*CreateExpresser( void );
	bool					GetResponseSceneFromConcept( AIConcept_t concept, char *pszScene, int nBufSize );
	void					UpdateExpression( void );
	void					ClearExpression( void );

	void					SetRadiationChargeState( bool bState );
	bool					GetRadiationChargeState( void );
	void					PerformForcedWeaponDeployByID( BMWeaponID iWeaponID );
	BMWeaponID				GetForcedWeaponDeployID( void );

	void					GetCharacterModelData( const char *pszCharacter, const char **ppszModel, const SPlayerModelData **ppData );
	int						ValidatePlayerSkin( int nSkin );
	void					SetCharacterSkin( int nSkin );
	void					SetCharacterType( const char *pszCharacter );
	void					SetCharacterColors( color32 (&colors)[3] );
	void					ApplyCharacterBodyGroupOverrides( int nSkin, const SPlayerModelData *pData );
	void					SetPlayerModel( void );

	void					SwitchToDefaultWeapon( void );
	void					GiveAllItems( void );
	void					TraceBloodEffect( float flDamage, const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr );
	void					TraceArmorEffect( int iArmor, const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr );
	void					CmdJoinTeam( int iTeam );
	void					DoLongJumpBreak( void );
	void					OnFinishDuck( void );
	static bool				CanPickupObject( CBaseEntity *pObject, float massLimit, float sizeLimit );
	void					SetSprintingEnabled( bool bEnabled );
	void					SetSprinting( bool bSprinting );
	void					OnAutoRunChanged( bool bAutoRun );
	void					CheckNPCFlashlightIlluminance( void );
	void					CreateRagdollEntity( int nDeathFlags );
	void					DeathCamEntity( void );
	bool					IsReadyToSpawn( void ) const;
	void					HandleFadeToBlack( void );
	CBaseEntity				*FindNearestObservableTarget( Vector vecOrigin, float flMaxDist );
	void					FindInitialObserverTarget( void );
	int						BuildObservableEntityList( void );
	Activity				GetFlinchActivity( void );
	void					OnAutoBalance( void );
	bool					IsDominating( CBlackMesaPlayer *pPlayer );
	void					UpdateDomination( CBaseEntity *pVictim );
	void					ResetDomination( CBaseEntity *pKiller );
	void					AddTripmine( CBaseEntity *pTripmine );
	void					RemoveTripmine( CBaseEntity *pTripmine );
	void					RemoveAllTripmines( void );
	void					NotifyScriptsOfDeath( void );
	void					DropAmmoBox( const CUtlVector< SDroppedAmmo > &ammo );
	void					SimulateSprint( void );
	bool					CanSprint( void ) const;
	void					StartWalking( void );
	void					StopWalking( void );
	const QAngle			&GetAnimEyeAngles( void );
	bool					CanUseFlashlight( void ) const;
	void					UpdateFlashlightImpulse( void );
	bool					GetTeamColor( Color &color );
	void					SimulateRecoil( void );
	void					ClearPlayUseDenySound( void );
	LadderMove_t			*GetLadderMove( void );
	CBaseEntity				*GetLadderEntity( void );
	void					SetLadderEntity( CBaseEntity *pLadder );
	CLogicPlayerProxy		*GetPlayerProxy( void );
	void					FirePlayerProxyOutput( const char *pszOutputName, variant_t variant, CBaseEntity *pActivator, CBaseEntity *pCaller );
	void					UpdateFXVolume( void );
	void					UpdateWeaponPosture( void );
	bool					ShouldRunRateLimitedCommand( const CCommand &args );

public:
	static bool				m_bBlackMesaPlayerNeedsPrecache;

	CNetworkVarEmbedded( CBlackMesaJumpData, m_JumpData );
	int						m_iKillsAgainstPlayer[MAX_PLAYERS+1];	// in a row, by entity index
	int						m_iDeathsByPlayer[MAX_PLAYERS+1];
	CNetworkArray( bool, m_bPlayerDominated, MAX_PLAYERS+1 );
	CNetworkArray( bool, m_bPlayerDominatingMe, MAX_PLAYERS+1 );
	CNetworkQAngleXYZ( m_angEyeAngles );
	CNetworkVar( bool, m_iSpawnCounter );				// flips at every spawn
	float					m_flSpawnTime;
	CNetworkVar( float, m_flLastTimeHitEnemyPlayer );
	CNetworkVar( bool, m_bIsSprinting );
	CNetworkVar( bool, m_bSprintEnabled );
	bool					m_bIsWalking;				// slow walk with silent steps
	float					m_flAdmireGlovesAnimTime;
	CSoundPatch				*m_sndLJBreak;
	int						m_iLastWeaponFireUsercmd;
	CUtlDict< float, int >	m_RateLimitLastCommandTimes;
	CNetworkVar( EHANDLE, m_hLadder );
	LadderMove_t			m_LadderMove;
	bool					m_bPlayUseDenySound;
	CBlackMesaPlayerAnimState *m_PlayerAnimState;
	float					m_flNextFlinchTime;
	CNetworkVar( bool, m_bZooming );
	CNetworkVar( bool, m_bFlashlightEnabled );
	float					m_flNextFlashlightCheckTime;
	CBlackMesaPlayerStateInfo *m_pCurStateInfo;
	CNetworkVar( int, m_nPlayerState );
	bool					m_bAbortFreezeCam;
	bool					m_bPlayedFreezeCamSound;
	CUtlVector< EHANDLE >	m_hObservableEntities;
	CNetworkHandle( CBaseEntity, m_hRagdoll );
	CNetworkHandle( CBaseEntity, m_hPlayerProxy );
	float					m_flTimeUseSuspended;
	float					m_flTargetFindTime;
	bool					m_bUseCappedPhysicsDamageTable;
	CNetworkHandle( CBaseEntity, m_hDeathCamera );		// falls with the body, dead players see from it
	int						m_iAutoBalanceScore;
	float					m_flLastAutoBalanceTime;
	float					m_flConnectTime;
	CNetworkVar( float, m_flViewRoll );
	CNetworkVar( bool, m_bIronSightsClassicZoom );
	CNetworkVar( bool, m_bIronSightsSticky );
	CNetworkVar( bool, m_bAutoCrouchJump );
	CNetworkArray( float, m_flCharacterFlexData, 36 );
	char					m_szCharacterName[32];
	color32					m_CharacterColors[3];
	bool					m_bClientSettingsReceived;
	CMultiplayer_Expresser	*m_pExpresser;
	int						m_iCurrentSpeechPriority;
	int						m_iPendingSpeechPriority;
	CountdownTimer			m_RespawnTimer;				// despite its name: 1.5 s between spoken pain lines
	string_t				m_iszExpressionScene;
	EHANDLE					m_hExpressionSceneEnt;
	float					m_flNextRandomExpressionTime;
	int						m_iHealthBeforeDamage;
	CountdownTimer			m_PainSoundTimer;			// despite its name: spawn protection
	CNetworkQAngleXYZ( m_recoilPunchAngles );
	CNetworkVectorXYZ( m_recoilPositionOffset );
	CNetworkVar( float, m_recoilStartTime );
	CUtlVector< EHANDLE >	m_hTripmines;
	bool					m_bHoldingUse;				// despite its name: joined but not died yet, spectator FOV is 100
	bool					m_bUsesSpawnpointWeapons;
	CNetworkVarEmbedded( PlayerPersistentData_t, m_persistentData );
	bool					m_bRadiationChargeState;
	int						m_iForcedWeaponDeployID;
	float					m_flAutoAimLockTime;
	CNetworkHandle( CBaseEntity, m_hAutoAimTarget );
	CNetworkVector( m_vecAutoAimPoint );
	CNetworkVar( bool, m_bAutoAimTarget );
};

inline CBlackMesaPlayer *ToBlackMesaPlayer( CBaseEntity *pEntity )
{
	if ( !pEntity || !pEntity->IsPlayer() )
		return NULL;

	return static_cast< CBlackMesaPlayer* >( pEntity );
}

#ifdef BMS_WIN32_SERVER
// The first derived player vtable emits these methods in bms_bot_temp.obj.
#include "bms_player_accessors.inl"
#endif

#endif // BMS_PLAYER_H
