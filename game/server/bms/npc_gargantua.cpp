//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "eventqueue.h"
#include "dopplereffecthelper.h"
#include "particleemitterhelper.h"
#include "particle_parse.h"
#include "props.h"
#include "ai_baseactor.h"
#include "ai_behavior_actbusy.h"
#include "ai_behavior_assault.h"
#include "ai_behavior_chase.h"
#include "ai_behavior_taunt.h"
#include "physics_bone_follower.h"
#include "triggers.h"
#include "player_pickup.h"
#include "IEffects.h"
#include "npcevent.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// npc_gargantua. Flames at 150-450 units, smashes within 150, tramples everything in its way.
// 1337 health, but players, NPCs, bullets, blades and crushing do nothing to it. Only explosions and similar damage
// from map entities count, and even those stop at 1 health and fire OnWishToDie. The map must then kill it with the
// input GargantuaExplode. The flames are env_gargantua_flame (env_gargantua_flame.cpp).

ConVar sk_gargantua_melee_dmg( "sk_gargantua_melee_dmg", "0", 0 );
ConVar sk_gargantua_viewpunch_melee_left( "sk_gargantua_viewpunch_melee_left", "0", 0 );	// Used by the right arm
ConVar sk_gargantua_viewpunch_melee_right( "sk_gargantua_viewpunch_melee_right", "0", 0 );	// Used by the left arm
// The cvars below are not in skill.cfg. trig_push: units/s sideways and up, for trigger_gargantua_shake.
ConVar sk_gargantua_trig_push( "sk_gargantua_trig_push", "100", 0 );
ConVar sk_gargantua_trig_push_z( "sk_gargantua_trig_push_z", "30", 0 );
ConVar sk_gargantua_debug_allow_death( "sk_gargantua_debug_allow_death", "0", 0 );	// 1 = can be hurt and killed, 2 = any hit kills
ConVar sk_gargantua_flame_length( "sk_gargantua_flame_length", "450", 0 );
ConVar sk_gargantua_crush_distance( "sk_gargantua_crush_distance", "128", 0 );

static int ACT_ROAR;
// Animation events with options. PUSH_TRIGGER: seconds. AE_SCREEN_SHAKE: "amplitude frequency duration radius".
// FLAME_LEFT/RIGHT: seconds the flame stays on. REMOVE: blows the gargantua up.
static int AE_GARG_PUSH_TRIGGER;
static int AE_SCREEN_SHAKE;
static int AE_GARG_FLAME_LEFT;
static int AE_GARG_FLAME_RIGHT;
static int AE_GARG_SCREENSHAKE;
static int AE_GARG_REMOVE;
static int AE_MELEE_ATTACK_LEFT;
static int AE_MELEE_ATTACK_RIGHT;

#define GARG_AE_LEFT_FOOT	1
#define GARG_AE_RIGHT_FOOT	2

enum
{
	// ROAR is never picked. PATROL replaces standing around when alert.
	SCHED_GARGANTUA_ROAR = LAST_SHARED_SCHEDULE,
	SCHED_GARGANTUA_PATROL,
};

#ifdef BMS_WIN32_SERVER
// The Win32 flame helper follows CanFlinch and precedes Classify.
#define SetFlameLife ChangeFlameLife
#endif

class CNPC_Gargantua : public CAI_BaseActor
{
public:
	CNPC_Gargantua() :
		m_EyeParticle( "gargantua_eye" ),
		m_BreathSound( "npc_sounds_gargantua.Breath", 1.0f, 100.0f, 8016.0f )
	{
		m_bForceServerGibs = true;
	}

	DECLARE_CLASS( CNPC_Gargantua, CAI_BaseActor );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	virtual void Spawn();
	virtual void Precache();
	virtual Class_T Classify();
	virtual bool PassesDamageFilter( CTakeDamageInfo const& a0 );
	virtual void TraceAttack( CTakeDamageInfo const& a0, Vector const& a1, trace_t * a2, CDmgAccumulator* a3 );
	virtual void UpdateOnRemove();
	virtual bool CreateVPhysics();
	virtual float GetIdealSpeed() const;
	virtual void HandleAnimEvent( animevent_t* a0 );
	virtual int OnTakeDamage_Alive( CTakeDamageInfo const& a0 );
	virtual bool ShouldGib( CTakeDamageInfo const& a0 );
	virtual void RunAI();
	virtual void OnScheduleChange();
	virtual int SelectSchedule();
	virtual int SelectFailSchedule( int a0, int a1, int a2 );
	virtual int TranslateSchedule( int a0 );
	virtual void BuildScheduleTestBits();
	virtual bool CanFlinch();
	virtual void DeathSound( CTakeDamageInfo const& a0 );
	virtual void AlertSound();
	virtual void IdleSound();
	virtual void PainSound( CTakeDamageInfo const& a0 );
	virtual bool ShouldPlayIdleSound();
	virtual float MaxYawSpeed();
	virtual float StepHeight() const;
	virtual Vector FacingPosition();
	virtual int RangeAttack1Conditions( float a0, float a1 );
	virtual int MeleeAttack1Conditions( float a0, float a1 );
	virtual float InnateRange1MinRange();
	virtual float InnateRange1MaxRange();
	virtual bool ShouldProbeCollideAgainstEntity( CBaseEntity* a0 );
	virtual bool CreateBehaviors();
	CBaseEntity *CreateFlameEntity( const char *pszAttachment );
#ifdef _MSC_VER
	void SetFlameLife( CBaseEntity *pFlame, float flLife );
#endif
	void MeleeAttack( bool bRight );
	void InputChasePlayer( inputdata_t &inputdata );
	void InputEndChase( inputdata_t &inputdata );
	void InputFindTriggers( inputdata_t &inputdata );
	void InputGargantuaExplode( inputdata_t &inputdata );
	void InputAssault( inputdata_t &inputdata );

