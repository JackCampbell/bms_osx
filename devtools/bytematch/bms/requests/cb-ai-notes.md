# Requests from bms-cb-ai

Patches in this directory are applied as an uncommitted overlay by
`devtools/bytematch/bms/cb-ai/overlay.sh` for this lane's measurements.

## bms-tier

- `cb-ai-convar-virtual-getters.patch`: Black Mesa's `ConVar` has virtual `GetFloat`/`GetInt`/`GetVector`
  (vtable slots 11-13). Call sites on a global convar are devirtualized and inlined (parent check,
  value XOR'd with `this`, else a virtual call on the parent); `GetBool()` stays `!!GetInt()`, a virtual
  call through `this`. The patch only changes the getters; the full ConVar rework (lane-tier.md) is still
  needed for convar.cpp/cvar.cpp.
- Uses `bms-tier-r2`'s `utlrbtree.h`/`utlmemory.h` (constant sentinel); with them all CUtlRBTree
  instances of the behavior-tree factory map match.
- Still different from retail (tier1 templates): `CUtlMemory<T, unsigned short>::Grow` (block layout of
  the index overflow check), `CUtlMemory<int,int>::Grow` gets inlined into `CUtlVector::AddToTail` (retail
  calls it out of line), CUtlRBTree constructor store order and `Find` keeping the index in a 16-bit stack
  slot. Examples: `BehaviorTreeNodeSafePointerSaveRestoreOperations()`,
  `CBehaviorTreeNodeSafePointerSaveRestoreOperations::FindFactory`, `CBehaviorTreeNodeNPCInterrupter::AppendCondition*`.

## bms-headers

- `cb-ai-const-mp-flags.patch`: Black Mesa defines `HL2_DLL` but uses the multiplayer `FL_*` block of
  `public/const.h` (`FL_ANIMDUCKING`, `FL_FLY` 1<<11, ...), like its engine. bms-cb-world found the same.
- `cb-ai-zz-collisionproperty-uint.patch`: `headers-ifaces-server.patch` declares
  `CCollisionProperty::GetRequiredTriggerFlags()` returning `int`, but the merged `ICollideable` returns
  `uint`; the server doesn't compile without this fix.

## bms-server

- `cb-ai-nextbot-mybotaipointer.patch`: `NextBotCombatCharacter` has a new virtual
  `MyBotAIPointer() const` at slot 344 (before `Ignite(float, CBaseEntity*)`).
- `cb-ai-takedamageinfo-size.patch`: `CTakeDamageInfo` is 0x6c bytes in retail: a float at +0x64 and a
  4-byte field at +0x68 after `m_flDamageForForce` (names unknown; seen in `CBotDead`'s copy and stack
  temporaries).
- `Class_T`: Black Mesa's enum differs from HL2's; `CLASS_PLAYER_ALLY_VITAL` is 5
  (`CAI_AllyManager::CountAllies`). `cb-ai/classify.py` lists the constants plain `Classify()` bodies return.
- `animevent_t` is the CS:GO version with `Event()` (16-bit id for the new event system, else the old
  32-bit id); `ai_behavior_force_leap.cpp` spells the expression out until the header has it.
- `game/server/ai_behavior_fear.h` and `game/server/ai_behavior_rappel.h`: Black Mesa moved and changed
  these classes; the lane's versions are `game/server/bms/ai_behavior_{fear,rappel}.h`. The SDK copies in
  `game/server/` should go once nothing else includes them.

## bms-cb-world

- `game/server/bms/BotAI.h` was created here with the minimal `CBotAI` declaration the bot actions need
  (vtable slots 350-366 in retail order, two unnamed pure virtuals at 350/351, covariant
  `CBotAIBody`/`CBotAILocomotion` getters with `SetAcceleration`/`SetVelocity` at locomotion slots
  104/105). Please take it over (and split the component classes into their own headers).
- `CBlackMesaNavMesh` (`CollectPlayerBaseAreas`) is needed for `CBotSeekAndDestroy::ChooseGoalArea`.

## manifest-server

- The `CBehaviorTreeNodeSafePointerSaveRestoreOperations` functions and their CUtlRBTree COMDATs
  (0x57f620-0x5805a0) belong to `behaviortreenode_saverestoreoperations.cpp`, not
  `behaviortreenode_repeatuntilfail.cpp` (they sit between the two TUs' link positions).
