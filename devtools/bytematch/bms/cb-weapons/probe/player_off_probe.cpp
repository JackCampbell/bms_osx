#include "cbase.h"
#include "bms_player.h"
#define A(m, o) static_assert( offsetof( CBlackMesaPlayer, m ) == o, #m );
A( m_Local.m_bDucked, 0x920 )
A( m_Local.m_bDucking, 0x921 )
A( m_Local.m_bInDuckJump, 0x922 )
A( m_PlayerAnimState, 0x1380 )
A( m_flSpawnTime, 0x1310 )
