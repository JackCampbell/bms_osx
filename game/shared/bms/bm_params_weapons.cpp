//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#ifdef BMS_WIN32_SERVER
#include <algorithm>
#endif
#include "bm_params_weapons.h"
#include "bms_shareddefs.h"
#include "ammodef.h"
#include "dmxloader/dmxelement.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_DMXELEMENT_UNPACK( soundParams_t )
	DMXELEMENT_UNPACK_FIELD_STRING( "empty", "", aShootSounds[EMPTY] )
	DMXELEMENT_UNPACK_FIELD_STRING( "single_shot", "", aShootSounds[SINGLE] )
	DMXELEMENT_UNPACK_FIELD_STRING( "single_shot_npc", "", aShootSounds[SINGLE_NPC] )
	DMXELEMENT_UNPACK_FIELD_STRING( "double_shot", "", aShootSounds[WPN_DOUBLE] )
	DMXELEMENT_UNPACK_FIELD_STRING( "double_shot_npc", "", aShootSounds[DOUBLE_NPC] )
	DMXELEMENT_UNPACK_FIELD_STRING( "burst", "", aShootSounds[BURST] )
	DMXELEMENT_UNPACK_FIELD_STRING( "reload", "", aShootSounds[RELOAD] )
	DMXELEMENT_UNPACK_FIELD_STRING( "reload_npc", "", aShootSounds[RELOAD_NPC] )
	DMXELEMENT_UNPACK_FIELD_STRING( "melee_miss", "", aShootSounds[MELEE_MISS] )
	DMXELEMENT_UNPACK_FIELD_STRING( "melee_hit", "", aShootSounds[MELEE_HIT] )
	DMXELEMENT_UNPACK_FIELD_STRING( "melee_hit_world", "", aShootSounds[MELEE_HIT_WORLD] )
	DMXELEMENT_UNPACK_FIELD_STRING( "special1", "", aShootSounds[SPECIAL1] )
	DMXELEMENT_UNPACK_FIELD_STRING( "special2", "", aShootSounds[SPECIAL2] )
	DMXELEMENT_UNPACK_FIELD_STRING( "special3", "", aShootSounds[SPECIAL3] )
	DMXELEMENT_UNPACK_FIELD_STRING( "taunt", "", aShootSounds[TAUNT] )
	DMXELEMENT_UNPACK_FIELD_STRING( "deploy", "", aShootSounds[DEPLOY] )
END_DMXELEMENT_UNPACK( soundParams_t, s_soundParams )

BEGIN_DMXELEMENT_UNPACK( recoilParams_t )
	DMXELEMENT_UNPACK_FIELD( "min_snap_angles", "0 0 0", Vector, m_vecMinSnapAngles )
	DMXELEMENT_UNPACK_FIELD( "max_snap_angles", "0 0 0", Vector, m_vecMaxSnapAngles )
	DMXELEMENT_UNPACK_FIELD( "min_punch_angles", "0 0 0", Vector, m_vecMinPunchAngles )
	DMXELEMENT_UNPACK_FIELD( "max_punch_angles", "0 0 0", Vector, m_vecMaxPunchAngles )
	DMXELEMENT_UNPACK_FIELD( "min_punch_offset", "0 0 0", Vector, m_vecMinPunchOffset )
	DMXELEMENT_UNPACK_FIELD( "max_punch_offset", "0 0 0", Vector, m_vecMaxPunchOffset )
END_DMXELEMENT_UNPACK( recoilParams_t, s_recoilParams )

BEGIN_DMXELEMENT_UNPACK( meleeParams_t )
	DMXELEMENT_UNPACK_FIELD( "cycle_miss", "0", float, m_flCycleMiss )
	DMXELEMENT_UNPACK_FIELD( "cycle_hit", "0", float, m_flCycleHit )
	DMXELEMENT_UNPACK_FIELD( "force", "0", float, m_flForce )
	DMXELEMENT_UNPACK_FIELD( "damage", "0", float, m_flDamage )
	DMXELEMENT_UNPACK_FIELD( "range", "0", float, m_flRange )
END_DMXELEMENT_UNPACK( meleeParams_t, s_meleeParams )

