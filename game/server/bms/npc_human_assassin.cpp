//========= Copyright Valve Corporation, All rights reserved. ============//

// npc_human_assassin: black ops assassin with two pistols, who flips away when shot at and cloaks on hard.
// Shipped values (skill.cfg):
// - Health 42 (sk_human_assassin_health).
// - Pistols: bursts of 8 shots 0.2 s apart, then 2 s rest, up to 512 units. Damage and spread come from npc_attack in
//   weapon_assassin_glock.dmx (5 damage), not from sk_human_assassin_pistol_damage and _spread.
// - Melee: within 75 units, 10 damage counted twice, see HandleAnimEvent().
// - Flips up to 256 units aside or back when hurt by an enemy who faces the assassin, at most once a second.
// - Takes cover when a player both is visible and faces the assassin, otherwise tries to flank.
// - Cloak: only on hard (skill 3), or on any skill with sk_human_assassin_force_cloak 1.
// - Drops one glock magazine on death (no weapon).
#include "cbase.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_sentence.h"
#include "ai_blended_movement.h"
#include "ai_moveprobe.h"
#include "ai_baseactor.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_fragevade.h"
#include "ai_behavior_standoff.h"
#include "SpriteTrail.h"
#include "ai_route.h"
#include "ai_senses.h"
#include "ai_tacticalservices.h"
#include "ai_hint.h"
#include "te_effect_dispatch.h"
#include "npcevent.h"
#include "bms_shareddefs.h"
#include "ai_behavior_actbusy.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// _damage and _spread are only read in FireBullets(), which the pistols never call. Edit weapon_assassin_glock.dmx.
ConVar sk_human_assassin_pistol_damage( "sk_human_assassin_pistol_damage", "3", 0 );
ConVar sk_human_assassin_pistol_spread( "sk_human_assassin_pistol_spread", "0.04362", 0 );
ConVar sk_human_assassin_pistol_burstinterval( "sk_human_assassin_pistol_burstinterval", "0.15", 0 );
ConVar sk_human_assassin_pistol_burstcount( "sk_human_assassin_pistol_burstcount", "2", 0 );
ConVar sk_human_assassin_pistol_restinterval( "sk_human_assassin_pistol_restinterval", "1", 0 );
ConVar sk_human_assassin_pistol_range( "sk_human_assassin_pistol_range", "512", 0 );
ConVar sk_human_assassin_melee_range( "sk_human_assassin_melee_range", "75", 0 );
ConVar sk_human_assassin_melee_damage( "sk_human_assassin_melee_damage", "25", 0 );
ConVar sk_human_assassin_melee_viewpunch( "sk_human_assassin_melee_viewpunch", "0", 0 );
ConVar sk_human_assassin_health( "sk_human_assassin_health", "100", 0 );
ConVar sk_human_assassin_flip_hratio( "sk_human_assassin_flip_hratio", "128", 0 );	// jump length per loop of the glide animation (looks only)
ConVar sk_human_assassin_jump_rise( "sk_human_assassin_jump_rise", "300", 0 );
ConVar sk_human_assassin_jump_distance( "sk_human_assassin_jump_distance", "756", 0 );
ConVar sk_human_assassin_jump_drop( "sk_human_assassin_jump_drop", "756", 0 );
// Time to fade back into the cloak after each of these. _damage and _shoot are seconds; _flip and _melee are multiples
// of the jump or melee animation length.
ConVar sk_human_assassin_decloak_damage( "sk_human_assassin_decloak_damage", "4", 0 );
ConVar sk_human_assassin_decloak_flip( "sk_human_assassin_decloak_flip", "3", 0 );
ConVar sk_human_assassin_decloak_melee( "sk_human_assassin_decloak_melee", "3", 0 );
ConVar sk_human_assassin_decloak_shoot( "sk_human_assassin_decloak_shoot", "0.2", 0 );
ConVar sk_human_assassin_force_cloak( "sk_human_assassin_force_cloak", "0", 0 );
ConVar sk_human_assassin_use_voice( "sk_human_assassin_use_voice", "0", 0 );	// 0 = no spoken sentences, only pain and death sounds

class CAI_AssassinMotor : public CAI_BlendedMotor
{
public:
	DECLARE_CLASS( CAI_AssassinMotor, CAI_BlendedMotor );

	CAI_AssassinMotor( CAI_BaseNPC *pOuter ) : CAI_BlendedMotor( pOuter ) {}

	virtual void MoveJumpStart( Vector const& a0 );
	virtual int MoveJumpExecute();
	virtual AIMoveResult_t MoveJumpStop();

	void ReCloak( float flTime, bool bDecloak );

private:
	FORCEINLINE void ReCloakInline( float flTime, bool bDecloak );

	Vector	m_vecJumpVelocity;	// 0xf4
	float	m_flJumpSpeed;		// 0x100
	float	m_flJumpTime;		// 0x104
	// sizeof 0x108
};

extern ConVar skill;
extern const char *g_pModelNameLaser;

static int AE_MELEE_ATTACK_HIGH;
static int AE_MELEE_ATTACK_LOW;
static int AE_PISTOL_FIRE_RIGHT;
static int AE_PISTOL_FIRE_LEFT;
static int ACT_ASSASSIN_FLIP_PISTOL;
static int ACT_ASSASSIN_FLIP_PISTOL_JUMP;
static int ACT_ASSASSIN_FLIP_PISTOL_GLIDE;
static int ACT_ASSASSIN_FLIP_PISTOL_LAND;

enum
{
	TASK_HUMAN_ASSASSIN_FIND_FLIP = LAST_SHARED_TASK,	// 150
};

enum
{
	// Set by CheckForceFlip() when there is room to flip away.
	COND_ASSASSIN_FORCE_FLIP = LAST_SHARED_CONDITION,	// 0
};

enum
{
	SCHED_ASSASSIN_FLANK_ENEMY = LAST_SHARED_SCHEDULE,	// 88
	SCHED_ASSASSIN_RUN_RANDOM,	// 89
	SCHED_ASSASSIN_TAKE_COVER_FROM_ENEMY,	// 90
	SCHED_ASSASSIN_FORCE_FLIP,	// 91
};

