#!/usr/bin/env python3
"""Rewrite a shader's BEGIN_SHADER_PARAMS block from retail (params.py), matched by param names.

The retail initializer with the best name overlap (>= --min) is taken; a param whose retail fields
could not all be recovered keeps the source's line. Blocks with SHADER_PARAM_OVERRIDE are skipped.

usage: fixparams.py -m dx9 <shader.cpp> [...] [--min 0.6] [--dry-run]
"""
import sys, os, re, argparse
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rdis import Mod, LIB
from params import init_functions, replay, fmt

BLOCK = re.compile(r'(\n([ \t]*)BEGIN_SHADER_PARAMS[^\n]*\n)(.*?)(\n[ \t]*END_SHADER_PARAMS)', re.S)
LINE = re.compile(r'^\s*SHADER_PARAM(?:_FLAGS)?\(\s*(\w+)')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('-m', required=True, choices=LIB)
    ap.add_argument('files', nargs='+')
    ap.add_argument('--min', type=float, default=0.6)
    ap.add_argument('--dry-run', action='store_true')
    a = ap.parse_args()
    M = Mod(LIB[a.m])
    retail = [(ad, name, replay(M, ad, size)) for ad, name, size in init_functions(M)]
    retail = [r for r in retail if r[2]]
    for path in a.files:
        txt = open(path, encoding='latin-1').read()
        blocks = list(BLOCK.finditer(txt))
        if len(blocks) != 1:
            print(f"{path}: {len(blocks)} param blocks, skipped")
            continue
        b = blocks[0]
        if 'SHADER_PARAM_OVERRIDE' in b.group(3):
            print(f"{path}: has overrides, skipped")
            continue
        lines = b.group(3).split('\n')
        ours = {LINE.match(l).group(1): l for l in lines if LINE.match(l)}
        def score(ps):
            n = {p['name'] for p in ps}
            return len(n & set(ours)) / max(len(n | set(ours)), 1)
        ad, name, ps = max(retail, key=lambda r: score(r[2]))
        if score(ps) < a.min:
            print(f"{path}: best retail match {name or hex(ad)} only {score(ps):.2f}, skipped")
            continue
        indent = re.match(r'[ \t]*', next(iter(ours.values()), '\t\t')).group(0)
        repl = {}
        for p in ps:
            ok = None not in (p['help'], p['default']) and '?' not in (p['type'], p['flags'])
            same = p['name'] in ours and re.sub(r'\s+', '', fmt(p)) == re.sub(r'\s+', '', ours[p['name']])
            repl[p['name']] = ours[p['name']] if same or (not ok and p['name'] in ours) else indent + fmt(p)
        kept = [n for n in ours if n in repl]
        if kept != [p['name'] for p in ps if p['name'] in ours]:
            print(f"{path}: retail reorders params, skipped")
            continue
        # edit in place: keep blank lines and comments, insert additions after their retail predecessor
        new, pending = [], [p['name'] for p in ps]
        def flush_until(stop):
            while pending and pending[0] != stop:
                n = pending.pop(0)
                if n not in ours:
                    new.append(repl[n])
        for l in lines:
            m = LINE.match(l)
            if not m:
                new.append(l)
                continue
            n = m.group(1)
            if n not in repl:
                continue
            flush_until(n)
            pending.pop(0)
            new.append(repl[n])
        flush_until(None)
        while new and not new[-1].strip() and False:
            new.pop()
        added = [p['name'] for p in ps if p['name'] not in ours]
        removed = [n for n in ours if n not in {p['name'] for p in ps}]
        changed = [n for n in ours if n in repl and repl[n] != ours[n]]
        print(f"{path}: retail {name or hex(ad)} score {score(ps):.2f} +{added} -{removed} ~{changed}")
        if not a.dry_run and (added or removed or changed):
            txt = txt[:b.start(3)] + '\n'.join(new) + txt[b.end(3):]
            open(path, 'w', encoding='latin-1').write(txt)


if __name__ == '__main__':
    main()
