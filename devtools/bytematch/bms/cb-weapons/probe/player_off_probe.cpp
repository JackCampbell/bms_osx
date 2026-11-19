#define private public
#include "cbase.h"
#define A(c, m, o) static_assert( offsetof( c, m ) == o, #m );
A( CBaseEntity, m_hEffectEntity, 0x1f0 )
A( CBaseEntity, m_fFlags, 0x11c )
static_assert( FL_ONFIRE == (1<<28) && FL_DISSOLVING == (1<<29), "fl" );
