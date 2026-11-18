#!/usr/bin/env python3
"""Per-function references of the retail ELF: direct calls, function pointers, data addresses,
strings, vtables. Uses the symbol-port survey's ELF loader and the delta survey's PIC-aware
feature extractor (imported read-only).

usage: feats_retail.py [elf] [out.json] [-j N]"""
import json, multiprocessing as mp, os, sys
import cfg

sys.path.insert(0, cfg.SYMBOLS)
sys.path.insert(0, '/Volumes/Storage/sco/bms-survey/delta-scratch')
import elf_img  # noqa: E402
import feats2  # noqa: E402

_IMG = None


def _init(path):
    global _IMG
    _IMG = elf_img.ELFImage(path)
    _IMG.prepare()


def _one(starts):
    out = {}
    for a in starts:
        f = _IMG.funcs[a]
        try:
            ft = feats2.extract(_IMG, f)
        except Exception as e:  # noqa: BLE001
            out[a] = dict(err=repr(e))
            continue
        data = []
        for d in ft.data:
            if isinstance(d, int):
                data.append(d)
            elif isinstance(d, tuple) and len(d) == 2 and isinstance(d[1], int):
                data.append(d[1])
        out[a] = dict(c=sorted(set(ft.calls)), fr=sorted(set(ft.frefs)), d=sorted(set(data)),
                      s=sorted(set(s for s in ft.strs if isinstance(s, str)))[:40],
                      v=sorted({v[0] for v in ft.vts if isinstance(v, tuple)}),
                      i=sorted(set(x for x in ft.icalls if isinstance(x, str))))
    return out


def main(argv):
    jobs = os.cpu_count()
    if '-j' in argv:
        k = argv.index('-j')
        jobs = int(argv[k + 1])
        argv = argv[:k] + argv[k + 2:]
    path = argv[0] if argv else cfg.SRV
    out = argv[1] if len(argv) > 1 else cfg.scratch('feats_srv.json')
    _init(path)
    starts = sorted(_IMG.funcs)
    chunks = [starts[i::jobs * 4] for i in range(jobs * 4)]
    ctx = mp.get_context('fork')
    res = {}
    with ctx.Pool(jobs) as pool:
        for r in pool.imap_unordered(_one, chunks):
            res.update(r)
    json.dump({str(a): v for a, v in sorted(res.items())}, open(out, 'w'))
    print(f'{len(res)} functions -> {out}')


if __name__ == '__main__':
    main(sys.argv[1:])