class CNPC_Human_Assassin : public CAI_BaseActor
{
public:
	DECLARE_CLASS( CNPC_Human_Assassin, CAI_BaseActor );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual void Event_Killed( CTakeDamageInfo const& a0 );
	virtual void FireBullets( FireBulletsInfo_t const& a0 );
	virtual float GetIdealSpeed() const;
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual Vector Weapon_ShootPosition();
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual void DoMuzzleFlash();
	virtual bool CreateComponents();
	virtual CAI_Motor * CreateMotor();
	virtual void GatherConditions();
	virtual void PrescheduleThink();
	virtual int SelectSchedule();
	virtual int TranslateSchedule( int a0 );
	virtual void StartTask( Task_t const* a0 );
	virtual void RunTask( Task_t const* a0 );
	virtual bool IsInterruptable();
	virtual void BuildScheduleTestBits();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual void FoundEnemySound();
	virtual bool ShouldPlayIdleSound();
	virtual bool IsJumpLegal( Vector const& a0, Vector const& a1, Vector const& a2 ) const;
	virtual float GetMaxJumpSpeed() const;
	virtual float GetJumpGravity() const;
	virtual void OnRangeAttack1();
	virtual void OnUpdateShotRegulator();
	void CheckForceFlip();
	void ShootDuringFlip();
	bool IsFlipping() { return GetActivity() == ACT_ASSASSIN_FLIP_PISTOL_JUMP || GetActivity() == ACT_ASSASSIN_FLIP_PISTOL_GLIDE || GetActivity() == ACT_ASSASSIN_FLIP_PISTOL_LAND || GetActivity() == ACT_ASSASSIN_FLIP_PISTOL; }
	bool CanFlipAlongPath();
	// Shows the assassin and fades back to invisible over flDecloakTime seconds. bDecloak true caps repeated messages
	// instead of restarting the time, see ReceiveMessage() in c_npc_human_assassin.cpp.
	void Decloak( float flDecloakTime, bool bDecloak );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual bool CreateBehaviors();

	DEFINE_CUSTOM_AI;

private:
	CAI_AssaultBehavior		m_AssaultBehavior;	// 0x1064
	CAI_FragEvadeBehavior	m_FragEvadeBehavior;	// 0x1098
	CAI_StandoffBehavior	m_StandoffBehavior;	// 0x10b0
	bool	m_bFireRight;	// 0x117c
	char	m_pad_117d[3];
	CHandle<CBaseCombatWeapon>	m_pSecondWeapon;	// 0x1180	// left hand pistol, only for looks
	float	m_flFlipTime;	// 0x1184
	Vector	m_vFlipSpot;	// 0x1188
	Vector	m_vFlipVelocity;	// 0x1194
	CSpriteTrail *	m_pEyeTrail1;	// 0x11a0
	CSpriteTrail *	m_pEyeTrail2;	// 0x11a4
	CAI_Sentence< CNPC_Human_Assassin > m_Sentences;	// 0x11a8
	// sizeof 4544 (0x11c0)
};

FORCEINLINE void CAI_AssassinMotor::ReCloakInline( float flTime, bool bDecloak )
{
	CBaseEntity *pOuter = GetOuter();

	if ( flTime > 0 && ( sk_human_assassin_force_cloak.GetBool() || skill.GetInt() > 2 ) )
	{
		EntityMessageBegin( pOuter, true );
			WRITE_BYTE( bDecloak );
			WRITE_FLOAT( flTime );
		MessageEnd();
	}
}

inline void CAI_AssassinMotor::MoveJumpStart( const Vector &velocity )
{
	m_vecJumpVelocity = velocity;
	m_flJumpSpeed = FastSqrt( velocity.LengthSqr() );

	// take the npc off the ground and throw them in the air
	SetSmoothedVelocity( velocity );
#ifdef _MSC_VER
	float flGravity = GetOuter()->GetJumpGravity();
	GetOuter()->SetGravity( flGravity );
	GetOuter()->SetGroundEntity( NULL );

	SetActivity( (Activity)ACT_ASSASSIN_FLIP_PISTOL_JUMP );

	const QAngle &angles = GetLocalAngles();
	float flYaw = UTIL_VecToYaw( m_vecJumpVelocity );
	flYaw = AngleDiff( flYaw, angles.y );
	SetPoseParameter( GetOuter()->LookupPoseMoveYaw(), flYaw );

	m_flJumpTime = ( GetAbsOrigin() - GetOuter()->GetNavigator()->GetPath()->CurWaypointPos() ).Length2D() * ( 1.0f / m_vecJumpVelocity.Length2D() );

	ReCloakInline( m_flJumpTime * sk_human_assassin_decloak_flip.GetFloat(), false );
#else
	GetOuter()->SetGravity( GetOuter()->GetJumpGravity() );
	GetOuter()->SetGroundEntity( NULL );

	SetActivity( (Activity)ACT_ASSASSIN_FLIP_PISTOL_JUMP );

	SetPoseParameter( GetOuter()->LookupPoseMoveYaw(), AngleDiff( UTIL_VecToYaw( m_vecJumpVelocity ), GetOuter()->GetLocalAngles().y ) );

	const Vector &vecLand = GetOuter()->GetNavigator()->GetPath()->CurWaypointPos();
	m_flJumpTime = ( GetAbsOrigin() - vecLand ).Length2D() / m_vecJumpVelocity.Length2D();

	ReCloakInline( sk_human_assassin_decloak_flip.GetFloat() * m_flJumpTime, false );
#endif

	GetOuter()->EmitSound( "NPC_Assassin.Jump" );
	DispatchParticleEffect( "npc_assassin_jump", PATTACH_ABSORIGIN, GetOuter() );
}