	DEFINE_CUSTOM_AI;

private:
	EHANDLE	m_hFlameLeft;	// 0x1064
	EHANDLE	m_hFlameRight;	// 0x1068
	EHANDLE	m_hTriggerPush;	// 0x106c
	CAI_ChaseBehavior	m_ChaseBehavior;	// 0x1070
	CAI_TauntBehavior	m_TauntBehavior;	// 0x1084
	CAI_ActBusyBehavior	m_ActBusyBehavior;	// 0x1098
	CAI_AssaultBehavior	m_AssaultBehavior;	// 0x1110
	CBoneFollowerManager	m_BoneFollowerManager;	// 0x1144
	CParticleEmitterHelper	m_EyeParticle;	// 0x115c
	CDopplerEffectHelper	m_BreathSound;	// 0x1164
	COutputEvent	m_OnWishToDie;	// 0x1178
	// sizeof 4496 (0x1190)
};

class CTriggerGargantuaShake : public CBaseTrigger
{
public:
	DECLARE_CLASS( CTriggerGargantuaShake, CBaseTrigger );
	DECLARE_DATADESC();

	virtual void Spawn();
	void SanityCheckThink();
	void InputGargantua( inputdata_t &inputdata );
	void InputPush( inputdata_t &inputdata );

private:
#if defined( LINUX ) && !defined( PLATFORM_64BITS )
	char	m_pad_lead[1172 - sizeof( CBaseTrigger )];
#endif
	EHANDLE	m_hGargantua;	// 0x494
	float	m_flPushTime;	// 0x498 (unsaved)
	// sizeof 1180 (0x49c)
};

void CNPC_Gargantua::Spawn()
{
	Precache();

	SetModel( "models/xenians/garg.mdl" );

	SetMoveType( MOVETYPE_STEP );
	SetNavType( NAV_GROUND );
	SetSolid( SOLID_VPHYSICS );
	AddSolidFlags( FSOLID_NOT_STANDABLE | FSOLID_FORCE_WORLD_ALIGNED );

	SetHullType( (Hull_t)11 );
	SetHullSizeNormal();

	CapabilitiesClear();
	CapabilitiesAdd( bits_CAP_MOVE_GROUND | bits_CAP_TURN_HEAD | bits_CAP_ANIMATEDFACE | bits_CAP_AIM_GUN );
	CapabilitiesAdd( bits_CAP_MOVE_SHOOT | bits_CAP_INNATE_RANGE_ATTACK1 | bits_CAP_INNATE_MELEE_ATTACK1 );

	CollisionProp()->SetSurroundingBoundsType( USE_HITBOXES );

	SetBloodColor( BLOOD_COLOR_YELLOW );
	// Fixed, there is no health cvar
	m_iHealth = 1337;
	m_iMaxHealth = 1337;
	m_flFieldOfView = -0.4f;

	NPCInit();

	m_BreathSound.AttachTo( this, "eyes" );
	m_BreathSound.TurnOn();
	m_EyeParticle.AttachTo( this, "eyes" );
	m_EyeParticle.TurnOn();

	m_HackedGunPos = Vector( 0, 0, 48 );

	if ( !m_hTriggerPush )
	{
		// After 1 s it links itself to the first trigger_gargantua_shake of the map. Others are ignored.
		g_EventQueue.AddEvent( this, "findtriggers", 1.0f, this, this );
	}
}

void CNPC_Gargantua::Precache()
{
	UTIL_PrecacheOther( "env_gargantua_flame" );
	PropBreakablePrecacheAll( MAKE_STRING( "models/xenians/garg.mdl" ) );

	PrecacheScriptSound( "npc_sounds_gargantua.AnnounceAttack" );
	PrecacheScriptSound( "npc_sounds_gargantua.Footstep" );
	PrecacheScriptSound( "npc_sounds_gargantua.Idle" );
	PrecacheScriptSound( "npc_sounds_gargantua.Alert" );
	PrecacheScriptSound( "npc_sounds_gargantua.Pain" );
	PrecacheScriptSound( "npc_sounds_gargantua.Die" );

	m_EyeParticle.Precache();
	m_BreathSound.Precache();

	BaseClass::Precache();
}

Class_T CNPC_Gargantua::Classify()
{
	return CLASS_ALIEN_MILITARY;
}

bool CNPC_Gargantua::PassesDamageFilter( CTakeDamageInfo const& a0 )
{
	return BaseClass::PassesDamageFilter( a0 );
}