BEGIN_DMXELEMENT_UNPACK( bulletParams_t )
	DMXELEMENT_UNPACK_FIELD( "shot_count", "1", int, m_nShotCount )
	DMXELEMENT_UNPACK_FIELD( "damage", "0", float, m_flDamage )
	DMXELEMENT_UNPACK_FIELD( "range_max", "8192", float, m_flRangeMax )
	DMXELEMENT_UNPACK_FIELD( "range_min", "0", float, m_flRangeMin )
	DMXELEMENT_UNPACK_FIELD( "range_modifier", "1", float, m_flRangeModifier )
	DMXELEMENT_UNPACK_FIELD( "penetration_num_layers", "1", float, m_flPenetrationNumLayers )
	DMXELEMENT_UNPACK_FIELD( "penetration_power", "0", float, m_flPenetrationPower )
	DMXELEMENT_UNPACK_FIELD( "penetration_max_distance", "0", float, m_flPenetrationMaxDistance )
	DMXELEMENT_UNPACK_FIELD( "character_penetration_max_distance", "0", float, m_flCharacterPenetrationMaxDistance )
	DMXELEMENT_UNPACK_FIELD( "spread", "0 0 0", Vector, m_vecSpread )
	DMXELEMENT_UNPACK_FIELD( "npcmovementinaccuracypenaltymultiplier", "1", float, m_flNPCMovementInaccuracyPenaltyMultiplier )
	DMXELEMENT_UNPACK_FIELD( "skillinaccuracypenaltydelta", "0", float, m_flSkillInaccuracyPenaltyDelta )
END_DMXELEMENT_UNPACK( bulletParams_t, s_bulletParams )

BEGIN_DMXELEMENT_UNPACK( playerAttackParams_t )
	DMXELEMENT_UNPACK_FIELD( "cycle", "0", float, m_flCycle )
	DMXELEMENT_UNPACK_STRUCT( "recoil", "", m_Recoil, s_recoilParams )
	DMXELEMENT_UNPACK_STRUCT( "melee", "", m_Melee, s_meleeParams )
	DMXELEMENT_UNPACK_STRUCT( "bullet", "", m_Bullet, s_bulletParams )
END_DMXELEMENT_UNPACK( playerAttackParams_t, s_playerAttackParams )

BEGIN_DMXELEMENT_UNPACK( npcAttackParams_t )
	DMXELEMENT_UNPACK_FIELD( "cycle", "0", float, m_flCycle )
	DMXELEMENT_UNPACK_FIELD( "burst_count_min", "1", int, m_nBurstCountMin )
	DMXELEMENT_UNPACK_FIELD( "burst_count_max", "1", int, m_nBurstCountMax )
	DMXELEMENT_UNPACK_FIELD( "rest_time_min", "0.3", float, m_flRestTimeMin )
	DMXELEMENT_UNPACK_FIELD( "rest_time_max", "0.6", float, m_flRestTimeMax )
	DMXELEMENT_UNPACK_STRUCT( "bullet", "", m_Bullet, s_bulletParams )
END_DMXELEMENT_UNPACK( npcAttackParams_t, s_npcAttackParams )

REGISTER_PARAMS_DEFINITION( weaponParams_t, "WeaponParamDef" );

BEGIN_DMXELEMENT_UNPACK( weaponParams_t )
	DMXELEMENT_UNPACK_FIELD_STRING( "viewmodel", "", m_szViewModel )
	DMXELEMENT_UNPACK_FIELD_STRING( "playermodel", "", m_szPlayerModel )
	DMXELEMENT_UNPACK_FIELD_STRING( "playermodel_carried", "", m_szPlayerModelCarried )
	DMXELEMENT_UNPACK_FIELD_STRING( "anim_prefix", "", m_szAnimPrefix )
	DMXELEMENT_UNPACK_FIELD_STRING( "primary_ammo", "", m_szPrimaryAmmo )
	DMXELEMENT_UNPACK_FIELD_STRING( "secondary_ammo", "", m_szSecondaryAmmo )
	DMXELEMENT_UNPACK_FIELD_STRING( "muzzleflash_firstperson", "", m_szMuzzleFlashFirstPerson )
	DMXELEMENT_UNPACK_FIELD_STRING( "muzzleflash_thirdperson", "", m_szMuzzleFlashThirdPerson )
	DMXELEMENT_UNPACK_FIELD_STRING( "brass_ejection_model", "", m_szBrassEjectionModel )
	DMXELEMENT_UNPACK_FIELD_STRING( "tracer", "", m_szTracer )
	DMXELEMENT_UNPACK_FIELD( "bucket", "0", int, m_nBucket )
	DMXELEMENT_UNPACK_FIELD( "bucket_position", "0", int, m_nBucketPosition )
	DMXELEMENT_UNPACK_FIELD( "item_flags", "0", int, m_nItemFlags )
	DMXELEMENT_UNPACK_FIELD( "weight", "0", int, m_nWeight )
	DMXELEMENT_UNPACK_FIELD( "clip_size", "-1", int, m_nClipSize )
	DMXELEMENT_UNPACK_FIELD( "clip2_size", "-1", int, m_nClip2Size )
	DMXELEMENT_UNPACK_FIELD( "default_clip", "-1", int, m_nDefaultClip )
	DMXELEMENT_UNPACK_FIELD( "default_clip2", "-1", int, m_nDefaultClip2 )
	DMXELEMENT_UNPACK_FIELD( "eject_brass_on_muzzleflash", "0", bool, m_bEjectBrassOnMuzzleflash )
	DMXELEMENT_UNPACK_FIELD( "autoswitchto", "1", bool, m_bAutoSwitchTo )
	DMXELEMENT_UNPACK_FIELD( "autoswitchfrom", "1", bool, m_bAutoSwitchFrom )
	DMXELEMENT_UNPACK_FIELD( "fov_viewmodel", "75", float, m_flFovViewmodel )
	DMXELEMENT_UNPACK_FIELD( "fov_scope", "10", float, m_flFovScope )
	DMXELEMENT_UNPACK_FIELD( "fov_zoom_ironsight", "55", float, m_flFovZoomIronsight )
	DMXELEMENT_UNPACK_FIELD( "fov_zoom_classic", "55", float, m_flFovZoomClassic )
	DMXELEMENT_UNPACK_FIELD( "fov_zoom_speed", "1", float, m_flFovZoomSpeed )
	DMXELEMENT_UNPACK_STRUCT( "sounds", "", m_Sounds, s_soundParams )
	DMXELEMENT_UNPACK_STRUCT( "primary_attack", "", m_Attacks[WEAPON_ATTACK_PRIMARY], s_playerAttackParams )
	DMXELEMENT_UNPACK_STRUCT( "secondary_attack", "", m_Attacks[WEAPON_ATTACK_SECONDARY], s_playerAttackParams )
	DMXELEMENT_UNPACK_STRUCT( "npc_attack", "", m_NPCAttack, s_npcAttackParams )
	DMXELEMENT_UNPACK_FIELD( "bucket_controller", "0", int, m_nBucketController )
	DMXELEMENT_UNPACK_FIELD( "bucket_position_controller", "0", int, m_nBucketPositionController )
