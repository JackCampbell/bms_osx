//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Black Mesa player animation state (from the Orange Box multiplayer anim state)
//
//=============================================================================//
#ifndef BM_PLAYERANIMSTATE_H
#define BM_PLAYERANIMSTATE_H
#ifdef _WIN32
#pragma once
#endif

#include "convar.h"
#include "basecombatweapon_shared.h"
#include "Multiplayer/multiplayer_animstate.h"

#ifdef CLIENT_DLL
#define CBlackMesaPlayer C_BlackMesaPlayer
#endif

class CBlackMesaPlayer;

// Black Mesa's player animation events. PlayerAnimEvent_t has other numbers for the same names, so always cast
// one of these: DoAnimationEvent( (PlayerAnimEvent_t)BM_PLAYERANIMEVENT_JUMP ).
enum
{
	BM_PLAYERANIMEVENT_ATTACK_PRIMARY,
	BM_PLAYERANIMEVENT_ATTACK_SECONDARY,				// plays the reload gesture
	BM_PLAYERANIMEVENT_JUMP,
	BM_PLAYERANIMEVENT_RELOAD,							// ignored
	BM_PLAYERANIMEVENT_SNAP_YAW,
	BM_PLAYERANIMEVENT_CUSTOM,
	BM_PLAYERANIMEVENT_CUSTOM_GESTURE,
	BM_PLAYERANIMEVENT_CUSTOM_SEQUENCE,
};

// Gesture Slots.
enum
{
	BM_GESTURE_SLOT_ATTACK_AND_RELOAD,
	BM_GESTURE_SLOT_JUMP,
	BM_GESTURE_SLOT_VCD,
	BM_GESTURE_SLOT_CUSTOM,

	BM_GESTURE_SLOT_COUNT,
};

// Picked from the pose parameters that the player model has
enum BlackMesaAnimType_t
{
	BM_ANIMTYPE_LEGACY,		// move_yaw + body_yaw
	BM_ANIMTYPE_9WAY,		// move_x/move_y + aim_yaw
	BM_ANIMTYPE_NONE,
};

struct BlackMesaPlayerPoseData_t
{
	int			m_iMoveYaw;
	int			m_iAimPitch;
	int			m_iAimYaw;
	int			m_iBodyYaw;
	int			m_iMoveX;
	int			m_iMoveY;

	float		m_flEstimateYaw;
	float		m_flLastAimTurnTime;

	int			m_iAnimType;
	bool		m_bHasJumpGestures;

	void Init()
	{
		m_iMoveYaw = -1;
		m_iAimPitch = -1;
		m_iAimYaw = -1;
		m_iBodyYaw = -1;
		m_iMoveX = -1;
		m_iMoveY = -1;
		m_flEstimateYaw = 0.0f;
		m_flLastAimTurnTime = 0.0f;
		m_iAnimType = BM_ANIMTYPE_NONE;
		m_bHasJumpGestures = false;
	}
};

struct BlackMesaDebugPlayerAnimData_t
{
	float		m_flSpeed;
	float		m_flAimPitch;
	float		m_flAimYaw;
	Vector2D	m_vecMoveYaw;

	void Init()
	{
		m_flSpeed = 0.0f;
		m_flAimPitch = 0.0f;
		m_flAimYaw = 0.0f;
		m_vecMoveYaw.Init();
	}
};

//=============================================================================
//
// Black Mesa Player Animation State
//
class CBlackMesaPlayerAnimState
{
public:

	DECLARE_CLASS_NOBASE( CBlackMesaPlayerAnimState );

	// Creation/Destruction
	CBlackMesaPlayerAnimState( CBlackMesaPlayer *pPlayer );
	virtual ~CBlackMesaPlayerAnimState();

	void ClearAnimationState();
	FORCEINLINE void ClearAnimationStateInline();
	void DoAnimationEvent( PlayerAnimEvent_t event, int nData = 0 );
	Activity CalcMainActivity();
	void Update( float eyeYaw, float eyePitch );
	void Release( void );

	const QAngle &GetRenderAngles();

	virtual Activity TranslateActivity( Activity actDesired );

	// Debug
	void ShowDebugInfo( void );
	void DebugShowAnimState( int iStartLine );

	Activity GetCurrentMainActivity( void ) { return m_eCurrentMainSequenceActivity; }

	void OnNewModel( void );