void CNPC_Gargantua::TraceAttack( const CTakeDamageInfo &inputInfo, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator )
{
	CTakeDamageInfo info = inputInfo;

	if ( ( info.GetDamageType() & DMG_BULLET ) || ( info.GetDamageType() & DMG_BUCKSHOT ) )
	{
		info.SetDamage( 0 );
		g_pEffects->Ricochet( ptr->endpos, ptr->plane.normal );

#ifdef _MSC_VER
		Vector vecReflect;
		VectorMA( vecDir, -2.0f * DotProduct( ptr->plane.normal, vecDir ), ptr->plane.normal, vecReflect );
		vecReflect += RandomVector( -0.2f, 0.2f );

		trace_t tr;
		UTIL_TraceLine( ptr->endpos, vecReflect * 8192 + ptr->endpos, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );
#else
		Vector vecReflect = vecDir + ptr->plane.normal * ( -2.0f * DotProduct( vecDir, ptr->plane.normal ) );
		vecReflect += RandomVector( -0.2f, 0.2f );

		trace_t tr;
		UTIL_TraceLine( ptr->endpos, ptr->endpos + vecReflect * 8192, MASK_SHOT, this, COLLISION_GROUP_NONE, &tr );
#endif
		UTIL_Tracer( tr.startpos, tr.endpos, 0, TRACER_DONT_USE_ATTACHMENT, 3000.0f, true );
	}
	else if ( info.GetDamageType() & DMG_CLUB )
	{
		info.SetDamage( 0 );
		g_pEffects->Ricochet( ptr->endpos, ptr->plane.normal );
	}

	BaseClass::TraceAttack( info, vecDir, ptr, NULL );
}

void CNPC_Gargantua::UpdateOnRemove()
{
	m_BoneFollowerManager.DestroyBoneFollowers();

	BaseClass::UpdateOnRemove();
}

bool CNPC_Gargantua::CreateVPhysics()
{
	if ( !m_BoneFollowerManager.GetNumBoneFollowers() )
	{
		const char *pszBoneNames[128];
		for ( int i = 0; i < GetModelPtr()->numbones(); i++ )
		{
			pszBoneNames[i] = GetModelPtr()->pBone( i )->pszName();
		}

		m_BoneFollowerManager.InitBoneFollowers( this, GetModelPtr()->numbones(), pszBoneNames );
	}

	return true;
}

float CNPC_Gargantua::GetIdealSpeed() const
{
	return BaseClass::GetIdealSpeed() * 0.925f;
}

