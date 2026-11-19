// Layout probe for CBlackMesaPlayer against retail offsets (datatables / constructor).
#include "cbase.h"
#include "bms_player.h"
#define CHECK( m, off ) static_assert( offsetof( CBlackMesaPlayer, m ) == off, #m )
static_assert( sizeof( CBasePlayer ) == 4492, "CBasePlayer" );
static_assert( sizeof( CBlackMesaPlayer ) == 5464, "CBlackMesaPlayer" );
static_assert( sizeof( CBlackMesaJumpData ) == 28, "jumpdata" );
static_assert( sizeof( CHLMoveData ) == 180, "movedata" );
CHECK( m_JumpData, 4496 ); CHECK( m_bPlayerDominated, 4796 ); CHECK( m_angEyeAngles, 4864 );
CHECK( m_iSpawnCounter, 4876 ); CHECK( m_flLastTimeHitEnemyPlayer, 4884 ); CHECK( m_bIsSprinting, 4888 );
CHECK( m_flAdmireGlovesAnimTime, 4892 ); CHECK( m_sndLJBreak, 4896 ); CHECK( m_ConceptTimers, 4904 );
CHECK( m_hLadder, 4940 ); CHECK( m_LadderMove, 4944 ); CHECK( m_PlayerAnimState, 4992 ); CHECK( m_bZooming, 5000 );
CHECK( m_flNextFlashlightCheckTime, 5004 ); CHECK( m_nPlayerState, 5012 ); CHECK( m_hTouchedTriggers, 5020 );
CHECK( m_hRagdoll, 5040 ); CHECK( m_flTimeUseSuspended, 5048 ); CHECK( m_hDeathCamera, 5060 ); CHECK( m_flViewRoll, 5076 );
CHECK( m_bIronSightsClassicZoom, 5080 ); CHECK( m_flCharacterFlexData, 5084 ); CHECK( m_szCharacterName, 5228 );
CHECK( m_CharacterColors, 5260 ); CHECK( m_RespawnTimer, 5288 ); CHECK( m_PainSoundTimer, 5316 );
CHECK( m_recoilPunchAngles, 5328 ); CHECK( m_recoilPositionOffset, 5340 ); CHECK( m_recoilStartTime, 5352 );
CHECK( m_hRecentlyHeldObjects, 5356 ); CHECK( m_persistentData, 5380 ); CHECK( m_hAutoAimTarget, 5444 );
CHECK( m_vecAutoAimPoint, 5448 ); CHECK( m_bAutoAimTarget, 5460 );
