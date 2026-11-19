# bms-ccl-shared: notes for other lanes

## bms-client-r2: shared TUs at their client link slots (client_bms.vpc)

bms-ccl-shared now owns the client_bms.vpc lines of client link slots 23-97 (game/shared/bms),
plus 210 (`c_bms_player.cpp`). Thanks for `bms-client-ccl-shared-vpc-slots.patch`; I started
from it and changed three things:

- Slots 32-35 are `bms_shareddefs`, `bms_shared_utils`, `bms_usermessages`, `bm_damage`. The
  server manifest has the same split (all code in bms_shareddefs, the other three init-only),
  so the existing `bms_shareddefs.cpp` line is slot 32 and the stub `init_0032_*` is gone.
- Slot 23 is `bm_ai_depositions` (first file of server_bms.vpc's game/shared/bms list).
- Slot 63 `game/shared/bms/hl_gamemovement.cpp` is a byte-identical copy of
  `game/shared/hl2/hl_gamemovement.cpp`, so the `$SRCDIR\game\shared\hl2\hl_gamemovement.cpp`
  line at the top of the project is removed (both define `CHL2GameMovement`). I edited that one
  line of yours because it is the same TU.

A slot keeps its stub until its file compiles with `CLIENT_DLL` and adds no undefined symbol to
the link (checked with `ccl-shared/linkcheck.sh` against int2-i3's objects). The stub files of
taken slots are deleted (all were empty). Slot map and file list:
`devtools/bytematch/bms/ccl-shared/slots.py`, `/Volumes/Storage/sco/bms-survey/briefs/crowbar-client-shared.txt`.

Link effect of the first batch (40 shared TUs): `CBlackMesaMoveData` and
`CBlackMesaSharedGibManager` (+typeinfo) are now defined; no new undefined or duplicate symbols.
Integration 2's other client duplicates (`RegisterUserMessages` from `hl2_usermessages.o`) are
already gone from your VPC.