void CNPC_Gargantua::HandleAnimEvent( animevent_t *pEvent )
{
	int nEvent = pEvent->Event();

	if ( nEvent == AE_GARG_PUSH_TRIGGER )
#ifdef _MSC_VER
	{
		if ( m_hTriggerPush )
		{
			if ( pEvent->options && pEvent->options[0] )
			{
				variant_t value;
				value.SetFloat( atof( pEvent->options ) );
				m_hTriggerPush->AcceptInput( "Push", this, this, value, 0 );
			}
		}
		return;
	}
	if ( nEvent == AE_SCREEN_SHAKE )
	{
		char token[256];
		const char *p = pEvent->options;

		float flAmplitude = 0.0f;
		float flFrequency = 0.0f;
		float flDuration = 0.0f;
		float flRadius = 0.0f;

		p = nexttoken( token, p, ' ' );
		if ( token[0] )
			flAmplitude = atof( token );

		p = nexttoken( token, p, ' ' );
		if ( token[0] )
			flFrequency = atof( token );

		p = nexttoken( token, p, ' ' );
		if ( token[0] )
			flDuration = atof( token );

		p = nexttoken( token, p, ' ' );
		if ( token[0] )
			flRadius = atof( token );

		UTIL_ScreenShake( GetAbsOrigin(), flAmplitude, flFrequency, flDuration, flRadius, SHAKE_START );
		return;
	}
	if ( nEvent == AE_GARG_FLAME_LEFT )
	{
		if ( !m_hFlameLeft )
			m_hFlameLeft = CreateFlameEntity( "fireL" );

		SetFlameLife( m_hFlameLeft.Get(), atof( pEvent->options ) );
		return;
	}
	if ( nEvent == AE_GARG_FLAME_RIGHT )
	{
		if ( !m_hFlameRight )
			m_hFlameRight = CreateFlameEntity( "fireR" );

		SetFlameLife( m_hFlameRight, atof( pEvent->options ) );
		return;
	}
	if ( nEvent == AE_MELEE_ATTACK_LEFT )
	{
		m_flNextAttack = gpGlobals->curtime + 0.5f;
		MeleeAttack( false );
		return;
	}
	if ( nEvent == AE_MELEE_ATTACK_RIGHT )
	{
		m_flNextAttack = gpGlobals->curtime + 0.5f;
		MeleeAttack( true );
		return;
	}
	if ( nEvent == GARG_AE_LEFT_FOOT )
	{
		EmitSound( "npc_sounds_gargantua.Footstep", pEvent->eventtime );

		if ( m_NPCState == NPC_STATE_COMBAT )
			UTIL_ScreenShake( GetAbsOrigin(), 3.5f, 4.0f, 1.0f, 2000.0f, SHAKE_START );
		return;
	}
	if ( nEvent == GARG_AE_RIGHT_FOOT )
	{
		EmitSound( "npc_sounds_gargantua.Footstep", pEvent->eventtime );

		if ( m_NPCState == NPC_STATE_COMBAT )
			UTIL_ScreenShake( GetAbsOrigin(), 3.5f, 4.0f, 1.0f, 2000.0f, SHAKE_START );
		return;
	}
	if ( nEvent == AE_GARG_SCREENSHAKE )
	{
		UTIL_ScreenShake( WorldSpaceCenter(), 4.0f, 4.0f, 1.0f, 5000.0f, SHAKE_START );
		return;
	}
	if ( nEvent == AE_GARG_REMOVE )
	{
		CTakeDamageInfo info( this, this, Vector( 0, 0, 100 ), GetAbsOrigin(), GetHealth() + 1337, DMG_BLAST | DMG_ALWAYSGIB );

		Event_Killed( info );

		if ( !Event_Gibbed( info ) )
		{
			Event_Dying();
		}
		return;
	}

	BaseClass::HandleAnimEvent( pEvent );
#else
	{
		if ( m_hTriggerPush )
		{
			if ( pEvent->options && pEvent->options[0] )
			{
				variant_t value;
				value.SetFloat( atof( pEvent->options ) );
				m_hTriggerPush->AcceptInput( "Push", this, this, value, 0 );
			}
		}
	}
	else if ( nEvent == AE_SCREEN_SHAKE )
	{
		char token[256];
		const char *p = pEvent->options;

		p = nexttoken( token, p, ' ' );
		float flAmplitude = 0.0f;
		if ( token[0] )
			flAmplitude = atof( token );

		p = nexttoken( token, p, ' ' );
		float flFrequency = 0.0f;
		if ( token[0] )
			flFrequency = atof( token );

		p = nexttoken( token, p, ' ' );
		float flDuration = 0.0f;
		if ( token[0] )
			flDuration = atof( token );

		p = nexttoken( token, p, ' ' );
		float flRadius = 0.0f;
		if ( token[0] )
			flRadius = atof( token );

		UTIL_ScreenShake( GetAbsOrigin(), flAmplitude, flFrequency, flDuration, flRadius, SHAKE_START );
	}
	else if ( nEvent == AE_GARG_FLAME_LEFT )
	{
		if ( !m_hFlameLeft )
			m_hFlameLeft = CreateFlameEntity( "fireL" );

		variant_t value;
		value.SetFloat( atof( pEvent->options ) );
		if ( m_hFlameLeft )
			m_hFlameLeft->AcceptInput( "SetLife", this, this, value, 0 );
	}
	else if ( nEvent == AE_GARG_FLAME_RIGHT )
	{
		if ( !m_hFlameRight )
			m_hFlameRight = CreateFlameEntity( "fireR" );

		variant_t value;
		value.SetFloat( atof( pEvent->options ) );
		if ( m_hFlameRight )
			m_hFlameRight->AcceptInput( "SetLife", this, this, value, 0 );
	}
	else if ( nEvent == AE_MELEE_ATTACK_LEFT )
	{
		m_flNextAttack = gpGlobals->curtime + 0.5f;
		MeleeAttack( false );
	}
	else if ( nEvent == AE_MELEE_ATTACK_RIGHT )
	{
		m_flNextAttack = gpGlobals->curtime + 0.5f;
		MeleeAttack( true );
	}
	else if ( nEvent == GARG_AE_LEFT_FOOT )
	{
		EmitSound( "npc_sounds_gargantua.Footstep", pEvent->eventtime );

		if ( m_NPCState == NPC_STATE_COMBAT )
			UTIL_ScreenShake( GetAbsOrigin(), 3.5f, 4.0f, 1.0f, 2000.0f, SHAKE_START );
	}
	else if ( nEvent == GARG_AE_RIGHT_FOOT )
	{
		EmitSound( "npc_sounds_gargantua.Footstep", pEvent->eventtime );

		if ( m_NPCState == NPC_STATE_COMBAT )
			UTIL_ScreenShake( GetAbsOrigin(), 3.5f, 4.0f, 1.0f, 2000.0f, SHAKE_START );
	}
	else if ( nEvent == AE_GARG_SCREENSHAKE )
	{
		UTIL_ScreenShake( WorldSpaceCenter(), 4.0f, 4.0f, 1.0f, 5000.0f, SHAKE_START );
	}
	else if ( nEvent == AE_GARG_REMOVE )
	{
		CTakeDamageInfo info( this, this, Vector( 0, 0, 100 ), GetAbsOrigin(), GetHealth() + 1337, DMG_BLAST | DMG_ALWAYSGIB );

		Event_Killed( info );

		if ( !Event_Gibbed( info ) )
		{
			Event_Dying();
		}
	}
	else
	{
		BaseClass::HandleAnimEvent( pEvent );
	}
#endif
}

#ifdef _MSC_VER
void CNPC_Gargantua::SetFlameLife( CBaseEntity *pFlame, float flLife )
{
	if ( pFlame )
	{
		variant_t value;
		value.SetFloat( flLife );
		pFlame->AcceptInput( "SetLife", this, this, value, 0 );
	}
}
#endif

#ifdef BMS_WIN32_SERVER
#undef SetFlameLife
#endif

