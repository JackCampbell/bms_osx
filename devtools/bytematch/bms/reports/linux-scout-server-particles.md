# Scout game server particle offsets

[Two changes in the PIC particle archive](../../../../particles/particles.cpp) bring the game server's `.text` to retail's 10,542,824 bytes. The last 339 paired starts now agree with retail. They cover 98,121 bytes. All 31,191 earlier pairs retained their offsets, including every previously aligned start. The server still differs from retail.

| Server link | Excess code | Differing code bytes | Differing file bytes | Aligned differences | Starts at the same offset | Median absolute displacement |
|---|---:|---:|---:|---:|---:|---:|
| [Control at `999853843`](linux-scout-server-trains.md) | 16 | 8,350,675 | 13,520,551 | 782,421 | 5,842 | 1,136 |
| Particle archive rebuilt | 0 | 8,256,439 | 13,523,393 | 786,304 | 6,181 | 1,136 |

## The final 339 starts

The control puts `CopyParticleAttributes` after `SetDormant`. The retail game server and client put it before `CParticleSystemDictionary::NameCount`. The [same method body](../../../../particles/particle_attribute_copy.inc) occupies 226 bytes and the next function starts 240 bytes later. Moving it accounts for one outlier 21,680 bytes late and a run of 20 starts 240 bytes early.

The four-argument `CParticleCollection::operator new` at retail `0xbf3350` now calls `MemAlloc_AllocAlignedFileLine`. Its body shrank from 84 to 79 bytes. The next start is 16 bytes earlier. Together these corrections move the following 59 starts forward 224 bytes and the last 259 back 16 bytes. Within all 339 paired bodies, raw differences fell from 93,438 to 1,139 and differences after alignment fell from 2,057 to 1,139.

Inlining both four-argument allocation helpers early in this object reproduced the cleanup calls with GCC 4.8. Inlining only the file and line helper changed the 2,054-byte particle definition destructor to 2,038 bytes. Changing the unit growth limit alone also changed which vector cleanup calls GCC inlined. The selected build preserves both destructor names and their code. The allocator is the only one of 243 object functions whose masked body changed.

## Tradeoffs

The code comparison starts at each file's own `.text` section. The file comparison starts at byte zero. Retail's code begins 80 bytes later in the file. At identical file positions within retail's `.text` range, differences fell by only 497 bytes. Within its `.rodata` range, differences rose by 3,621 bytes. The net increase over the file is 2,842 bytes. The aligned comparison includes addresses and unequal tails. Before the particle object, paired starts stayed fixed but aligned differences rose by 4,801 bytes.

The client shares this archive. Against the [retained DMX client](linux-scout-dmx.md), excess code fell from 17,616 to 17,600 bytes. Differing code bytes rose by 714 to 7,549,007. Differing file bytes fell by 1,402 to 11,638,619. Aligned differences fell from 678,668 to 675,870. All 8,856 identical client pairs stayed identical and two more matched.

## Earlier trials

The 1,575 pairs 2,032 bytes early remain at that displacement. The first starts at retail `0x43c450`. I excluded the following trials from the link.

* At 29 percent unit growth, raising `large-unit-insns` from 12526 to 12546 in `physics_main_shared.cpp` inlined another `CVProfile::EnterScope` in `PhysicsSimulate`. The body grew from 1,922 to 1,996 bytes. At 12560 it reached 2,128 against retail's 2,264. At 12575 four other functions lost exact matches.
* The character methods appear in a different order, but the sustained change from 2,160 to 1,984 bytes early comes from a separate 174-byte `CountCharacters` body. Declaring it inline removed 176 bytes after alignment. The virtual methods still preceded the character accessors and the two temporary stack slots in `LoadCharacterFile` were reversed. Removing this body alone would widen the deficit.
* In `ai_networkmanager.cpp`, 26 percent growth and a limit of 12255 recovered `LoadNetworkGraph`. The overlay grew to 5,882 bytes against retail's 5,886. The object gained 320 bytes after alignment. Trials in the colleague code changed cleanup calls and emitted extra helpers. I found no matching reduction that preserved all later starts.

## Verification

The linked comparison kept the same 31,526 name pairs and four shape pairs. All 8,044 byte-identical pairs stayed identical. `ClipPolyToPlane_Precise`, `MoveParticle` and `ApplyKillList` now match byte for byte. No paired start before retail `0xbf2b10` moved, including the runs at `0x827a00` and `0xb60d90`. All 818 initializer offsets within `.text` match retail. The initializer names match the dedicated server. Dependencies and PLT entries stayed the same.

The 787 server objects kept all 31,313 exact names covering 9,453,550 bytes and all 31,330 search hits. The checker reported zero target or literal warnings. I rechecked the 12 aliases and 110 branches. The separate comparison of equal-size linked bodies found the same nine unpaired pointer candidates at `0xb72f74`. Their values did not change.

The archive member has a separate score. Against the game server, exact names rose from 220 to 221 of 225. Against the client and dedicated server, they rose from 241 to 242 of 243 each. Each search still found the same 242 of 243 bodies. The allocator was the only new exact name. Its two references are to `g_pMemAlloc` and `__x86.get_pc_thunk.bx`. I decoded the unnamed branch in the retail game server and client and checked the four-byte thunk against the dedicated server and both private links.

The archive comparison against the game server still reports three target warnings and no literal warnings. Two calls refer to the `CSheet` destructor and one to the `CMaterialReference` destructor. I checked each call in both links and retail. The D1 and D2 names share a destination for each class. The maps and scores retain the warnings.

## Reproduction

Use the [private link procedure](linux-scout-server-activity.md#reproduction) with the link at `999853843` and depot 362892, build 26713286. The server SHA-256 prefixes are `65c4ddb36ba1` for the control, `090a2a400a20` for this link and `995495486128` for retail.

1. Compile `particles.cpp` with the logged Scout GCC 4.8 release arguments. Without the [PIC object flag](../linux/tu_flags.mk), the current source reproduced every non-debug section of the retained object. Check the generated makefile's dry run and compile again with `-DBMS_SCOUT_PARTICLES`.
2. Replace only `particles.o` in a private copy of `lib/public/linux32/particles.a` with `ar rs`. Check the ten-member order and the other nine members' contents. Mount this copy read-only at the original archive path for the server and client links. Keep all link arguments in order. Run gendbg and strip, then check the debug links and compare the code in the stripped modules with their companions.
3. Run [linked_gaps.py](../linux/linked_gaps.py) with the same retail maps and join pairs by retail start. Compare the 787 objects with [fnmatch_named.py](../linux/fnmatch_named.py) and the new server debug companion via `--linked`. Check the old and new particle objects separately against each retail module. Compare exact names and search results independently.

All 27 Linux comparison tests passed. Each substantial job ran in the shared slot with one compiler or linker at a time and Docker `--cpus=0.65`. I ran no full build or game and left the full ledgers unchanged.
