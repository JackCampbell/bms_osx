# server_srv.so manifest summary

Build 26713286. 31869 of 31869 functions placed in 831 translation units; 31850 paired with stripped server.so.

| class | files | functions | bytes |
|---|---:|---:|---:|
| sdk-unchanged | 352 | 12946 | 4106437 |
| sdk-modified | 139 | 7849 | 2436337 |
| sdk-relocated | 7 | 283 | 117345 |
| crowbar-new | 333 | 10723 | 3619602 |
| runtime | 1 | 68 | 18354 |
| sdk-removed | 135 | 0 | 0 |

Code match of SDK files against the scout g++-4.8 reference objects (same-name functions):

| class | identical | same-shape | mostly-identical | bodies-differ | no reference |
|---|---:|---:|---:|---:|---:|
| sdk-unchanged | 67 | 43 | 98 | 114 | 30 |
| sdk-modified | 5 | 5 | 41 | 84 | 4 |

## Per directory

| directory | files | unchanged | modified | relocated | crowbar-new | functions | bytes |
|---|---:|---:|---:|---:|---:|---:|---:|
| game/server | 318 | 231 | 82 | 0 | 5 | 13917 | 4421961 |
| game/server/bms | 247 | 0 | 0 | 6 | 241 | 8319 | 2932181 |
| game/shared | 84 | 49 | 32 | 0 | 3 | 3087 | 948851 |
| game/shared/bms | 76 | 0 | 0 | 1 | 75 | 2197 | 587273 |
| game/server/hl2 | 15 | 13 | 2 | 0 | 0 | 863 | 323150 |
| tier1 (libtier1.a) | 23 | 13 | 8 | 0 | 2 | 810 | 233594 |
| public | 18 | 15 | 2 | 0 | 1 | 485 | 195000 |
| game/server/NextBot | 10 | 8 | 2 | 0 | 0 | 424 | 152904 |
| game/shared (libchoreoobjects.a) | 4 | 4 | 0 | 0 | 0 | 480 | 123064 |
| mathlib (libmathlib.a) | 7 | 6 | 1 | 0 | 0 | 313 | 101232 |
| dmxloader (libdmxloader.a) | 5 | 1 | 4 | 0 | 0 | 234 | 92320 |
| particles (libparticles.a) | 2 | 1 | 1 | 0 | 0 | 208 | 60899 |
| game/server/NextBot/Path | 3 | 2 | 1 | 0 | 0 | 42 | 45236 |
| game/server/bms/coop | 6 | 0 | 0 | 0 | 6 | 97 | 25310 |
| game/server/NextBot/Player | 3 | 3 | 0 | 0 | 0 | 98 | 23743 |
| game/server/NextBot/NavMeshEntities | 1 | 1 | 0 | 0 | 0 | 22 | 3280 |
| common | 2 | 0 | 2 | 0 | 0 | 117 | 2592 |
| public/keyframe | 1 | 1 | 0 | 0 | 0 | 35 | 2578 |
| public/materialsystem (libtier2.a) | 1 | 1 | 0 | 0 | 0 | 18 | 1656 |
| public/haptics | 1 | 1 | 0 | 0 | 0 | 8 | 1379 |
| public/tier0 | 1 | 0 | 1 | 0 | 0 | 15 | 810 |
| tier2 (libtier2.a) | 2 | 2 | 0 | 0 | 0 | 9 | 639 |
| tier3 (libtier3.a) | 1 | 0 | 1 | 0 | 0 | 3 | 69 |