void CNPC_Gargantua::MeleeAttack( bool bRight )
{
	Vector vecOrigin;
	if ( GetAttachment( bRight ? "fireR" : "fireL", vecOrigin ) )
	{
		Vector vecForward, vecRight, vecUp;
		AngleVectors( GetLocalAngles(), &vecForward, &vecRight, &vecUp );

#ifdef BMS_WIN32_SERVER
		// A player who is hit is thrown 600 units/s forward, 200 up and 250 across
		vecRight *= bRight ? -250 : 250;
		vecForward *= 600.0f;
		vecUp *= 200.0f;

		static Vector vMins( GetHullMins().x, GetHullMins().y, GetHullMins().x );
		static Vector vMaxs( GetHullMaxs().x, GetHullMaxs().y, GetHullMaxs().x );
#else
		vecRight *= bRight ? -250.0f : 250.0f;
		vecForward *= 600.0f;
		vecUp *= 200.0f;

		static Vector vMins( NAI_Hull::Mins( GetHullType() ).x, NAI_Hull::Mins( GetHullType() ).y, NAI_Hull::Mins( GetHullType() ).x );
		static Vector vMaxs( NAI_Hull::Maxs( GetHullType() ).x, NAI_Hull::Maxs( GetHullType() ).y, NAI_Hull::Maxs( GetHullType() ).x );
#endif

		CBaseEntity *pHurt = CheckTraceHullAttack( 150, vMins, vMaxs, sk_gargantua_melee_dmg.GetFloat(), DMG_CLUB );
		if ( pHurt && pHurt->m_takedamage == DAMAGE_YES )
		{
			if ( UTIL_ShouldShowBlood( pHurt->BloodColor() ) )
				SpawnBlood( vecOrigin, g_vecAttackDir, pHurt->BloodColor(), sk_gargantua_melee_dmg.GetFloat() );

			CBasePlayer *pPlayer = ToBasePlayer( pHurt );
			if ( pPlayer )
			{
				IGameEvent *event = gameeventmanager->CreateEvent( "npc_garg_damaged_player" );
				if ( event )
				{
					event->SetInt( "entindex", entindex() );
					event->SetInt( "victim", pHurt->entindex() );
					gameeventmanager->FireEvent( event );
				}

				pPlayer->ViewPunch( UTIL_QAngleFromConVar( bRight ? sk_gargantua_viewpunch_melee_left : sk_gargantua_viewpunch_melee_right ) );
				pPlayer->VelocityPunch( vecForward + vecRight + vecUp );
				UTIL_ScreenShake( pPlayer->GetAbsOrigin(), 100.0f, 1.5f, 1.0f, 2.0f, SHAKE_START );
			}
			else if ( pHurt->GetMoveType() == MOVETYPE_VPHYSICS && pHurt->VPhysicsGetObject() && pHurt->VPhysicsGetObject()->IsMoveable() )
			{
				if ( pHurt->VPhysicsGetObject() && ( pHurt->VPhysicsGetObject()->GetGameFlags() & FVPHYSICS_PLAYER_HELD ) )
				{
					CBreakableProp *pProp = dynamic_cast<CBreakableProp *>( pHurt );
					if ( pProp )
					{
#ifdef BMS_WIN32_SERVER
						pProp->Break( this, CTakeDamageInfo( this, this, sk_gargantua_melee_dmg.GetFloat(), DMG_CLUB ) );
#else
						CTakeDamageInfo info( this, this, sk_gargantua_melee_dmg.GetFloat(), DMG_CLUB );
						pProp->Break( this, info );
#endif
					}
					else
					{
						Pickup_ForcePlayerToDropThisObject( pHurt );
					}
				}
			}
		}
	}
}

int CNPC_Gargantua::OnTakeDamage_Alive( const CTakeDamageInfo &inputInfo )
{
	CTakeDamageInfo info = inputInfo;

	if ( sk_gargantua_debug_allow_death.GetInt() == 2 )
		info.SetDamage( m_iHealth + 1 );

	if ( !sk_gargantua_debug_allow_death.GetBool() )
	{
		// The player's rockets and grenades count as player damage, so they do nothing either
		if ( ( info.GetDamageType() & ( DMG_CRUSH | DMG_BULLET | DMG_SLASH | DMG_CLUB ) ) || info.GetAttacker()->IsNPC() || info.GetAttacker()->IsPlayer() )
			info.SetDamage( 0 );
	}

	if ( ( info.GetDamageType() & DMG_BLAST ) )
	// Any blast makes it flinch, also one that does no damage, once per 2.5 to 4.5 s
	if ( CanFlinch() )
	{
		Activity flinchActivity = GetFlinchActivity( false, true );
		if ( HaveSequenceForActivity( flinchActivity ) )
		{
			PainSound( inputInfo );
			RestartGesture( flinchActivity );
			m_flNextFlinchTime = gpGlobals->curtime + RandomFloat( 2.5, 4.5 );
		}
	}

	if ( !sk_gargantua_debug_allow_death.GetBool() )
	if ( info.GetDamage() != 0 )
	if ( m_iHealth - info.GetDamage() <= 0 )
	{
		// Fires again for every further hit that would kill it
		m_OnWishToDie.FireOutput( info.GetAttacker(), this );
		m_iHealth = 1;
		info.SetDamage( 0 );
	}

	return BaseClass::OnTakeDamage_Alive( info );
}

bool CNPC_Gargantua::ShouldGib( CTakeDamageInfo const& a0 )
{
	return true;
}

void CNPC_Gargantua::RunAI()
{
	m_BoneFollowerManager.UpdateBoneFollowers( this );
	BaseClass::RunAI();
}

void CNPC_Gargantua::OnScheduleChange()
{
	if ( CBaseEntity *pFlame = m_hFlameLeft.Get() )
	{
		variant_t value;
		value.SetFloat( 0.05f );
		pFlame->AcceptInput( "SetLife", this, this, value, 0 );
	}

	if ( CBaseEntity *pFlame = m_hFlameRight.Get() )
	{
		variant_t value;
		value.SetFloat( 0.05f );
		pFlame->AcceptInput( "SetLife", this, this, value, 0 );
	}

	BaseClass::OnScheduleChange();
}

