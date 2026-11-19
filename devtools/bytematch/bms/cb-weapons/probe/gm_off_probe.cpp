#define private public
#define protected public
#include "cbase.h"
#include "bms_player.h"
template< int N > struct O;
#define S( n, c, m ) O< offsetof( c, m ) > n;
S( viewroll, CBlackMesaPlayer, m_flViewRoll )
S( autocrouch, CBlackMesaPlayer, m_bAutoCrouchJump )
S( classic, CBlackMesaPlayer, m_bIronSightsClassicZoom )
S( sticky, CBlackMesaPlayer, m_bIronSightsSticky )
S( punch, CBlackMesaPlayer, m_recoilPunchAngles )
S( posoff, CBlackMesaPlayer, m_recoilPositionOffset )
S( swim, CBasePlayer, m_flSwimSoundTime )
S( fallvel, CBasePlayer, m_Local.m_flFallVelocity )
