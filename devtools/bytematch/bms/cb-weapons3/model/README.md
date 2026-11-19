# Source-variant sweeps (`sweep.py`, `srcxf.py`)

Mechanical source-shape search for near-miss functions. For one function it writes a whole-file copy of the
TU per candidate edit, compiles every copy with the module's real command line in one container, and
scores each object against the retail binary. The edits are the source forms that lanes found to change
GCC 4.8's output without changing meaning (nested `if`s, operand order, `x++` vs `x = x + 1`, `MAX` vs
`Max()`, early returns, `break` vs `return`, local hoisting, statement order, ...). Any lane can run it on its
own TUs: it needs only the source file, the retail mangled name and the compile command.

## Quick start

```sh
cd <your worktree>
PY=devtools/bytematch/.venv-bms/bin/python
SW=devtools/bytematch/bms/cb-weapons3/model/sweep.py

# list the edit sites without compiling
python3 devtools/bytematch/bms/cb-weapons3/model/srcxf.py game/server/bms/prop_soda.cpp \
    _ZN10CProp_Soda11OnTryPickUpEP11CBaseEntity [-t nest,ret] [--show ret.early]

# sweep one function (server module, this lane's command line)
$PY $SW game/server/bms/prop_soda.cpp _ZN10CProp_Soda11OnTryPickUpEP11CBaseEntity

# sweep many: one job per line '<src.cpp> <mangled>[,<mangled>...] [method-spec]'
$PY $SW --list misses.lst --log sweep.log

# write a winning variant into the source (labels from the sweep output)
$PY $SW game/server/bms/prop_soda.cpp _ZN10CProp_Soda11OnTryPickUpEP11CBaseEntity --apply nest:52.1,order:60
```

Another module or lane: pass its compile command and retail module.

```sh
SWEEP_LANE=ccl-hud \
SWEEP_CMD=path/to/client_compile_cmd.txt \
SWEEP_RETAIL=/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/client.so \
$PY $SW --map /Volumes/Storage/sco/bms-survey/symbols/out/26713286/client.lnx.retail.map.r3 \
    game/client/bms/hud_foo.cpp _ZN8CHudFoo5PaintEv
```

- The compile command file is one line with `@SRC@` and `@OBJ@` where the source and object paths go
  (container paths under `/workspace/src`); `cb-weapons3/compile_cmd.txt` is the server one. Take yours from
  your module's makefile or from `make -n`. `-gdwarf-4 -g2` and `-fvar-tracking-assignments` are dropped (no
  codegen change, faster). `-iquote <dir of the original source>` is added so the copies find local headers.
- Each copy starts with `#line 1 "/workspace/src/<original path>"`, and every edit that changes the line
  count is followed by a `#line` directive, so `__FILE__`, `__LINE__` and Assert constants stay those of the
  real file. The unmodified copy (`0`) therefore reproduces the real object; if its numbers differ from
  your object, the command line is wrong.
- Retail names come from the module's symbol table (the `_srv` modules have full symbols). For stripped
  modules add `--map` (`ADDR NAME SIZE` files, as for the matcher's `--retail-map`).
- Containers: one `docker run --rm --cpus 2` per round, named `bms-<lane>-sweep-<pid>` (`--lane` /
  `SWEEP_LANE`); `JOBS` compiles run inside it (default 3), `CPUS` defaults to the coordinator's cap of 2.
  Run one sweep at a time per lane.
- Output: `<tree>/obj_logs/sweep/<tu>__<method>/v_<label>.{cpp,o,err}` (git-ignored; `--out` to move it, it must
  stay inside the tree because the tree is what gets mounted).

## Reading the output

```
== animated_follower.cpp _ZN17CAnimatedFollower22AttachAnimatedFollowerEP14CBaseAnimating (...): lines 75-130, 20 sites, 24 variants
   (unmodified copy: 117 functions of the TU exact)
   hoist.decl:118                        132  132/2988
   hoist.decl:109                        133  133/2988
   0                                     144  144/2988
   swapcmp:81.0<=                        144  144/2988
   hoist.getref:86.GetAbsOrigin          175  175/2908
   hoist.ref:100                      FAIL  .../animated_follower.cpp:100:62: error: invalid initialization of reference ...
   best hoist.decl:118: 144 -> 132 diff lines (124 s)
```

- Second column: differing symbolic instruction lines summed over the targets (internal branch targets
  blanked, calls and GOT operands by name). Then per target `diff/our size`, `=` when byte-exact.
  The count is a search heuristic, not proof: a variant can lower it by reshuffling cold blocks while
  moving away from retail's source (check the winning edit against retail's instruction order).
