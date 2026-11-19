# tier-r3 note for bms-server-r2: CCollisionEvent and g_PostSimulationQueue (no header change)

Question (coordinator, from bms-server-r2 bebe5b23): `CCollisionEvent::FrameUpdate` and
`ShouldFreezeContacts` differ only by inlined `g_PostSimulationQueue` code; does tier0's
`tslist.h` / tier1's `callqueue.h` differ from retail's?

Answer: no. Nothing to change in `public/tier0/` or `public/tier1/`.

- `public/tier1/callqueue.h` equals CS:GO's (Kisak-Strike 9cec48ae) apart from CS:GO-only members
  (`ParallelCallQueued`, `ExecuteWrapper`, the `vstdlib/jobthread.h` include, `ICallQueue::QueueFunctor`
  without `RetAddRef`) and `CFunctor *pFunctor = NULL;` in `CallQueued`.
- `public/tier0/tslist.h` equals CS:GO's apart from the allocator's name
  (`MemAlloc_AllocAligned( size, align, file, line )` vs CS:GO's `MemAlloc_AllocAlignedFileLine`,
  same inline code) and CS:GO's 128-bit helpers, which i386 doesn't use.
- Retail server_srv keeps the split-out part of `CCallQueueT<CTSQueue<CFunctor*,false>>::CallQueued()`
  out of line (`.part.175.constprop.193`, 0xa18a20, **671 B**). bms-server-r2's `obj_s14base/physics.o`
  has the same clone at the same 671 B (`.part.165.constprop.186`). The queue code itself is identical;
  the clone numbers say retail's physics.cpp creates 10 more clones before it.

What differs is inlining inside `physics.cpp` (bms-server-r2's file):

- `FrameUpdate` (retail 0xa1b1b0, 1,876 B; ours 548 B): retail inlines `UpdateFrictionSounds`
  (`CSoundEnvelopeController::GetController`), `UpdateFluidEvents`, `UpdateRemoveObjects`
  (`UTIL_Remove`), `FlushQueuedOperations` and at least one full `CallQueued`
  (`ThreadInterlockedAssignIf64`, `g_pMemAlloc` with `public/tier0/tslist.h` for the dummy node).
  Ours calls the `CallQueued` part twice and keeps those `CCollisionEvent` helpers out of line. That's
  the TU's inline order (see COMMON.md on `inline-unit-growth` and stubs in the TU), not header text.
- `ShouldFreezeContacts` (retail 0xa21560, 614 B; ours 93 B, the SDK text) is Crowbar code with no
  queue code in it: for each object in `pObjectList`, when the friction-error tick check fires, it
  calls `GetGameData` (vtable +0x48), checks `[entity+0x1f4] - 1 <= 2` and `PropIsGib`, then either
  `RandomInt( 0, 1 )`/`m_takedamage` tests, `FindMaxContact( pObject, mass * k, ... )`,
  `CTakeDamageInfo( pOther, pOther, force, contactPos, (float)( [entity+0xf8] + 1 ), 1 /* DMG_CRUSH */, 0, NULL )`
  (damage is the entity's health field plus one) and
  `PhysCallbackDamage`, or `g_Collisions.AddRemoveObject` / `UTIL_Remove`; it stores
  `gpGlobals->tickcount` and returns 1 after the loop. Disassembly: `tier/tdiff.py` on server_srv
  0xa21560.
