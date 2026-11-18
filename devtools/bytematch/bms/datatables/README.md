# Black Mesa data tables

Datamaps, SendTables, RecvTables, ServerClass/ClientClass lists, entity factories and
ConVars/ConCommands of Black Mesa build 26713286 (Linux i386), as JSON and as Valve-macro C++.
Report: `/Volumes/Storage/sco/bms-survey/lane-datatables.md`.

`./run.sh` regenerates everything in about two minutes:

1. `extract.py` loads a module into unicorn (`elfemu.py`), runs every `.init_array` entry and reads
   the resulting objects back out of memory. A second emulation pass with a write hook records, for
   every object, the initializer (source file) and sequence number that built it, and for every
   SendProp/RecvProp slot the builder function and its raw arguments.
2. `postprocess.py` names functions in stripped modules: `server.so` and `engine.so` from their
   `_srv` twins, `client.so` from server/SDK correlation.
3. `cppgen.py` writes `cpp/<module>/<source file>.cpp` (or `init_<n>_<first item>.cpp` where the
   source file is unknown), items in retail construction order.
4. `sdkdiff.py` writes `diff/`: server vs client tables, SDK 2013 MP `0d8dceea` table and datamap
   deltas, new ConVar names, and `crowbar_new_classes.md` with full field lists.

## Outputs

| path | content |
|---|---|
| `json/server_srv.json`, `client.json`, `engine.json`, `engine_srv.json` | one record per line; offsets are retail; `addr` values are module-relative |
| `json/server_vs_server_srv.json` | `server.so` vs `server_srv.so` (identical apart from two listen-server ConVars) |
| `json/naming_stats.json` | how stripped-module names were obtained |
| `cpp/<module>/` | paste-ready `BEGIN_DATADESC` / `IMPLEMENT_SERVERCLASS_ST` / `IMPLEMENT_CLIENTCLASS_DT` / `BEGIN_PREDICTION_DATA` / `LINK_ENTITY_TO_CLASS` / `ConVar` fragments |
| `diff/` | comparisons listed above |

Raw extraction output and `server.named.json` (the stripped `server.so` with twin names) are in
`/Volumes/Storage/sco/bms-survey/datatables-scratch/`.

## Record fields worth knowing

- `tu`: `init` is the `.init_array` index, `seq` the global construction order, `file` the source
  file from `_GLOBAL__sub_I_<file>` (symbol-rich modules, or mapped from the twin).
- Props: `builder.func` is the SendProp*/RecvProp* function that filled the slot and `builder.args`
  its arguments after the hidden return slot (pointers are absolute in the emulator, base
  `0x10000000`). `netvar_flags` is the CS:GO-style change-tracking field kept in offset bits 20+.
- Client names: `name_from` says where a name came from; `guess` marks a proxy name inferred only
  from the server proxy on the same prop.
- Function-local `static ConVar`s are constructed on first call, so only their symbol is listed
  (`lazy_static`).

## Layouts confirmed from the binaries

`typedescription_t` 56 bytes and `datamap_t` 24 (SDK); `RecvProp` 60 and `RecvTable` 20 (SDK);
`SendProp` 84 with a priority byte at 0x38 (CS:GO); `ConVar` 120 with value XOR'ed with `this`,
competitive min/max and a callback vector (CS:GO); `ConCommand` callbacks at 0x18/0x1c;
`ClientClass` and `ServerClass` as in the SDK.