END_DMXELEMENT_UNPACK_TEMPLATE( weaponParams_t, CParamsDefinition< weaponParams_t >::m_pDMXParams )

void weaponParams_t::InitParams( const char *pszName )
{
	m_szViewModel[0] = 0;
	m_szPlayerModel[0] = 0;
	m_szAnimPrefix[0] = 0;
	m_szPrimaryAmmo[0] = 0;
	m_szSecondaryAmmo[0] = 0;
	m_szUnknown188[0] = 0;
	V_strncpy( m_szClassName, pszName, sizeof( m_szClassName ) );
	m_szMuzzleFlashFirstPerson[0] = 0;
	m_szMuzzleFlashThirdPerson[0] = 0;
	m_szBrassEjectionModel[0] = 0;
	m_szTracer[0] = 0;

	m_nBucket = 0;
	m_nBucketPosition = 0;
	m_nBucketController = 0;
	m_nBucketPositionController = 0;
	m_nItemFlags = 0;
	m_nWeight = 0;
	m_nPrimaryAmmoType = 0;
	m_nSecondaryAmmoType = 0;
	m_nClipSize = -1;
	m_nClip2Size = -1;
	m_nDefaultClip = -1;
	m_nDefaultClip2 = -1;
	m_bEjectBrassOnMuzzleflash = false;
	m_bAutoSwitchTo = true;
	m_bAutoSwitchFrom = true;
	m_flFovViewmodel = 75.0f;
	m_flFovScope = 10.0f;
	m_flFovZoomIronsight = 55.0f;
	m_flFovZoomClassic = 55.0f;
	m_flFovZoomSpeed = 1.0f;

	memset( &m_Sounds, 0, sizeof( m_Sounds ) );
	memset( m_Attacks, 0, sizeof( m_Attacks ) );
	memset( &m_NPCAttack, 0, sizeof( m_NPCAttack ) );

	m_NPCAttack.m_nBurstCountMin = 1;
	m_NPCAttack.m_nBurstCountMax = 1;
	m_NPCAttack.m_flRestTimeMin = 0.3f;
	m_NPCAttack.m_flRestTimeMax = 0.6f;

	m_Attacks[WEAPON_ATTACK_PRIMARY].m_Bullet.m_flRangeMax = 8192.0f;
	m_Attacks[WEAPON_ATTACK_SECONDARY].m_Bullet.m_flRangeMax = 8192.0f;
	m_NPCAttack.m_Bullet.m_flRangeMax = 8192.0f;
	m_Attacks[WEAPON_ATTACK_PRIMARY].m_Bullet.m_flRangeModifier = 1.0f;
	m_Attacks[WEAPON_ATTACK_SECONDARY].m_Bullet.m_flRangeModifier = 1.0f;
	m_NPCAttack.m_Bullet.m_flRangeModifier = 1.0f;
}

