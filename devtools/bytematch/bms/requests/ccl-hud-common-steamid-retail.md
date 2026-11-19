# ccl-hud: Crowbar's common/steamid.cpp revision (bms-headers-r2)

`ccl-hud-common-steamid-retail.patch` makes `common/steamid.cpp` match retail client.so link 2
(0x23e5d0-0x23fbb0) and, by size, engine_srv.so (`CSteamID::SetFromString` 0x445 bytes,
`BValidExternalSteamID` 0x4c bytes there too). Retail differs from the leak and Kisak texts in:

- `SetFromString` skips leading spaces before the optional `[`;
- the account-type prefix is tested through `toupper` (`'A'`, `'G'`, `'C'`, `'g'`, `'L'`, `'T'`,
  `'U'`, `'i'`; `'g'` and `'i'` can never match after `toupper`, retail keeps those compares), except
  `'c'`, which compares the raw character;
- both two-field scans use `"%d:%d"`;
- the unprefixed 64-bit path compares against `UINT_MAX` (the leak's `UINT64_MAX` test is never true);
- `BValidExternalSteamID` has no `k_EAccountTypeAnonUser` exception.

With it, client TU 2 (ccl-hud builds the file as `game/client/bms/init_0002.cpp`, which includes
`common/steamid.cpp`) has every CSteamID function exact: SetFromStringStrict, SetFromString and the
string constructor, SetFromSteam2String, both Render overloads, BValidExternalSteamID, plus the
static initializer (only the force-included cbase.h statics).
