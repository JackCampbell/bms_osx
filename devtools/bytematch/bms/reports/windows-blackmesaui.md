# BlackMesaUI on Win32, build 26713286

A clean build reduced raw code differences by 16,245 bytes against the control at `4649fa491`. The DLL still differs from depot 362894. This comparison covers one DLL and leaves the complete ledgers unchanged.

| Link | Whole file | .text | .rdata | .data | .reloc |
|---|---:|---:|---:|---:|---:|
| Serial control | 182,916 | 108,850 | 51,585 | 1,076 | 10,488 |
| Object order only | 182,889 | 108,293 | 52,272 | 797 | 10,520 |
| Object and Qt library order | 182,855 | 108,258 | 52,273 | 797 | 10,520 |
| Both orders and identical COMDAT folding | 185,612 | 105,922 | 51,936 | unrecorded | unrecorded |
| Final incremental and clean links | 162,285 | 92,605 | 46,919 | 774 | 9,647 |

The first four rows use the same 12 objects. The control reproduced the ledger's code and read-only differences. Its PDB ID and build time differ from the earlier run. The two final links agree byte for byte with each other in code, writable data and relocations.

## What changed

The [builder](../win9/blackmesaui.py) follows the order of the project functions in the survey map, then links the resource object and four moc objects. Qt resource registration and cleanup both use format 2. Folding the duplicate standard library destructors placed CreateInterface at RVA `0x1710`. The Qt and ANGLE import libraries precede the CRT, which brings in kernel32. The DLL order matches retail. Retail and the rebuild import the same 521 DLL and symbol pairs, including six EGL ordinals. Of those, 225 occupy different slots, split between Qt5Core (134), Qt5Gui (69) and Qt5Quick (22). All 511 non-kernel32 imports resolved against the depot.

The Win32 source sends Qt diagnostics to the debugger and uses Latin-1 for the debug and stdout copies. It selects Qt's AlwaysActivateWindow policy when creating the application. The renderer keeps the D3D handle separate from the GL texture name, caches the context's EGL display and configuration, sets the texture filters and releases the bound image before destroying the surface. It retains the failed-import and bind checks. An earlier 86,700-byte trial assumed the framebuffer name was valid after allocation. I kept checks for both GL names and cleanup on failure. Disabling /Gw and /Zc:inline on the renderer in another trial increased the code differences from 92,731 to 93,266.

The [matcher](../win/winmatch.py) found 72,802 of 95,380 rebuilt function bytes, up from 69,433 of 93,623. Strict matches increased from 50 to 56. The count of separately reported functions fell from 405/457 to 403/441. Of the original 405 matches, 388 still match by name. For the other 17 I looked up each decorated symbol in the new link map and verified that the PDB reports a matching function of the original size at the same address. The previous one-byte strict QHash deleteNode2 match shares RVA `0x3e50` with updateSimpleProperties. The other 49 strict names remain. The new strict matches include the message handler, renderer cleanup, network reply constructor, bytesAvailable, createRequest and requestPixmap.

The external framebuffer setup, rendering, instance construction, image loading and several engine client methods still differ. Retail's code virtual size is `0x1b91a`. The rebuild's is `0x1b90a`. The generated resource data, import locations, build metadata and retail's 10,344-byte certificate table also affect the raw comparison.

## SHA-256

| Image | Whole file | Raw .text |
|---|---|---|
| Retail | `7e93bbb91ca63c10963e441fe41d2b8ec9afbbd9ff9b6d37c6b318867c839317` | `fda9f0dbf8b493addf3f4fd1a56ec695d9d38f9b3dae88317ba3ede58df036c8` |
| Control | `4bb6f6e0736d8f6ffef8526cd752f6876eec89d91c79a80fc48f3c2d7854fb2d` | `c32535b9f85653108d2ca920dbc4f3d11e640112f6bb3a0ac2a095a174c90f45` |
| Incremental | `27908a73622f9300b9de0368b3cf161bc4f4fbbf7828d36ecdd80dd68a9e469b` | `170df995d8785a419a89b146a98088ee2325fef856887c2c6edd6c3f5b949750` |
| Clean | `51002b3fe8638eaa4af688931f26f2277d7989b4abd1cf1e985b1248eec5401e` | `170df995d8785a419a89b146a98088ee2325fef856887c2c6edd6c3f5b949750` |

## Reproduction

Use the cached VS2013 Update 5, SDK 7.1A, null-graphics Wine template, Qt 5.9.9 headers and moc sources, Qt 5 rcc, LLVM and the local survey map. Run in Bash from the repository root. The [probe](../win9/probe_blackmesaui.py) snapshots the sources at prepare time. Each invocation releases the shared slot before the next step. The link and check commands return 1 while the raw files differ. Check for the import verification output to distinguish this from a build failure.

```bash
slot=/tmp/bms-build-slot.4TT41yoz/run-win
B=devtools/bytematch/bms
D=$(mktemp -d /tmp/bms-qt.XXXXXXXX)
P="$B/win9/probe_blackmesaui.py"
for step in prepare {0..11}; do
  "$slot" env TMPDIR="$D" python3 -B -u "$P" "$D" "$step" || exit 1
done
"$slot" env TMPDIR="$D" python3 -B -u "$P" "$D" link
R=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362894/26713286/bin/BlackMesaUI.dll
M=/Volumes/Storage/sco/bms-survey/symbols/out/26713286/BlackMesaUI.win.map.w2e
O="$D/src/blackmesaui/Release/BlackMesaUI.dll"
"$slot" python3 -B "$B/win/winmatch.py" "$R" "$O" --map "$M" --json "$D/ui.json"
"$slot" shasum -a 256 "$R" "$O"
for suite in win win9; do
  "$slot" python3 -B -m unittest discover -s "$B/$suite" -p 'test_*.py'
done
```

All 46 tests passed. I compared preprocessed tokens in the six changed C++ files against `4649fa491` with unrelated includes and line directives omitted. They matched for Win64, Darwin and 32-bit Scout. I did not rebuild those platforms, Speex or the rest of the inventory. The game and GUI were not run, so ANGLE rendering, Qt activation and diagnostic output still need runtime verification.