- `+N` / `-N(names)`: functions of the whole TU that became exact / stopped being exact compared with the
  unmodified copy. A variant with a loss never counts as improving.
- `ALL.<family>`: every non-overlapping site of that family at once.
- `-- combined`: the improving single edits stacked best first (one extra compile round, up to six stacks).
- `WINNER`: every target exact and nothing lost. Apply it, rebuild the real TU and re-measure before
  committing; the model can't see effects on other TUs (headers are never edited).
- `--iterate N`: hill climbing. The best improving variant (no TU function lost) is applied and the sweep runs
  again on the edited text, up to N more rounds, until nothing improves or the targets are exact. Sites are
  regenerated each round; `#line` numbering stays that of the original file throughout. Every job that
  accepted an edit writes `best.cpp` and `best.diff` (unified diff against the real source, `patch -p1`)
  to its job directory.

## Transform families (`-t`)

| family | edit (one site per variant) |
|---|---|
| `nest` | `if ( A && B )` -> `if ( A )` / `if ( B )` at each top-level `&&` (no `else` after it); two unbraced nested `if`s -> one `&&` |
| `swapcmp` | compare operand swap: `a == b` -> `b == a`, `a < b` -> `b > a`, ... (both operands postfix expressions) |
| `swapar` | commutative arithmetic operand swap: `a + b`, `a * b`, `&`, `\|`, `^` (precedence-checked) |
| `incr` | `x++;` / `++x;` / `x += e;` <-> `x = x + e;` (any arithmetic op; network vars behave differently) |
| `fn` | per call: `MAX` <-> `Max`, `MIN` <-> `Min`, `clamp` <-> `Clamp`, `fabs`/`sqrt`/`floor`/`ceil`/`sin`/`cos`/`atan2`/`pow` <-> the `f` versions |
| `ret` | `return c ? x : y;` <-> `if ( c ) return x; return y;`; drop the `else` after a returning `if`; wrap the rest in `else`; last `if ( c ) { body }` of a void function or loop -> `if ( !c ) return/continue; body`, and back |
| `brk` | `break;` <-> `return;` (or the single `return x;` after the switch) in a `switch` that ends the function |
| `hoist` | `gpGlobals->curtime` read into a local; nested declarations moved to the top; adjacent declarations swapped (slot order); repeated zero-argument getters (`GetAbsOrigin()`, `cv.GetInt()`, ...) hoisted into `const auto &` or `auto` locals; `const T &x = e;` <-> `T x = e;`; `T x; x = e;` |
| `order` | two adjacent single-line expression statements swapped |

The transforms are textual and assume Valve's layout (tabs, braces on their own lines, one statement per
line). They don't check semantics: an edit can reorder side effects or hoist a read past a write. That's
fine for searching, because only a byte-exact match against retail counts, but read the winning edit
before you commit it. Copies that don't compile show as `FAIL` and cost one compile slot.

`--max N` (default 80) caps single-site variants per job, taking families round robin in the table's
priority order (nest, ret, order, swapcmp, incr, fn, brk, hoist, swapar).

Speed: the TU's first quoted include (normally `cbase.h`) is precompiled once per command line into
`<out>/_pch/<hash>/` and linked into each job directory, where the quoted include finds it first. Objects
are identical with and without it (checked on prop_xen_barrel: same disassembly and relocations); it
brings a small server TU from about 50 s to about 4 s per variant at host load 50. `--no-pch` turns it off.

Hand-written variants go through the same flow: `--variants FILE` with
`VARIANTS = { key: [(old, new), ...] }` (literal replacements inside the method; all must apply), and
`-t none` to skip the automatic families. `caseord.py <symbol> <regex> <obj>...` prints the order of
matching string operands per object and for retail, which shows where switch case blocks were placed.

## Adding a transform

Write `x_<name>(lines, head, a, b)` in `srcxf.py` (`lines` is the whole file, `a`/`b` the method's brace
lines) returning `Edit(first, end, new_lines, 'name:<line>')` items (replace lines `[first, end)`; a tuple
of Edits is one variant), and add it to `TRANSFORMS`. Keep each edit within one statement so edits from
different sites combine. Helpers: `tokens()`, `postfix_fwd/back()`, `if_parts()`, `stmt_end()`, `neg()`,
`split_top()`.

## Other tools here

- `mrun.sh` / `xbgen.py`: hand-written variant sets (`VARIANTS = { key: [(old, new), ...] }`), same scoring.
- `autonest.py` / `nestscan.sh`: the first nested-if sweep (superseded by `sweep.py -t nest`).
- `fdiff.py` (symbolic diff of one function), `bag.py` (instruction multiset diff: finds extra or missing
  operations independent of layout), `mcmp.py`, `fr.py`.