int CNPC_Gargantua::SelectSchedule()
{
	if ( BehaviorSelectSchedule() )
		return BaseClass::SelectSchedule();

	return BaseClass::SelectSchedule();
}

int CNPC_Gargantua::SelectFailSchedule( int a0, int a1, int a2 )
{
	if ( a2 == FAIL_NO_ROUTE )
		return SCHED_ESTABLISH_LINE_OF_FIRE;

	if ( a0 == SCHED_CHASE_ENEMY )
		return SCHED_ESTABLISH_LINE_OF_FIRE;

	if ( a0 == SCHED_ESTABLISH_LINE_OF_FIRE )
	{
		CBaseEntity *pEnemy = GetEnemy();
		if ( pEnemy )
		{
			RememberUnreachable( pEnemy );
		}

		if ( BehaviorSelectSchedule() )
			return BaseClass::SelectSchedule();
	}

	return BaseClass::SelectFailSchedule( a0, a1, a2 );
}

int CNPC_Gargantua::TranslateSchedule( int a0 )
{
	// Wander 72 to 432 units instead
	if ( a0 == SCHED_ALERT_STAND || a0 == SCHED_ALERT_FACE )
		return SCHED_GARGANTUA_PATROL;

	return BaseClass::TranslateSchedule( a0 );
}

void CNPC_Gargantua::BuildScheduleTestBits()
{
	if ( IsCurSchedule( SCHED_GARGANTUA_PATROL ) && GetEnemy() && IsUnreachable( GetEnemy() ) )
	{
		SetCustomInterruptCondition( COND_SEE_ENEMY );
	}

	BaseClass::BuildScheduleTestBits();
}

bool CNPC_Gargantua::CanFlinch()
{
	return gpGlobals->curtime > m_flNextFlinchTime;
}

void CNPC_Gargantua::DeathSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_gargantua.Die" );
}

void CNPC_Gargantua::AlertSound()
{
	BaseClass::AlertSound();
}

void CNPC_Gargantua::IdleSound()
{
	EmitSound( "npc_sounds_gargantua.Idle" );
}

void CNPC_Gargantua::PainSound( CTakeDamageInfo const& a0 )
{
	EmitSound( "npc_sounds_gargantua.Pain" );
}

bool CNPC_Gargantua::ShouldPlayIdleSound()
{
#ifdef _MSC_VER
	if ( !HasSpawnFlags( SF_NPC_GAG ) && RandomInt( 0, 99 ) == 0 )
		return true;

	return false;
#else
	if ( HasSpawnFlags( SF_NPC_GAG ) )
		return false;

	return RandomInt( 0, 99 ) == 0;
#endif
}

float CNPC_Gargantua::MaxYawSpeed()
{
	return 15.0f;
}

float CNPC_Gargantua::StepHeight() const
{
	// Walks up steps of 50 units, NPCs normally manage 18
	return 50.0f;
}

Vector CNPC_Gargantua::FacingPosition()
{
	return WorldSpaceCenter();
}

int CNPC_Gargantua::RangeAttack1Conditions( float a0, float a1 )
{
	if ( a1 < InnateRange1MinRange() )
		return COND_TOO_CLOSE_TO_ATTACK;

	if ( a1 > InnateRange1MaxRange() )
		return COND_TOO_FAR_TO_ATTACK;

	if ( a0 < 0.5 )
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_RANGE_ATTACK1;
}

int CNPC_Gargantua::MeleeAttack1Conditions( float a0, float a1 )
{
	if ( a1 > 150.0f )
		return COND_TOO_FAR_TO_ATTACK;

	if ( a0 < 0.5f )
		return COND_NOT_FACING_ATTACK;

	return COND_CAN_MELEE_ATTACK1;
}

float CNPC_Gargantua::InnateRange1MinRange()
{
	return 150.0f;
}

float CNPC_Gargantua::InnateRange1MaxRange()
{
	return sk_gargantua_flame_length.GetFloat();
}

// NPCs and physics objects never block its path. While it checks a path, whatever it finds within 128 units takes
// its own full health as damage: friends die as well, players are left alone.
bool CNPC_Gargantua::ShouldProbeCollideAgainstEntity( CBaseEntity *pEntity )
{
	if ( pEntity->GetMoveType() == MOVETYPE_VPHYSICS || pEntity->IsNPC() )
	{
		if ( !pEntity->IsPlayer() && pEntity->m_takedamage == DAMAGE_YES )
		{
			float flCrushDistance = sk_gargantua_crush_distance.GetFloat();
			if ( ( pEntity->GetAbsOrigin() - GetAbsOrigin() ).LengthSqr() <= flCrushDistance * flCrushDistance )
			{
				Vector vecDir = pEntity->GetAbsOrigin() - GetAbsOrigin();
				vecDir.NormalizeInPlace();

				Vector vecForward, vecRight, vecUp;
				AngleVectors( GetAbsAngles(), &vecForward, &vecRight, &vecUp );

				float flDot = DotProduct( vecDir, vecRight );
				if ( fabs( flDot ) <= 0.15f )
				{
					if ( RandomInt( 0, 1 ) )
						vecDir = vecRight * -1.0f;
					else
						vecDir = vecRight;
				}
				else if ( flDot < 0 )
				{
					vecDir = vecRight;
				}
				else if ( flDot >= 0 )
				{
					vecDir = -vecRight;
				}

				CTakeDamageInfo info( this, this, vecDir, pEntity->GetAbsOrigin(), pEntity->GetHealth(), DMG_CRUSH | DMG_ALWAYSGIB );
				CalculateExplosiveDamageForce( &info, vecDir, pEntity->GetAbsOrigin() );
				pEntity->TakeDamage( info );
			}
			return false;
		}
	}

	return BaseClass::ShouldProbeCollideAgainstEntity( pEntity );
}

