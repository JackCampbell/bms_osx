// Force-included into layout probes. Valve headers declare their own _rotr/_rotl when
// COMPILER_CLANG is set, which clashes with clang's macro versions from x86intrin.h.
#pragma once
#include <x86intrin.h>
#undef _rotr
#undef _rotl