inline int CAI_AssassinMotor::MoveJumpExecute()
{
	if ( GetOuter()->GetActivity() == ACT_ASSASSIN_FLIP_PISTOL_JUMP && GetOuter()->IsActivityFinished() )
	{
		SetActivity( (Activity)ACT_ASSASSIN_FLIP_PISTOL_GLIDE );

		float flGlideTime = m_flJumpTime - GetOuter()->SequenceDuration( GetOuter()->GetModelPtr(), GetOuter()->SelectWeightedSequence( (Activity)ACT_ASSASSIN_FLIP_PISTOL_JUMP ) );
		float flGlideDuration = GetOuter()->SequenceDuration( GetOuter()->GetModelPtr(), GetOuter()->SelectWeightedSequence( (Activity)ACT_ASSASSIN_FLIP_PISTOL_GLIDE ) );
#ifdef _MSC_VER
		// Longer jumps spin more often: one glide loop per flip_hratio units, at least one.
		float flLoops = std::max( floorf( fabsf( flGlideTime * m_vecJumpVelocity.z ) / sk_human_assassin_flip_hratio.GetFloat() ), 1.0f );
#else
		float flLoops = floorf( fabsf( flGlideTime * m_vecJumpVelocity.z ) / sk_human_assassin_flip_hratio.GetFloat() );
		if ( flLoops <= 1.0f )
			flLoops = 1.0f;
#endif

		GetOuter()->SetPlaybackRate( clamp( flLoops * ( flGlideDuration / flGlideTime ), 0.0f, 1.0f ) );
	}

	// use all the time
	SetMoveInterval( 0 );

	return false;
}

inline AIMoveResult_t CAI_AssassinMotor::MoveJumpStop()
{
	SetSmoothedVelocity( Vector( 0, 0, 0 ) );
	GetOuter()->SetPlaybackRate( 1.0f );

	if ( GetOuter()->GetActivity() == ACT_ASSASSIN_FLIP_PISTOL_GLIDE )
	{
		GetOuter()->AddStepDiscontinuity( GetOuter()->GetGroundChangeTime(), GetAbsOrigin(), GetAbsAngles() );

		if ( SelectWeightedSequence( (Activity)ACT_ASSASSIN_FLIP_PISTOL_LAND ) == ACT_INVALID )
			return AIMR_CHANGE_TYPE;

		SetActivity( (Activity)ACT_ASSASSIN_FLIP_PISTOL_LAND );
		GetOuter()->EmitSound( "NPC_Assassin.Land" );
		DispatchParticleEffect( "npc_assassin_land", PATTACH_ABSORIGIN, GetOuter() );
	}

	if ( GetOuter()->GetActivity() != ACT_ASSASSIN_FLIP_PISTOL_LAND || GetOuter()->IsActivityFinished() )
		return AIMR_CHANGE_TYPE;

	SetMoveInterval( 0 );

	GetOuter()->SetGravity( 1.0f );

	return AIMR_OK;
}

void CAI_AssassinMotor::ReCloak( float flTime, bool bDecloak )
{
	ReCloakInline( flTime, bDecloak );
}

inline void CNPC_Human_Assassin::Spawn()
{
	Precache();

	BaseClass::Spawn();

	AddSolidFlags( FSOLID_NOT_STANDABLE );
	AddSpawnFlags( SF_NPC_NO_WEAPON_DROP );

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_MOVE_JUMP | bits_CAP_DUCK );
	CapabilitiesAdd( bits_CAP_USE | bits_CAP_DOORS_GROUP );
	CapabilitiesAdd( bits_CAP_SQUAD | bits_CAP_FRIENDLY_DMG_IMMUNE | bits_CAP_NO_HIT_SQUADMATES );
	CapabilitiesAdd( bits_CAP_USE_WEAPONS | bits_CAP_AIM_GUN | bits_CAP_MOVE_SHOOT | bits_CAP_USE_SHOT_REGULATOR | bits_CAP_INNATE_MELEE_ATTACK1 );
	CapabilitiesAdd( bits_CAP_ANIMATEDFACE | bits_CAP_TURN_HEAD );

	SetModel( "models/humans/hassassin.mdl" );
	SetSolid( SOLID_BBOX );
	SetHullType( HULL_HUMAN );
	SetHullSizeNormal();
	SetMoveType( MOVETYPE_STEP );

	m_iHealth = sk_human_assassin_health.GetFloat();
	SetMaxHealth( sk_human_assassin_health.GetFloat() );

	NPCInit();

	if ( sk_human_assassin_force_cloak.GetBool() || skill.GetInt() > 2 )
	{
		EntityMessageBegin( this, true );
			WRITE_BYTE( 0 );
			WRITE_FLOAT( 0.1f );
		MessageEnd();
	}

	GiveWeapon( AllocPooledString( "weapon_assassin_glock" ) );

	if ( GetActiveWeapon() )
	{
		// One weapon does all the shooting, so it holds the rounds of both pistols.
		GetActiveWeapon()->m_iClip1 = GetActiveWeapon()->m_iClip1 * 2;
		GetActiveWeapon()->m_fMaxRange1 = sk_human_assassin_pistol_range.GetFloat();

		m_pSecondWeapon = (CBaseCombatWeapon *)CBaseEntity::CreateNoSpawn( "weapon_glock", vec3_origin, vec3_angle, NULL );
		if ( m_pSecondWeapon )
		{
			m_pSecondWeapon->Spawn();
			m_pSecondWeapon->m_iWorldModelIndex = PrecacheModel( "models/weapons/w_glock_lh.mdl" );

			if ( !m_pSecondWeapon->VPhysicsGetObject() )
			{
				UTIL_Remove( m_pSecondWeapon );
			}
			else
			{
				m_pSecondWeapon->VPhysicsGetObject()->EnableCollisions( false );
				m_pSecondWeapon->SetCollisionGroup( COLLISION_GROUP_NONE );
				m_pSecondWeapon->SetSolid( SOLID_BBOX );
				m_pSecondWeapon->SetMoveType( MOVETYPE_NONE );
				m_pSecondWeapon->SetLocalOrigin( vec3_origin );
				m_pSecondWeapon->SetLocalAngles( vec3_angle );
				m_pSecondWeapon->SetOwnerEntity( this );
				m_pSecondWeapon->SetOwner( this );
				m_pSecondWeapon->RemoveSolidFlags( FSOLID_TRIGGER );
				m_pSecondWeapon->FollowEntity( this );
			}
		}
	}

	OnUpdateShotRegulator();

	DispatchParticleEffect( "npc_assassin_eyeglow", PATTACH_POINT_FOLLOW, this, LookupAttachment( "eye1" ) );
	DispatchParticleEffect( "npc_assassin_eyeglow", PATTACH_POINT_FOLLOW, this, LookupAttachment( "eye2" ) );

	m_pEyeTrail1 = CSpriteTrail::SpriteTrailCreate( g_pModelNameLaser, GetLocalOrigin(), false );
	if ( m_pEyeTrail1 )
	{
		m_pEyeTrail1->SetAttachment( this, LookupAttachment( "eye1" ) );
		m_pEyeTrail1->SetTransparency( kRenderTransAdd, 255, 0, 0, 200, kRenderFxNone );
		m_pEyeTrail1->SetStartWidth( 0.2f );
		m_pEyeTrail1->SetLifeTime( 0.15f );
	}

	m_pEyeTrail2 = CSpriteTrail::SpriteTrailCreate( g_pModelNameLaser, GetLocalOrigin(), false );
	if ( m_pEyeTrail2 )
	{
		m_pEyeTrail2->SetAttachment( this, LookupAttachment( "eye2" ) );
		m_pEyeTrail2->SetTransparency( kRenderTransAdd, 255, 0, 0, 200, kRenderFxNone );
		m_pEyeTrail2->SetStartWidth( 0.2f );
		m_pEyeTrail2->SetLifeTime( 0.15f );
	}

	m_MoveAndShootOverlay.SetAnimDelay( 0 );
}