	// Gestures.
	void	ResetGestureSlots( void );
	void	ResetGestureSlot( int iGestureSlot );
	void	AddVCDSequenceToGestureSlot( int iGestureSlot, int iGestureSequence, bool bAutoKill = true );
	bool	IsGestureSlotActive( int iGestureSlot );

	bool	m_bForceAimYaw;

protected:

	CBlackMesaPlayer *GetBasePlayer( void )			{ return m_pPlayer; }

	virtual int SelectWeightedSequence( Activity activity );
	virtual void RestartMainSequence();

	void GetOuterAbsVelocity( Vector& vel );
	float GetOuterXYSpeed();

	bool HandleJumping( Activity &idealActivity );
	bool HandleDucking( Activity &idealActivity );
	bool HandleMoving( Activity &idealActivity );
	bool HandleSwimming( Activity &idealActivity );
	bool HandleDying( Activity &idealActivity );

	// Gesture Slots
	CUtlVector<GestureSlot_t>		m_aGestureSlots;
	bool	InitGestureSlots( void );
	void	ShutdownGestureSlots( void );
	bool	IsGestureSlotPlaying( int iGestureSlot, Activity iGestureActivity );
	void	AddToGestureSlot( int iGestureSlot, Activity iGestureActivity, bool bAutoKill );
	void	RestartGesture( int iGestureSlot, Activity iGestureActivity, bool bAutoKill = true );
	void	ComputeGestureSequence( CStudioHdr *pStudioHdr );
	void	UpdateGestureLayer( CStudioHdr *pStudioHdr, GestureSlot_t *pGesture );
	void	DebugGestureInfo( void );
#ifdef CLIENT_DLL
	void	RunGestureSlotAnimEventsToCompletion( GestureSlot_t *pGesture );
#endif

	float CalcMovementSpeed( bool *bIsMoving );
	float CalcMovementPlaybackRate( bool *bIsMoving );

	// Pose parameters.
	bool		SetupPoseParameters( CStudioHdr *pStudioHdr );
	void		ComputePoseParam_MoveYaw( CStudioHdr *pStudioHdr );
	void		ComputePoseParam_AimPitch( CStudioHdr *pStudioHdr );
	void		ComputePoseParam_AimYaw( CStudioHdr *pStudioHdr );
	void		EstimateYaw( void );
	void		ConvergeYawAngles( float flGoalYaw, float flYawRate, float flDeltaTime, float &flCurrentYaw );

	float GetCurrentMaxGroundSpeed();
	void ComputeSequences( CStudioHdr *pStudioHdr );
	void ComputeMainSequence();
	void UpdateInterpolators();
	void ResetGroundSpeed( void );
	float GetInterpolatedGroundSpeed( void );

	void ComputeFireSequence();

	bool ShouldUpdateAnimState();

	void				DebugShowAnimStateForPlayer( bool bIsServer );
	void				DebugShowEyeYaw( void );
#ifdef CLIENT_DLL
	void				DebugShowActivity( Activity activity );
#endif

protected:

	CBlackMesaPlayer	*m_pPlayer;

	QAngle				m_angRender;

	// Pose parameters.
	bool							m_bPoseParameterInit;
	BlackMesaPlayerPoseData_t		m_PoseParameterData;
	BlackMesaDebugPlayerAnimData_t	m_DebugAnimData;

	bool						m_bCurrentFeetYawInitialized;
	float						m_flLastAnimationStateClearTime;

	float m_flEyeYaw;
	float m_flEyePitch;
	float m_flGoalFeetYaw;
	float m_flCurrentFeetYaw;
	float m_flLastAimTurnTime;

	// Jumping.
	bool	m_bJumping;
	float	m_flJumpStartTime;
	bool	m_bFirstJumpFrame;

	// Swimming.
	bool	m_bInSwim;
	bool	m_bFirstSwimFrame;

	// Dying
	bool	m_bDying;									// never set
	bool	m_bFirstDyingFrame;

	// Last activity we've used on the lower body. Used to determine if animations should restart.
	Activity m_eCurrentMainSequenceActivity;

	// Specific full-body sequence to play
	int		m_nSpecificMainSequence;

	// Weapon data.
	CHandle<CBaseCombatWeapon>	m_hActiveWeapon;

#ifdef CLIENT_DLL
	float m_flLastGroundSpeedUpdateTime;
	CInterpolatedVar<float> m_iv_flMaxGroundSpeed;
#endif
	float m_flMaxGroundSpeed;
};

#endif // BM_PLAYERANIMSTATE_H
