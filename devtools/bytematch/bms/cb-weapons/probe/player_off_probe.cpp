#include "cbase.h"
#include "bms_player.h"
#define A(m, o) static_assert( offsetof( CBlackMesaPlayer, m ) == o, #m );
A( m_iLastKillStreak, 0x1310 )
A( m_bHoldingUse, 0x1500 )
A( m_bPlayUseDenySound, 0x137c )
A( m_flTimeUseSuspended, 0x13b8 )
A( m_iAutoBalanceScore, 0x13c8 )
A( m_pExpresser, 0x149c )
A( m_PlayerAnimState, 0x1380 )
A( m_Local.m_vecPunchAngle, 0x948 )
A( m_flViewRoll, 0x13d4 )
A( m_hDeathCamera, 0x13c4 )
A( m_bIsWalking, 0x131a )
