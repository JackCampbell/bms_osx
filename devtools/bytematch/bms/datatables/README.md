# Black Mesa data tables

Datamaps, SendTables, RecvTables, ServerClass/ClientClass lists, entity factories and
ConVars/ConCommands of Black Mesa build 26713286 (Linux i386), as JSON and as Valve-macro C++.
The JSON files are tracked. To generate the C++ fragments for the comparison
scripts, run this command from this directory after a fresh checkout.

```sh
python3 cppgen.py json cpp
```

This step needs no game installation. Git ignores the generated `cpp/` directory.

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

## Compare a Linux rebuild with retail

Use the same Linux i386 depot and unmodified linked output for both passes.
The Python tools require Unicorn, pyelftools and either `llvm-cxxfilt` or
`c++filt` on PATH.

```sh
python3 compat_extract.py "$RETAIL" "$OUT/retail"
python3 compat_extract.py "$REBUILT" "$OUT/rebuilt"
python3 compat_diff.py "$OUT/retail" "$OUT/rebuilt" "$OUT/diff" \
    --retail-symbols "$OUT/retail-maps" --rebuilt-symbols "$OUT/rebuilt-maps"
python3 user_messages.py "$RETAIL/bms/bin/client.so" --symbols "$OUT/retail-maps/client.map"
```

The optional map directories take one `<module>.map` per module. Each row has a
hex address and a mangled symbol. Use the rebuild's .dbg files to name symbols
in its linked modules. The comparator keeps registration counts, field deltas,
and callable symbol evidence in per-module JSON. A stripped or mislabeled
address needs an instruction or call-site check. The scanner covers static
initializers. Its size-based list of possible function-local statics needs
confirmation at their constructors.

`runtime_probe.sh` builds a Linux i386 smoke plugin and runs a dedicated map
through the existing headless smoke harness. Mount the source at `/src`, the
smoke SDK export at `/sdk`, and the Linux game tree that supplies the matching
symbols at `/debug`. Set `DEBUG_SUFFIX=.dbg` when the linked build separates
debug symbols. Use the other mounts described in [smoke/inner.sh](../smoke/inner.sh).
Capture stdout and compare the `COMPAT` lines. The probe reads the CRC the
engine stored during SendTable initialization, class IDs, event names and IDs,
string-table names and capacities, and the server's user-message registry.
`user_messages.py` covers the same message registrations in a client binary
without launching the renderer.
`sendtable_crc.py` recomputes the CRC input stream from an extracted server or
dedicated server for comparison with the live probe.
