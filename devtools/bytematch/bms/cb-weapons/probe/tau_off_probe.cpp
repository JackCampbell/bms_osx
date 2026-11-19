#define private public
#define protected public
#include "cbase.h"
#include "bms_player.h"
template< int N > struct O;
#define S( n, c, m ) O< offsetof( c, m ) > n;
S( flen, CBlackMesaPlayer, m_bFlashlightEnabled )
S( life, CBlackMesaPlayer, m_lifeState )
S( eye, CBlackMesaPlayer, m_angEyeAngles )
S( sprinting, CBlackMesaPlayer, m_bIsSprinting )
S( walking, CBlackMesaPlayer, m_bIsWalking )
S( ladder, CBlackMesaPlayer, m_hLadder )
S( sprinten, CBlackMesaPlayer, m_bSprintEnabled )
S( maxspeed, CBlackMesaPlayer, m_flMaxspeed )
S( impulse, CBlackMesaPlayer, m_nImpulse )
S( local, CBlackMesaPlayer, m_Local )
S( suit, CBlackMesaPlayer, m_Local.m_bWearingSuit )
S( ducked, CBlackMesaPlayer, m_Local.m_bDucked )
S( ducking, CBlackMesaPlayer, m_Local.m_bDucking )
S( ducktime, CBlackMesaPlayer, m_Local.m_flDucktime )
S( jumptime, CBlackMesaPlayer, m_Local.m_flJumpTime )
S( btnpressed, CBlackMesaPlayer, m_afButtonPressed )