bool weaponParams_t::ValidateParams( void )
{
	m_nPrimaryAmmoType = GetAmmoDef()->Index( m_szPrimaryAmmo );
	m_nSecondaryAmmoType = GetAmmoDef()->Index( m_szSecondaryAmmo );

#ifdef BMS_WIN32_SERVER
	if ( m_nDefaultClip < 0 )
	{
		m_nDefaultClip = std::max( 0, m_nClipSize );
	}

	if ( m_nDefaultClip2 < 0 )
	{
		m_nDefaultClip2 = std::max( 0, m_nClip2Size );
	}

	auto setShotCount = []( int &count ) { count = std::max( 1, count ); };
	setShotCount( m_Attacks[WEAPON_ATTACK_PRIMARY].m_Bullet.m_nShotCount );
	setShotCount( m_Attacks[WEAPON_ATTACK_SECONDARY].m_Bullet.m_nShotCount );
	setShotCount( m_NPCAttack.m_Bullet.m_nShotCount );

	auto setSpread = []( Vector &spread )
	{
		spread.x = sinf( spread.x * ( M_PI_F / 360.0f ) );
		spread.y = sinf( spread.y * ( M_PI_F / 360.0f ) );
		spread.z = 0.0f;
	};
	setSpread( m_Attacks[WEAPON_ATTACK_PRIMARY].m_Bullet.m_vecSpread );
	setSpread( m_Attacks[WEAPON_ATTACK_SECONDARY].m_Bullet.m_vecSpread );
	setSpread( m_NPCAttack.m_Bullet.m_vecSpread );

	auto setRange = []( float &range )
	{
		if ( range <= FLT_EPSILON )
			range = MAX_TRACE_LENGTH;
	};
	setRange( m_Attacks[WEAPON_ATTACK_PRIMARY].m_Bullet.m_flRangeMax );
	setRange( m_Attacks[WEAPON_ATTACK_SECONDARY].m_Bullet.m_flRangeMax );
	setRange( m_NPCAttack.m_Bullet.m_flRangeMax );
#else
	if ( m_nDefaultClip < 0 )
	{
		m_nDefaultClip = MAX( m_nClipSize, 0 );
	}

	if ( m_nDefaultClip2 < 0 )
	{
		m_nDefaultClip2 = MAX( m_nClip2Size, 0 );
	}

	bulletParams_t &primary = m_Attacks[WEAPON_ATTACK_PRIMARY].m_Bullet;
	bulletParams_t &secondary = m_Attacks[WEAPON_ATTACK_SECONDARY].m_Bullet;
	bulletParams_t &npc = m_NPCAttack.m_Bullet;

	primary.m_nShotCount = MAX( primary.m_nShotCount, 1 );
	secondary.m_nShotCount = MAX( secondary.m_nShotCount, 1 );
	npc.m_nShotCount = MAX( npc.m_nShotCount, 1 );

	// Spread is given as a cone angle in degrees
	primary.m_vecSpread.x = sinf( primary.m_vecSpread.x * ( M_PI_F / 360.0f ) );
	primary.m_vecSpread.y = sinf( primary.m_vecSpread.y * ( M_PI_F / 360.0f ) );
	primary.m_vecSpread.z = 0.0f;
	secondary.m_vecSpread.x = sinf( secondary.m_vecSpread.x * ( M_PI_F / 360.0f ) );
	secondary.m_vecSpread.y = sinf( secondary.m_vecSpread.y * ( M_PI_F / 360.0f ) );
	secondary.m_vecSpread.z = 0.0f;
	npc.m_vecSpread.x = sinf( npc.m_vecSpread.x * ( M_PI_F / 360.0f ) );
	npc.m_vecSpread.y = sinf( npc.m_vecSpread.y * ( M_PI_F / 360.0f ) );
	npc.m_vecSpread.z = 0.0f;

	if ( primary.m_flRangeMax <= FLT_EPSILON )
	{
		primary.m_flRangeMax = MAX_TRACE_LENGTH;
	}

	if ( secondary.m_flRangeMax <= FLT_EPSILON )
	{
		secondary.m_flRangeMax = MAX_TRACE_LENGTH;
	}

	if ( npc.m_flRangeMax <= FLT_EPSILON )
	{
		npc.m_flRangeMax = MAX_TRACE_LENGTH;
	}
#endif

	return true;
}

weaponParams_t *weaponParams_t::GetWeaponInfo( int iWeaponID )
{
	static ParamsHandle_t s_weaponHandles[WEAPON_MAX];
	static bool s_init = false;
	if ( !s_init )
	{
		s_init = true;
		for ( int i = 0; i < WEAPON_MAX; i++ )
		{
			const char *pszClassname = WeaponIDToClassname( i );
			s_weaponHandles[i] = GetParamsManager()->GetParamsInstanceHandle( pszClassname );
		}
	}

	if ( iWeaponID < 0 || iWeaponID >= WEAPON_MAX )
		return NULL;

	return static_cast< weaponParams_t * >( GetParamsManager()->GetParamsInstance( s_weaponHandles[iWeaponID] ) );
}