CBaseEntity *CNPC_Gargantua::CreateFlameEntity( const char *pszAttachment )
{
	int iAttachment = LookupAttachment( pszAttachment );

	Vector vecOrigin;
	QAngle angAngles;
	GetAttachment( iAttachment, vecOrigin, angAngles );

	CBaseEntity *pFlame = CBaseEntity::CreateNoSpawn( "env_gargantua_flame", vecOrigin, angAngles, this );
	if ( pFlame )
	{
		pFlame->SetParent( this, iAttachment );
		pFlame->Spawn();
		pFlame->SetLocalOrigin( vec3_origin );
		pFlame->SetLocalAngles( vec3_angle );

		for ( int i = 0; i < m_BoneFollowerManager.GetNumBoneFollowers(); i++ )
		{
			PhysDisableEntityCollisions( m_BoneFollowerManager.GetBoneFollower( i )->hFollower, pFlame );
		}
	}

	return pFlame;
}

bool CNPC_Gargantua::CreateBehaviors()
{
	AddBehavior( &m_ChaseBehavior );
	AddBehavior( &m_TauntBehavior );
	AddBehavior( &m_ActBusyBehavior );
	AddBehavior( &m_AssaultBehavior );

	return BaseClass::CreateBehaviors();
}

void CNPC_Gargantua::InputChasePlayer( inputdata_t &inputdata )
{
	SetTarget( AI_GetSinglePlayer() );
	m_ChaseBehavior.SetActive( true );
}

void CNPC_Gargantua::InputEndChase( inputdata_t &inputdata )
{
	SetTarget( NULL );
	m_ChaseBehavior.SetActive( false );
}

void CNPC_Gargantua::InputFindTriggers( inputdata_t &inputdata )
{
	// Input findtriggers does the same by hand, for triggers that spawn later
	m_hTriggerPush = gEntList.FindEntityByClassname( NULL, "trigger_gargantua_shake" );

	if ( m_hTriggerPush )
	{
		m_hTriggerPush->AcceptInput( "SetGargantua", this, this, variant_t(), 0 );
	}
}

// The normal way for a map to kill it, for example from OnWishToDie.
void CNPC_Gargantua::InputGargantuaExplode( inputdata_t &inputdata )
{
	CTakeDamageInfo info( this, this, Vector( 0, 0, 100 ), GetAbsOrigin(), GetHealth() + 1337, DMG_BLAST | DMG_ALWAYSGIB );

	Event_Killed( info );

	if ( !Event_Gibbed( info ) )
	{
		Event_Dying();
	}
}

void CNPC_Gargantua::InputAssault( inputdata_t &inputdata )
{
	m_AssaultBehavior.SetParameters( AllocPooledString( inputdata.value.String() ), CUE_DONT_WAIT, RALLY_POINT_SELECT_DEFAULT );
}

void CTriggerGargantuaShake::Spawn()
{
	BaseClass::Spawn();
	InitTrigger();
}

// trigger_gargantua_shake: every 0.15 s it tells the gargantua where the player inside is, even behind walls.
// Input Push <seconds> shakes the screen and pushes everything that stands in the trigger.
void CTriggerGargantuaShake::SanityCheckThink()
{
	if ( m_hGargantua && m_hGargantua->IsAlive() && AI_GetSinglePlayer() && AI_GetSinglePlayer()->IsAlive() )
	{
		SetNextThink( gpGlobals->curtime + 0.15f );

		if ( m_flPushTime > gpGlobals->curtime )
			UTIL_ScreenShake( m_hGargantua->GetAbsOrigin(), 3.5f, 4.0f, 1.0f, 1028.0f, SHAKE_START );

		for ( int i = 0; i < m_hTouchingEntities.Count(); i++ )
		{
			CBaseEntity *pEntity = m_hTouchingEntities[i];
			if ( !pEntity || !pEntity->IsAlive() || pEntity->GetMoveType() == MOVETYPE_NONE )
				continue;

			if ( pEntity->MyCombatCharacterPointer() )
			{
				variant_t value;
				if ( pEntity->IsPlayer() )
					value.SetString( AllocPooledString( "!player" ) );
				else
					// UpdateEnemyMemory looks for a targetname, so NPCs only work if they are named like their class
					value.SetString( MAKE_STRING( pEntity->GetClassname() ) );
				m_hGargantua->AcceptInput( "UpdateEnemyMemory", this, this, value, 0 );
			}

			if ( m_flPushTime > gpGlobals->curtime )
			{
				// Not a full circle: towards +x +y, towards -x -y, or (one time in three) straight up only
				Vector vecDir = RandomVector( 50, 100 ) * RandomInt( -1, 1 );
				vecDir.z = 0;
				vecDir.NormalizeInPlace();
				Vector vecPush = vecDir * sk_gargantua_trig_push.GetFloat() * RandomFloat( 0.75f, 1.0f );
				vecPush.z += sk_gargantua_trig_push_z.GetFloat();

				for ( int j = 0; j < m_hTouchingEntities.Count(); j++ )
				{
					CBaseEntity *pOther = m_hTouchingEntities[j];
					if ( pOther && pOther->GetMoveType() != MOVETYPE_NONE && pOther->GetGroundEntity() )
					{
						pOther->SetGroundEntity( NULL );
						pOther->ApplyAbsVelocityImpulse( vecPush );
					}
				}
			}
		}
		return;
	}

	SetThink( NULL );
	SetNextThink( TICK_NEVER_THINK );
}

