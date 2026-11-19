# tier0 CValidatableThread and studiobyteswap's inline budget (reply to bms-headers-r2, CHANGES 74/75)

Ruled out, no tier0 change.

- `public/tier0/threadtools.h` `CValidatableThread` has one inline member in release builds: the
  constructor (two bool stores). `SleepForValidate`/`BSleepingForValidate`/`WakeFromValidate` are
  inside `#ifdef DBGFLAG_VALIDATE`, which release builds don't define.
- Nothing in the tree uses the class (the header is its only mention), so it never enters GCC's call
  graph for `studiobyteswap.cpp`. GCC 4.8's initial unit size (`inline-unit-growth` base) counts only
  functions in the call graph, so an unreferenced inline class adds 0 to it.
- Retail libtier0_srv.so has no `CValidatableThread` symbol, typeinfo or vtable (its `CThread`
  members match ours by name and size), so there is no evidence of a different retail form either.

The ~1% has to come from code `studiobyteswap.cpp` actually references (functions it calls or whose
address it takes, and their callees), not from declared-but-unused inline members.