inline void CNPC_Human_Assassin::Precache()
{
	PrecacheModel( "models/humans/hassassin.mdl" );
	PrecacheModel( "models/weapons/w_glock_lh.mdl" );

	PrecacheParticleSystem( "npc_assassin_eyeglow" );
	PrecacheParticleSystem( "npc_assassin_jump" );
	PrecacheParticleSystem( "npc_assassin_land" );

	PrecacheScriptSound( "NPC_Assassin.Die" );
	PrecacheScriptSound( "NPC_Assassin.Pain" );
	PrecacheScriptSound( "NPC_Assassin.FootstepLeft" );
	PrecacheScriptSound( "NPC_Assassin.FootstepRight" );
	PrecacheScriptSound( "NPC_Assassin.Land" );
	PrecacheScriptSound( "NPC_Assassin.Jump" );
	PrecacheScriptSound( "NPC_Assassin.SentenceParameters" );

	BaseClass::Precache();
}

inline Class_T CNPC_Human_Assassin::Classify()
{
	return CLASS_HUMAN_MILITARY;
}

inline void CNPC_Human_Assassin::Event_Killed( const CTakeDamageInfo &info )
{
	if ( m_pSecondWeapon )
		UTIL_Remove( m_pSecondWeapon );

	Vector vecOrigin = GetAbsOrigin() + Vector( 0, 0, 48 );
	CBaseEntity *pItem = CBaseEntity::CreateNoSpawn( ItemIDToClassname( 0 ), vecOrigin, GetAbsAngles(), NULL );	// 0 = item_ammo_glock
	if ( pItem )
	{
		pItem->AddSpawnFlags( SF_NORESPAWN );
		pItem->Spawn();

		Vector vecVelocity;
		GetVelocity( &vecVelocity, NULL );
		pItem->SetAbsVelocity( vecVelocity );
		pItem->SetMoveType( MOVETYPE_FLYGRAVITY, MOVECOLLIDE_FLY_BOUNCE );
	}

	EmitSound( "NPC_Assassin.SentenceParameters" );

	BaseClass::Event_Killed( info );
}

// Not reached by the pistols: weapons shoot through FireWeaponBullets() (te_bullet.cpp).
inline void CNPC_Human_Assassin::FireBullets( const FireBulletsInfo_t &info )
{
	FireBulletsInfo_t modinfo = info;

	modinfo.m_flDamage = sk_human_assassin_pistol_damage.GetFloat();
	modinfo.m_iPlayerDamage = modinfo.m_flDamage;

	float flSpread = sk_human_assassin_pistol_spread.GetFloat();
	modinfo.m_vecSpread = Vector( flSpread, flSpread, flSpread );

	CEffectData data;
	data.m_vStart = info.m_vecSrc;
	data.m_vOrigin = info.m_vecDirShooting * 2048 + info.m_vecSrc;
	data.m_fFlags = TRACER_FLAG_WHIZ;
	DispatchEffect( "TracerSound", data );

	BaseClass::FireBullets( modinfo );
}

inline float CNPC_Human_Assassin::GetIdealSpeed() const
{
	Activity activity = const_cast<CNPC_Human_Assassin *>( this )->GetActivity();
#ifdef _MSC_VER
	if ( activity == ACT_RUN || activity == ACT_RUN_AIM_PISTOL )
#else
	if ( activity == ACT_RUN_AIM_PISTOL || activity == ACT_RUN )
#endif
		// Runs at 75% of the speed built into the run animation.
		return BaseClass::GetIdealSpeed() * 0.75f;

	return BaseClass::GetIdealSpeed();
}