void CTriggerGargantuaShake::InputGargantua( inputdata_t &inputdata )
{
	SetThink( &CTriggerGargantuaShake::SanityCheckThink );
	m_hGargantua = inputdata.pActivator;
	SetNextThink( gpGlobals->curtime );
}

void CTriggerGargantuaShake::InputPush( inputdata_t &inputdata )
{
	m_flPushTime = gpGlobals->curtime + inputdata.value.Float();
}

// Generated from server_srv.so's datatables.
// Items are in retail construction order.

#line 1003
IMPLEMENT_SERVERCLASS_ST( CNPC_Gargantua, DT_NPC_Gargantua )
END_SEND_TABLE()

#line 950
AI_BEGIN_CUSTOM_NPC( npc_cnpc_gargantua, CNPC_Gargantua )

	DECLARE_ANIMEVENT( AE_GARG_PUSH_TRIGGER )
	DECLARE_ANIMEVENT( AE_SCREEN_SHAKE )
	DECLARE_ANIMEVENT( AE_GARG_FLAME_LEFT )
	DECLARE_ANIMEVENT( AE_GARG_FLAME_RIGHT )
	DECLARE_ANIMEVENT( AE_GARG_SCREENSHAKE )
	DECLARE_ANIMEVENT( AE_GARG_REMOVE )
	DECLARE_ANIMEVENT( AE_MELEE_ATTACK_LEFT )
	DECLARE_ANIMEVENT( AE_MELEE_ATTACK_RIGHT )

	DECLARE_ACTIVITY( ACT_ROAR )

	DEFINE_SCHEDULE
	(
		SCHED_GARGANTUA_ROAR,

		"	Tasks"
		"		TASK_STOP_MOVING	0"
		"		TASK_WAIT			0.5"
		"		TASK_PLAY_SEQUENCE	ACTIVITY:ACT_ROAR"
	)

	DEFINE_SCHEDULE
	(
		SCHED_GARGANTUA_PATROL,

		"	Tasks"
		"		TASK_STOP_MOVING				0"
		"		TASK_WAIT						0.5"
		"		TASK_WANDER						720432"
		"		TASK_FACE_PATH					0"
		"		TASK_WALK_PATH					0"
		"		TASK_WAIT_FOR_MOVEMENT			0"
		"		TASK_STOP_MOVING				0"
		"		TASK_FACE_REASONABLE			0"
		"		TASK_WAIT_RANDOM				1.5"
		"	Interrupts"
		"		COND_NEW_ENEMY"
		"		COND_LIGHT_DAMAGE"
		"		COND_HEAVY_DAMAGE"
		"		COND_HEAR_BULLET_IMPACT"
		"		COND_CAN_RANGE_ATTACK1"
		"		COND_CAN_RANGE_ATTACK2"
		"		COND_CAN_MELEE_ATTACK1"
		"		COND_CAN_MELEE_ATTACK2"
	)

AI_END_CUSTOM_NPC()
#line 1005

BEGIN_DATADESC( CNPC_Gargantua )	// base CAI_BaseActor
	DEFINE_EMBEDDED( m_BoneFollowerManager ),	// +0x1144 td=CBoneFollowerManager
	DEFINE_EMBEDDED( m_EyeParticle ),	// +0x115c td=CParticleEmitterHelper
	DEFINE_EMBEDDED( m_BreathSound ),	// +0x1164 td=CDopplerEffectHelper
	DEFINE_FIELD( m_hTriggerPush, FIELD_EHANDLE ),	// +0x106c
	DEFINE_INPUTFUNC( FIELD_VOID, "chaseplayer", InputChasePlayer ),
	DEFINE_INPUTFUNC( FIELD_VOID, "chaseend", InputEndChase ),
	DEFINE_INPUTFUNC( FIELD_VOID, "findtriggers", InputFindTriggers ),
	DEFINE_INPUTFUNC( FIELD_VOID, "GargantuaExplode", InputGargantuaExplode ),
	DEFINE_INPUTFUNC( FIELD_STRING, "Assault", InputAssault ),
	DEFINE_OUTPUT( m_OnWishToDie, "OnWishToDie" ),	// +0x1178
END_DATADESC()

#line 1026
LINK_ENTITY_TO_CLASS( npc_gargantua, CNPC_Gargantua );	// sizeof 4496

LINK_ENTITY_TO_CLASS( trigger_gargantua_shake, CTriggerGargantuaShake );	// sizeof 1180

#line 1019
BEGIN_DATADESC( CTriggerGargantuaShake )	// base CBaseTrigger
	DEFINE_FIELD( m_hGargantua, FIELD_EHANDLE ),	// +0x494
	DEFINE_FUNCTION( SanityCheckThink ),
	DEFINE_INPUTFUNC( FIELD_VOID, "SetGargantua", InputGargantua ),
	DEFINE_INPUTFUNC( FIELD_FLOAT, "Push", InputPush ),
END_DATADESC()
#line 1029


