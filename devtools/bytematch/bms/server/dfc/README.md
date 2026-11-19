# Inline-variant harness (damage-force clamp, session 12)

Iterates on one inline function's spelling inside a preprocessed TU and ranks the variants
against retail. Copy these files to `obj_logs/dfc/` (git-ignored; paths are relative to it) and:

1. Preprocess the TU there (`g++-4.8 $(cat flags.txt) -E -o tdi2.ii ...`, flags from the
   `server_cmds.log` line without `-MMD/-o/-c`) inside a `--cpus 2` container named `sr2-dfc`.
2. Write each variant as `vNAME.txt` holding the whole inline definition (text before a `//PRE`
   line goes in front of `class CTakeDamageInfo`); `try.py` swaps it in for
   `CTakeDamageInfo::SetDamageForce` (edit the anchor for another function).
3. `run.sh NAME ...` compiles two at a time and prints exact counts plus `dist.py`'s instruction
   distance (difflib on mnemonic+operands, summed over the TU's named functions).
4. `feat.sh OBJ` prints the branch/ret sequence of `Init`'s clamp for a quick layout check;
   `pdump.sh` / `rdump.sh NAME PASS FUNCREGEX` give `profile_estimate` and RTL dumps.

Finding: GCC 4.8 gives float `==`/`!=` no branch prediction, so the layout follows the early-return
heuristic (edges that jump to the block holding the function's `return` are predicted not taken)
and, at 50/50, the original block order. Predictions are recomputed in the caller when the inline
is early-inlined, so measure in the callers, not in the inline's own dump.