inline void CNPC_Human_Assassin::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( nEvent == AE_NPC_LEFTFOOT )
	{
		EmitSound( "NPC_Assassin.FootstepLeft", pEvent->eventtime );
	}
	else if ( nEvent == AE_NPC_RIGHTFOOT )
	{
		EmitSound( "NPC_Assassin.FootstepRight", pEvent->eventtime );
	}
	else if ( nEvent == AE_MELEE_ATTACK_HIGH || nEvent == AE_MELEE_ATTACK_LOW )
	{
		CBaseEntity *pHurt = CheckTraceHullAttack( sk_human_assassin_melee_range.GetFloat(), Vector( -20, -20, -20 ), Vector( 20, 20, 20 ), sk_human_assassin_melee_damage.GetFloat(), DMG_SLASH );
		if ( pHurt )
		{
			// CheckTraceHullAttack() already dealt this damage, so every hit counts twice (2 x 10 shipped).
			CTakeDamageInfo info( this, this, sk_human_assassin_melee_damage.GetFloat(), DMG_SLASH );
			CalculateMeleeDamageForce( &info, GetAbsVelocity(), pHurt->GetAbsOrigin() );
			pHurt->TakeDamage( info );

			if ( pHurt->IsPlayer() )
			{
				Vector vecForward;
				GetVectors( &vecForward, NULL, NULL );
				vecForward *= 400;						// pushes the player 400 units/s away

				pHurt->ViewPunch( UTIL_QAngleFromConVar( sk_human_assassin_melee_viewpunch ) );
				pHurt->VelocityPunch( vecForward + Vector( 0, 0, 32 ) );
			}
		}
	}
	// Picks the hand for the next shot's start point and muzzle flash; it doesn't fire.
	else if ( nEvent == AE_PISTOL_FIRE_RIGHT || nEvent == AE_PISTOL_FIRE_LEFT )
	{
		m_bFireRight = ( nEvent == AE_PISTOL_FIRE_RIGHT );
	}
	else if ( nEvent == EVENT_WEAPON_RELOAD )
	{
		if ( GetActiveWeapon() )
		{
			BaseClass::HandleAnimEvent( pEvent );
			GetActiveWeapon()->m_iClip1 = GetActiveWeapon()->GetMaxClip1() * 2;
		}
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
}

inline Vector CNPC_Human_Assassin::Weapon_ShootPosition()
{
	Vector vecShootPos;
	vecShootPos.Zero();
	GetAttachment( m_bFireRight ? "anim_attachment_RH" : "anim_attachment_LH", vecShootPos );
	return vecShootPos;
}

inline int CNPC_Human_Assassin::OnTakeDamage_Alive( const CTakeDamageInfo &info )
{
	float flDecloakTime = sk_human_assassin_decloak_damage.GetFloat();
	if ( flDecloakTime > 0 && ( sk_human_assassin_force_cloak.GetBool() || skill.GetInt() > 2 ) )
	{
		EntityMessageBegin( this, true );
			WRITE_BYTE( 1 );
			WRITE_FLOAT( flDecloakTime );
		MessageEnd();
	}

	return BaseClass::OnTakeDamage_Alive( info );
}

inline void CNPC_Human_Assassin::DoMuzzleFlash()
{
	CBaseCombatWeapon *pWeapon = GetActiveWeapon();
	if ( pWeapon && m_pSecondWeapon )
	{
		pWeapon->WeaponSound( SPECIAL1 );

		if ( m_bFireRight )
			pWeapon->DoMuzzleFlash();
		else
			m_pSecondWeapon->DoMuzzleFlash();
		return;
	}

	BaseClass::DoMuzzleFlash();
}

inline bool CNPC_Human_Assassin::CreateComponents()
{
	if ( !BaseClass::CreateComponents() )
		return false;

	m_Sentences.Init( this, "NPC_Assassin.SentenceParameters" );
	return true;
}

inline CAI_Motor * CNPC_Human_Assassin::CreateMotor()
{
	return new CAI_AssassinMotor( this );
}

inline void CNPC_Human_Assassin::GatherConditions()
{
	BaseClass::GatherConditions();
	CheckForceFlip();
}

// Hurt by an enemy who faces the assassin: look for a clear 256 unit jump, first back and to the side, then straight
// sideways. The one second cooldown starts even when no direction is free.
inline void CNPC_Human_Assassin::CheckForceFlip()
{
	ClearCondition( COND_ASSASSIN_FORCE_FLIP );

	if ( gpGlobals->curtime < m_flFlipTime )
		return;

	if ( !HasCondition( COND_ENEMY_FACING_ME ) )
		return;

	if ( !HasCondition( COND_LIGHT_DAMAGE ) && !HasCondition( COND_HEAVY_DAMAGE ) )
		return;

	if ( !( GetFlags() & FL_ONGROUND ) || GetNavType() == NAV_JUMP )
		return;

	m_flFlipTime = gpGlobals->curtime + 1.0f;

	Vector vecForward, vecRight;
	GetVectors( &vecForward, &vecRight, NULL );

	float flRand = RandomFloat( 0.0f, 1.0f );
	float flInv = 1.0f - flRand;
	Vector vecDirs[4];
	vecDirs[0] = RandomInt( 0, 1 ) == 0 ? vecRight : -vecRight;
	vecDirs[1] = -vecDirs[0];
	vecDirs[2] = -vecForward * flRand + vecDirs[0] * flInv;
	vecDirs[3] = -vecForward * flInv - vecDirs[0] * flRand;

	for ( int i = ARRAYSIZE( vecDirs ) - 1; i >= 0; i-- )
	{
		trace_t tr;
		UTIL_TraceHull( GetAbsOrigin(), GetAbsOrigin() + vecDirs[i] * 256.0f, GetHullMins(), GetHullMaxs(), MASK_SHOT, this, GetCollisionGroup(), &tr );
		if ( tr.fraction == 1.0f )
		{
			AIMoveTrace_t moveTrace;
			GetMoveProbe()->MoveLimit( NAV_JUMP, GetAbsOrigin(), tr.endpos, MASK_NPCSOLID, GetEnemy(), &moveTrace );
			if ( IsMoveBlocked( moveTrace ) )
				return;

			SetCondition( COND_ASSASSIN_FORCE_FLIP );
			m_vFlipSpot = moveTrace.vEndPosition;
			m_vFlipVelocity = moveTrace.vJumpVelocity;
			return;
		}
	}
}

inline void CNPC_Human_Assassin::PrescheduleThink()
{
	BaseClass::PrescheduleThink();
	m_Sentences.UpdateSentenceQueue();
}

