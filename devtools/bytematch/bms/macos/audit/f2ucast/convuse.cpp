// How the float->narrow-unsigned result is *used* decides whether arm64 differs (poison folding).
#include <stdio.h>
#define NI __attribute__((noinline))
typedef unsigned char byte;
struct C32 { byte r, g, b, a; };
struct Color { unsigned char c[4]; Color(int r, int g, int b, int a) { c[0]=r; c[1]=g; c[2]=b; c[3]=a; } };
NI void A_store(C32 *p, float f) { p->r = (byte)(f * 255.0f); }
NI int  C_ctor(float f) { Color c((byte)(f * 255.0f), 0, 0, 0); return c.c[0]; }
NI int  D_widen(float f) { int x = (byte)f; return x; }
NI int  E_cmp(float f) { unsigned char c = f; return c > 128; }
NI float F_back(float f) { return (byte)f / 255.0f; }
NI int  G_sum(float a, float b) { byte x = a, y = b; return x + y; }
NI unsigned short H_u16w(float f) { unsigned short s = f; return s; }
NI int  I_u16i(float f) { unsigned short s = f; return s; }
NI long J_idx(const int *t, float f) { byte i = f; return (long)i; } // the index arm64 would use for t[i]
int main() {
  volatile float in[] = { -1.0f, -0.6f, -10.0f, -128.0f, -200.0f, 256.0f, 300.0f, 70000.0f, 3e9f };
  int tab[256]; for (int i = 0; i < 256; i++) tab[i] = i;
  printf("%-8s %6s %6s %6s %4s %9s %6s %7s %7s %6s\n", "x", "store", "ctor", "widen", "cmp", "back", "sum2x", "u16", "u16int", "idx");
  for (unsigned i = 0; i < sizeof in / sizeof *in; i++) { float f = in[i]; C32 c = {0,0,0,0}; A_store(&c, f / 255.0f);
    printf("%-8g %6u %6d %6d %4d %9g %6d %7u %7d %6ld\n", (double)f, c.r, C_ctor(f / 255.0f), D_widen(f), E_cmp(f), (double)F_back(f), G_sum(f, f), (unsigned)H_u16w(f), I_u16i(f), J_idx(tab, f)); }
}
