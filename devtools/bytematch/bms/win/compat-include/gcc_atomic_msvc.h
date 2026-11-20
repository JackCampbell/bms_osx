/* Measurement aid, force-included into GCC-only reconstructions on MSVC: maps the GCC atomic
   builtins and __builtin_clz to MSVC intrinsics so the file compiles. Retail Windows code at these
   sites is not this; the functions using them won't match until the source is made portable. */
#pragma once
#include <intrin.h>
#define __ATOMIC_SEQ_CST 5
__forceinline long bms_atomic_xchg( volatile void *p, long v ) { return _InterlockedExchange( (volatile long *)p, v ); }
__forceinline long bms_atomic_load( volatile void *p ) { return *(volatile long *)p; }
__forceinline bool bms_atomic_cas( volatile void *p, void *e, long d )
{
	long want = *(long *)e, old = _InterlockedCompareExchange( (volatile long *)p, d, want );
	if ( old == want ) return true;
	*(long *)e = old;
	return false;
}
__forceinline int __builtin_clz( unsigned int x ) { unsigned long i; _BitScanReverse( &i, x ); return 31 ^ (int)i; }
#define __atomic_store_n( p, v, o ) ( (void)bms_atomic_xchg( (p), (long)(v) ) )
#define __atomic_exchange_n( p, v, o ) bms_atomic_xchg( (p), (long)(v) )
#define __atomic_load_n( p, o ) bms_atomic_load( (p) )
#define __atomic_compare_exchange_n( p, e, d, w, s, f ) bms_atomic_cas( (p), (e), (long)(d) )