// In combat, in this order: melee, flip away, take cover if a visible player faces the assassin, then the engine
// default, whose chase and find-a-shot schedules become a flank run (see TranslateSchedule()).
inline int CNPC_Human_Assassin::SelectSchedule()
{
	if ( !BehaviorSelectSchedule() )
	{
		if ( !HasCondition( COND_ENEMY_DEAD ) && m_NPCState == NPC_STATE_COMBAT && GetEnemy() )
		{
			if ( HasCondition( COND_CAN_MELEE_ATTACK1 ) )
				return SCHED_MELEE_ATTACK1;
			if ( HasCondition( COND_ASSASSIN_FORCE_FLIP ) )
				return SCHED_ASSASSIN_FORCE_FLIP;
			if ( GetEnemy()->IsPlayer() )
			{
				if ( HasCondition( COND_SEE_ENEMY ) )
				{
					if ( HasCondition( COND_ENEMY_FACING_ME ) )
						return SCHED_TAKE_COVER_FROM_ENEMY;
				}
			}
		}
	}

	return BaseClass::SelectSchedule();
}

inline int CNPC_Human_Assassin::TranslateSchedule( int scheduleType )
{
	if ( scheduleType == SCHED_CHASE_ENEMY || scheduleType == SCHED_ESTABLISH_LINE_OF_FIRE )
		return SCHED_ASSASSIN_FLANK_ENEMY;

	if ( scheduleType == SCHED_TAKE_COVER_FROM_ENEMY )
		return SCHED_ASSASSIN_TAKE_COVER_FROM_ENEMY;

	return BaseClass::TranslateSchedule( scheduleType );
}
inline void CNPC_Human_Assassin::Decloak( float flDecloakTime, bool bDecloak )
{
	if ( flDecloakTime > 0 && ( sk_human_assassin_force_cloak.GetBool() || skill.GetInt() > 2 ) )
	{
		EntityMessageBegin( this, true );
			WRITE_BYTE( bDecloak );
			WRITE_FLOAT( flDecloakTime );
		MessageEnd();
	}
}

inline bool CNPC_Human_Assassin::CanFlipAlongPath()
{
	if ( !HasCondition( COND_ENEMY_FACING_ME ) )
		return false;
	// 1 in 6 chance, and only when 240 units or more of path are left and the next 172 are clear.
	if ( RandomInt( 0, 5 ) != 5 )
		return false;
	if ( GetNavigator()->GetPathDistanceToGoal() < 240.0f )
		return false;
	Vector vecFlip;
	if ( !GetNavigator()->GetPointAlongPath( &vecFlip, 172.0f ) )
		return false;
	return GetMoveProbe()->MoveLimit( NAV_GROUND, GetAbsOrigin(), vecFlip, MASK_NPCSOLID, GetNavTargetEntity() );
}

inline void CNPC_Human_Assassin::StartTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_MELEE_ATTACK1:
		{
			BaseClass::StartTask( pTask );

			Decloak( sk_human_assassin_decloak_melee.GetFloat() * SequenceDuration(), false );
		}
		break;

	case TASK_FIND_COVER_FROM_ENEMY:
		{
			CBaseEntity *pEntity = GetEnemy() ? GetEnemy() : this;

			ClearHintNode();
			Vector coverPos = vec3_invalid;

			// Runs far: cover at least 1024 units from here, then at least 512, then a spot to the side.
			if ( !GetTacticalServices()->FindCoverPos( pEntity->GetAbsOrigin(), pEntity->EyePosition(), 1024, FLT_MAX, &coverPos ) )
			{
				if ( !GetTacticalServices()->FindCoverPos( pEntity->GetAbsOrigin(), pEntity->EyePosition(), 512, FLT_MAX, &coverPos ) )
				{
					if ( !GetTacticalServices()->FindLateralCover( pEntity->GetAbsOrigin(), 512, &coverPos ) )
					{
						TaskFail( FAIL_NO_COVER );
						return;
					}
				}
			}

			AI_NavGoal_t goal( coverPos, ACT_RUN, AIN_HULL_TOLERANCE, AIN_DEF_FLAGS );
			if ( !GetNavigator()->SetGoal( goal ) )
			{
				TaskFail( FAIL_NO_COVER );
				return;
			}

			if ( GetHintNode() )
			{
				GetNavigator()->SetArrivalActivity( GetCoverActivity( GetHintNode() ) );
				GetNavigator()->SetArrivalDirection( GetHintNode()->GetDirection() );
			}

			TaskComplete();
		}
		break;

	case TASK_RUN_PATH:
		{
			Forget( bits_MEMORY_INCOVER );
			Activity act = CanFlipAlongPath() ? (Activity)ACT_ASSASSIN_FLIP_PISTOL : ACT_RUN;
			GetNavigator()->SetMovementActivity( act );
			TaskComplete();
		}
		break;

	case TASK_HUMAN_ASSASSIN_FIND_FLIP:
		SetNavType( NAV_JUMP );
		GetMotor()->MoveJumpStart( m_vFlipVelocity );
		GetNavigator()->SetMovementActivity( (Activity)ACT_ASSASSIN_FLIP_PISTOL_JUMP );
		break;

	default:
		BaseClass::StartTask( pTask );
		break;
	}
}

inline void CNPC_Human_Assassin::RunTask( const Task_t *pTask )
{
	switch ( pTask->iTask )
	{
	case TASK_WAIT_FOR_MOVEMENT:
		if ( GetNavigator()->GetGoalType() == GOALTYPE_NONE )
		{
			TaskComplete();
			GetNavigator()->ClearGoal();
		}
		else if ( !GetNavigator()->IsGoalActive() )
		{
			SetIdealActivity( GetStoppedActivity() );
		}
		else
		{
			if ( IsSequenceFinished() )
			{
				Activity activity = CanFlipAlongPath() ? (Activity)ACT_ASSASSIN_FLIP_PISTOL : ACT_RUN;
				GetNavigator()->SetMovementActivity( activity );
			}

			ValidateNavGoal();
		}
		break;

	case TASK_HUMAN_ASSASSIN_FIND_FLIP:
		if ( GetFlags() & FL_ONGROUND )
		{
			if ( GetMotor()->MoveJumpStop() == AIMR_OK )
			{
				SetMoveType( MOVETYPE_STEP );
				TaskComplete();
			}
		}
		else
		{
			GetMotor()->MoveJumpExecute();
		}
		break;

	default:
		BaseClass::RunTask( pTask );
		break;
	}

	ShootDuringFlip();
}

