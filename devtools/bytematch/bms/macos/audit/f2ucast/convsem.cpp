// Float -> integer conversion semantics on the two targets (out-of-range/negative/NaN inputs; UB in C++).
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#define NI __attribute__((noinline))
typedef unsigned char byte;
enum E { E0, E1, E2 };
struct BF { unsigned int a : 8; unsigned int b : 4; int c : 6; };
NI unsigned char  f2uc(float f) { return (unsigned char)f; }
NI signed char    f2sc(float f) { return (signed char)f; }
NI unsigned short f2us(float f) { return (unsigned short)f; }
NI short          f2ss(float f) { return (short)f; }
NI unsigned int   f2ui(float f) { return (unsigned int)f; }
NI int            f2si(float f) { return (int)f; }
NI unsigned long long f2ull(float f) { return (unsigned long long)f; }
NI long long      f2sll(float f) { return (long long)f; }
NI size_t         f2sz(float f) { return (size_t)f; }
NI unsigned char  d2uc(double f) { return (unsigned char)f; }
NI unsigned short d2us(double f) { return (unsigned short)f; }
NI unsigned int   d2ui(double f) { return (unsigned int)f; }
NI int            d2si(double f) { return (int)f; }
NI E              f2en(float f) { return (E)(int)f; }
NI unsigned       f2bfa(float f) { BF b; memset(&b,0,sizeof b); b.a = f; return b.a; }
NI unsigned       f2bfb(float f) { BF b; memset(&b,0,sizeof b); b.b = f; return b.b; }
NI int            f2bfc(float f) { BF b; memset(&b,0,sizeof b); b.c = f; return b.c; }
NI unsigned char  f2uc255(float f) { return (unsigned char)(f * 255.0f); }
NI void           store_uc(unsigned char *p, float f) { *p = f; }
NI unsigned int   f2ui_mul(float a, float b) { return (unsigned int)(a * b); }
int main() {
  volatile float in[] = { 0.5f, -0.5f, -1.0f, -1.5f, -128.0f, -129.0f, -200.0f, -255.0f, -256.0f, -257.0f, -32769.0f, -65537.0f,
    255.6f, 256.0f, 300.0f, 32768.0f, 65535.5f, 65536.0f, 70000.0f, 1e9f, 2147483648.0f, 3e9f, 4294967296.0f, 5e9f,
    -2147483648.0f, -3e9f, -5e9f, 1e20f, -1e20f, INFINITY, -INFINITY, NAN, -NAN };
  int n = sizeof in / sizeof in[0];
  printf("%-12s %4s %4s %6s %6s %10s %11s %18s %18s %18s | %4s %6s %10s %11s | %4s %4s %4s %4s | %4s %10s\n",
    "x", "uc", "sc", "us", "ss", "ui", "si", "ull", "sll", "size_t", "d:uc", "d:us", "d:ui", "d:si", "enum", "bf8", "bf4", "bfs6", "uc*255", "ui(a*b)");
  for (int i = 0; i < n; i++) {
    float f = in[i]; unsigned char st; store_uc(&st, f);
    printf("%-12g %4u %4d %6u %6d %10u %11d %18llu %18lld %18llu | %4u %6u %10u %11d | %4d %4u %4u %4d | %4u %10u st=%u\n",
      (double)f, f2uc(f), f2sc(f), f2us(f), f2ss(f), f2ui(f), f2si(f), f2ull(f), f2sll(f), (unsigned long long)f2sz(f),
      d2uc(f), d2us(f), d2ui(f), d2si(f), (int)f2en(f), f2bfa(f), f2bfb(f), f2bfc(f), f2uc255(f / 255.0f), f2ui_mul(f, 1.0f), st);
  }
}
