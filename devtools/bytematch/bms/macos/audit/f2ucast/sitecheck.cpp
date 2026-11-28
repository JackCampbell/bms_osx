// The five float->int sites the -fsanitize=float-cast-overflow game runs hit, with the inputs seen at run time,
// compiled with each target's real flags. Expressions are copied from the sources at eb305e29a.
#include <stdio.h>
#include <math.h>
#define NI __attribute__((noinline))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
static int uiRoundUpPowerOfTwo( int value ) { value = (value > 0 ? value : 0) - 1; value |= value >> 1; value |= value >> 2; value |= value >> 4; value |= value >> 8; return value + 1; }
// blackmesaui/BlackMesaUIRenderer.cpp:250 (m_width == 0 before the first resize)
NI float uv_x( int m_width ) { return (int)ceil( (float)m_width / (float)uiRoundUpPowerOfTwo( m_width ) * 256.0 ) / 256.0f; }
// game/client/hl2/hud_health.cpp:111, bms/init_0308.cpp:262/299, bms/init_0290.cpp:209 (value 0 -> log10 = -inf; negative -> NaN)
NI int digits( int m_iHealth, int m_nDigits ) { int nMinDigits = m_nDigits > 0 ? m_nDigits : 1; return MAX( (int)( log10( (double)m_iHealth ) + 1 ), nMinDigits ); }
// public/mathlib/mathlib.h:2134 PackNormal tail (xbits/ybits NaN for a degenerate tangent)
NI unsigned int pack( float xbits, float ybits, bool bIsTangent ) { unsigned char cX = (unsigned char) xbits; unsigned char cY = (unsigned char) ybits;
  return !bIsTangent ? ((cX << 0) | (cY << 8)) : ((cX << 16) | (cY << 24)); }
// game/client/view_beams.cpp:729 (|delta| = +inf from an uninitialised TE start point)
NI int segs( float len, float amplitude ) { int s; if ( amplitude >= 0.50 ) s = len * 0.25 + 3; else s = len * 0.075 + 3; return s; }
int main() {
  volatile float nanf_ = NAN, inf = INFINITY;
  printf("uv_x(0)=%g uv_x(1280)=%g\n", uv_x(0), uv_x(1280));
  printf("digits(0,0)=%d digits(0,3)=%d digits(-5,0)=%d digits(100,0)=%d\n", digits(0,0), digits(0,3), digits(-5,0), digits(100,0));
  printf("pack(nan,nan,0)=%#x pack(nan,nan,1)=%#x pack(200.5,10,0)=%#x\n", pack(nanf_, nanf_, false), pack(nanf_, nanf_, true), pack(200.5f, 10.0f, false));
  printf("segs(inf,1)=%d segs(inf,0)=%d segs(nan,1)=%d segs(400,1)=%d\n", segs(inf, 1), segs(inf, 0), segs(nanf_, 1), segs(400, 1));
}