// Keeps firing in mid-flip, with the same burst timing and range as on the ground.
inline void CNPC_Human_Assassin::ShootDuringFlip()
{
	if ( !IsFlipping() )
		return;

	if ( !GetEnemy() || !GetEnemy()->IsAlive() )
	{
		CBaseEntity *pEnemy = BestEnemy();
		if ( pEnemy )
		{
			SetEnemy( pEnemy );
			SetState( NPC_STATE_COMBAT );
		}
		else
		{
			ClearAttackConditions();
			return;
		}
	}

	if ( !GetShotRegulator()->IsInRestInterval() && GetShotRegulator()->ShouldShoot() )
	{
		Vector vecToEnemy = GetEnemy()->GetAbsOrigin() - GetAbsOrigin();
		vecToEnemy.z = 0.0f;
		VectorNormalize( vecToEnemy );

		float flDist = EnemyDistance( GetEnemy() );
		float flDot = DotProduct( vecToEnemy, BodyDirection2D() );

		if ( GetActiveWeapon()->WeaponRangeAttack1Condition( flDot, flDist ) == COND_CAN_RANGE_ATTACK1 )
		{
			OnRangeAttack1();
			RestartGesture( TranslateActivity( ACT_GESTURE_RANGE_ATTACK1 ) );
			Weapon_SetActivity( Weapon_TranslateActivity( ACT_RANGE_ATTACK1 ), 0 );
		}
	}
}

inline bool CNPC_Human_Assassin::IsInterruptable()
{
	return BaseClass::IsInterruptable() || IsFlipping();
}

inline void CNPC_Human_Assassin::BuildScheduleTestBits()
{
	BaseClass::BuildScheduleTestBits();

	if ( !IsCurSchedule( SCHED_ASSASSIN_FORCE_FLIP ) && HasCondition( COND_ASSASSIN_FORCE_FLIP ) )
	{
		SetCustomInterruptCondition( COND_ASSASSIN_FORCE_FLIP );
	}
}

inline void CNPC_Human_Assassin::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "NPC_Assassin.Die" );
}

inline void CNPC_Human_Assassin::AlertSound()
{
	if ( sk_human_assassin_use_voice.GetBool() )
	{
		m_Sentences.Speak( "ASSASSIN_ALERT_IDLE", SENTENCE_PRIORITY_NORMAL, SENTENCE_CRITERIA_NORMAL );
	}
}

inline void CNPC_Human_Assassin::IdleSound()
{
	switch ( m_NPCState )
	{
	case NPC_STATE_IDLE:
		if ( sk_human_assassin_use_voice.GetBool() )
		{
			m_Sentences.Speak( "ASSASSIN_IDLE", SENTENCE_PRIORITY_NORMAL, SENTENCE_CRITERIA_NORMAL );
		}
		break;

	case NPC_STATE_ALERT:
		AlertSound();
		break;

	case NPC_STATE_COMBAT:
		if ( sk_human_assassin_use_voice.GetBool() )
		{
			m_Sentences.Speak( "ASSASSIN_COMBAT", SENTENCE_PRIORITY_HIGH, SENTENCE_CRITERIA_NORMAL );
		}
		break;
	}
}

inline void CNPC_Human_Assassin::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "NPC_Assassin.Pain" );
}

inline void CNPC_Human_Assassin::FoundEnemySound()
{
	if ( sk_human_assassin_use_voice.GetBool() )
	{
		m_Sentences.Speak( "ASSASSIN_NEW_ENEMY", SENTENCE_PRIORITY_MEDIUM, SENTENCE_CRITERIA_NORMAL );
	}
}

inline bool CNPC_Human_Assassin::ShouldPlayIdleSound()
{
	if ( ( m_NPCState == NPC_STATE_IDLE || m_NPCState == NPC_STATE_ALERT || m_NPCState == NPC_STATE_COMBAT ) &&
		// 1% chance per AI think.
		random->RandomInt( 0, 99 ) == 0 && !HasSpawnFlags( SF_NPC_GAG ) )
	{
		return true;
	}

	return false;
}

inline bool CNPC_Human_Assassin::IsJumpLegal( const Vector &startPos, const Vector &apex, const Vector &endPos ) const
{
	const float MAX_JUMP_RISE = sk_human_assassin_jump_rise.GetFloat();
	const float MAX_JUMP_DISTANCE = sk_human_assassin_jump_distance.GetFloat();
	const float MAX_JUMP_DROP = sk_human_assassin_jump_drop.GetFloat();

	return BaseClass::IsJumpLegal( startPos, apex, endPos, MAX_JUMP_RISE, MAX_JUMP_DROP, MAX_JUMP_DISTANCE );
}

inline float CNPC_Human_Assassin::GetMaxJumpSpeed() const
{
	return BaseClass::GetMaxJumpSpeed();
}

inline float CNPC_Human_Assassin::GetJumpGravity() const
{
	// Double gravity makes the flips short and fast.
	return 2.0f;
}

inline void CNPC_Human_Assassin::OnRangeAttack1()
{
	float flDecloakTime = sk_human_assassin_decloak_shoot.GetFloat();
	if ( flDecloakTime > 0 && ( sk_human_assassin_force_cloak.GetBool() || skill.GetInt() > 2 ) )
	{
		EntityMessageBegin( this, true );
			WRITE_BYTE( 1 );
			WRITE_FLOAT( flDecloakTime );
		MessageEnd();
	}

	BaseClass::OnRangeAttack1();
}

inline void CNPC_Human_Assassin::OnUpdateShotRegulator()
{
	GetShotRegulator()->SetBurstInterval( sk_human_assassin_pistol_burstinterval.GetFloat(), sk_human_assassin_pistol_burstinterval.GetFloat() );
	GetShotRegulator()->SetBurstShotCountRange( sk_human_assassin_pistol_burstcount.GetFloat(), sk_human_assassin_pistol_burstcount.GetFloat() );
	GetShotRegulator()->SetRestInterval( sk_human_assassin_pistol_restinterval.GetFloat(), sk_human_assassin_pistol_restinterval.GetFloat() );
}

