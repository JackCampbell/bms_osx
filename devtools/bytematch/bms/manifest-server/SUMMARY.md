# server_srv.so manifest summary

Build 26713286. 31869 of 31869 functions placed in 831 translation units; 31850 paired with stripped server.so.

| class | files | functions | bytes |
|---|---:|---:|---:|
| sdk-unchanged | 353 | 12957 | 4091130 |
| sdk-modified | 138 | 7749 | 2467981 |
| sdk-relocated | 7 | 286 | 117940 |
| crowbar-new | 333 | 10809 | 3602670 |
| runtime | 1 | 68 | 18354 |
| sdk-removed | 135 | 0 | 0 |

Code match of SDK files against the scout g++-4.8 reference objects (same-name functions):

| class | identical | same-shape | mostly-identical | bodies-differ | no reference |
|---|---:|---:|---:|---:|---:|
| sdk-unchanged | 68 | 43 | 98 | 114 | 30 |
| sdk-modified | 4 | 5 | 41 | 84 | 4 |

## Per directory

| directory | files | unchanged | modified | relocated | crowbar-new | functions | bytes |
|---|---:|---:|---:|---:|---:|---:|---:|
| game/server | 318 | 231 | 82 | 0 | 5 | 13917 | 4421961 |
| game/server/bms | 247 | 0 | 0 | 6 | 241 | 8421 | 2933721 |
| game/shared | 84 | 50 | 31 | 0 | 3 | 3088 | 965435 |
| game/shared/bms | 76 | 0 | 0 | 1 | 75 | 2196 | 570689 |
| game/server/hl2 | 15 | 13 | 2 | 0 | 0 | 863 | 323150 |
| tier1 (libtier1.a) | 23 | 13 | 8 | 0 | 2 | 810 | 233594 |
| public | 18 | 14 | 3 | 0 | 1 | 487 | 195107 |
| game/server/NextBot | 10 | 9 | 1 | 0 | 0 | 423 | 152829 |
| game/shared (libchoreoobjects.a) | 4 | 4 | 0 | 0 | 0 | 480 | 123064 |
| mathlib (libmathlib.a) | 7 | 6 | 1 | 0 | 0 | 313 | 101232 |
| dmxloader (libdmxloader.a) | 5 | 1 | 4 | 0 | 0 | 234 | 92320 |
| particles (libparticles.a) | 2 | 1 | 1 | 0 | 0 | 208 | 60899 |
| game/server/NextBot/Path | 3 | 2 | 1 | 0 | 0 | 44 | 45280 |
| game/server/bms/coop | 6 | 0 | 0 | 0 | 6 | 101 | 25450 |
| game/server/NextBot/Player | 3 | 2 | 1 | 0 | 0 | 97 | 23774 |
| game/server/NextBot/NavMeshEntities | 1 | 1 | 0 | 0 | 0 | 22 | 3280 |
| public/keyframe | 1 | 1 | 0 | 0 | 0 | 35 | 2578 |
| public/materialsystem (libtier2.a) | 1 | 1 | 0 | 0 | 0 | 18 | 1656 |
| public/haptics | 1 | 1 | 0 | 0 | 0 | 8 | 1379 |
| common | 2 | 1 | 1 | 0 | 0 | 11 | 912 |
| public/tier0 | 1 | 0 | 1 | 0 | 0 | 13 | 703 |
| tier2 (libtier2.a) | 2 | 2 | 0 | 0 | 0 | 9 | 639 |
| tier3 (libtier3.a) | 1 | 0 | 1 | 0 | 0 | 3 | 69 |