inline int CNPC_Human_Assassin::MeleeAttack1Conditions( float flDot, float flDist )
{
#ifdef _MSC_VER
	if ( !( flDist > sk_human_assassin_melee_range.GetFloat() ) && !( flDot < 0.7 ) )
		return COND_CAN_MELEE_ATTACK1;

	return COND_NONE;
#else
	if ( flDist > sk_human_assassin_melee_range.GetFloat() )
		return COND_NONE;

	if ( flDot < 0.7 )
		return COND_NONE;

	return COND_CAN_MELEE_ATTACK1;
#endif
}

inline bool CNPC_Human_Assassin::CreateBehaviors()
{
	AddBehavior( &m_AssaultBehavior );
	AddBehavior( &m_FragEvadeBehavior );
	AddBehavior( &m_StandoffBehavior );

	return BaseClass::CreateBehaviors();
}

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

BEGIN_DATADESC( CNPC_Human_Assassin )	// base CAI_BaseActor
	DEFINE_FIELD( m_bFireRight, FIELD_BOOLEAN ),	// +0x117c
	DEFINE_FIELD( m_flFlipTime, FIELD_FLOAT ),	// +0x1184
	DEFINE_FIELD( m_vFlipSpot, FIELD_VECTOR ),	// +0x1188
	DEFINE_FIELD( m_vFlipVelocity, FIELD_VECTOR ),	// +0x1194
	DEFINE_FIELD( m_pSecondWeapon, FIELD_EHANDLE ),	// +0x1180
	DEFINE_FIELD( m_pEyeTrail1, FIELD_CLASSPTR ),	// +0x11a0
	DEFINE_FIELD( m_pEyeTrail2, FIELD_CLASSPTR ),	// +0x11a4
	DEFINE_EMBEDDED( m_Sentences ),	// +0x11a8 td=CAI_SentenceBase
END_DATADESC()

AI_BEGIN_CUSTOM_NPC( npc_cnpc_human_assassin, CNPC_Human_Assassin )

	DECLARE_CONDITION( COND_ASSASSIN_FORCE_FLIP )

	DECLARE_ANIMEVENT( AE_MELEE_ATTACK_HIGH )
	DECLARE_ANIMEVENT( AE_MELEE_ATTACK_LOW )
	DECLARE_ANIMEVENT( AE_PISTOL_FIRE_RIGHT )
	DECLARE_ANIMEVENT( AE_PISTOL_FIRE_LEFT )

	DECLARE_TASK( TASK_HUMAN_ASSASSIN_FIND_FLIP )

	DECLARE_ACTIVITY( ACT_ASSASSIN_FLIP_PISTOL )
	DECLARE_ACTIVITY( ACT_ASSASSIN_FLIP_PISTOL_JUMP )
	DECLARE_ACTIVITY( ACT_ASSASSIN_FLIP_PISTOL_GLIDE )
	DECLARE_ACTIVITY( ACT_ASSASSIN_FLIP_PISTOL_LAND )

	DEFINE_SCHEDULE
	(
		SCHED_ASSASSIN_FORCE_FLIP,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE						SCHEDULE:SCHED_ASSASSIN_TAKE_COVER_FROM_ENEMY"
		"		TASK_HUMAN_ASSASSIN_FIND_FLIP				0	"
		"	Interrupts	"
		"		COND_TASK_FAILED"
	)


	DEFINE_SCHEDULE
	(
		SCHED_ASSASSIN_TAKE_COVER_FROM_ENEMY,

		"	Tasks"
		"		TASK_STOP_MOVING					0"
		"		TASK_FACE_ENEMY						0"
		"		TASK_WAIT							0.1"
		"		TASK_SET_FAIL_SCHEDULE				SCHEDULE:SCHED_ASSASSIN_FLANK_ENEMY"
		"		TASK_FIND_COVER_FROM_ENEMY			0"
		"		TASK_RUN_PATH						0"
		"		TASK_WAIT_FOR_MOVEMENT				0"
		"		TASK_REMEMBER						MEMORY:INCOVER"
		"		TASK_FACE_ENEMY						0	"
		"	Interrupts	COND_CAN_MELEE_ATTACK1	COND_NEW_ENEMY	COND_HEAR_DANGER"
	)


	DEFINE_SCHEDULE
	(
		SCHED_ASSASSIN_FLANK_ENEMY,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE					SCHEDULE:SCHED_ASSASSIN_RUN_RANDOM"
		"		TASK_SET_TOLERANCE_DISTANCE				48"
		"		TASK_SET_ROUTE_SEARCH_TIME				1"
		"		TASK_GET_FLANK_ARC_PATH_TO_ENEMY_LOS	30"
		"		TASK_RUN_PATH							0"
		"		TASK_WAIT_FOR_MOVEMENT					0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_HEAVY_DAMAGE"
		"		COND_CAN_MELEE_ATTACK1"
	)


	DEFINE_SCHEDULE
	(
		SCHED_ASSASSIN_RUN_RANDOM,

		"	Tasks"
		"		TASK_SET_FAIL_SCHEDULE					SCHEDULE:SCHED_RANGE_ATTACK1"
		"		TASK_SET_TOLERANCE_DISTANCE				48"
		"		TASK_SET_ROUTE_SEARCH_TIME				1"
		"		TASK_GET_PATH_TO_RANDOM_NODE			128"
		"		TASK_RUN_PATH							0"
		"		TASK_WAIT_FOR_MOVEMENT					0"
		"	Interrupts"
		"		COND_TASK_FAILED"
		"		COND_CAN_RANGE_ATTACK1"
	)

AI_END_CUSTOM_NPC()

IMPLEMENT_SERVERCLASS_ST( CNPC_Human_Assassin, DT_NPC_Human_Assassin )
END_SEND_TABLE()

LINK_ENTITY_TO_CLASS( npc_human_assassin, CNPC_Human_Assassin );	// sizeof 4544



