#!/usr/bin/env python3
"""server_srv.so -> stripped server.so function correspondence, with the symbol-port survey's twin
method (srvport.twin_port: layout-independent normalized instruction hashes, aligned in address order;
equal runs pair exactly, equal-length gaps pair in order when sizes agree). Imported read-only; the
survey's on-disk key cache is not used.

Output: scratch/port_srv.json {srv addr: [stripped addr, confidence, method]}"""
import json, multiprocessing as mp, os, sys
import cfg

sys.path.insert(0, cfg.SYMBOLS)
import srvport  # noqa: E402
from elf_img import ELFImage  # noqa: E402

_IMG = None


def _init(path):
    global _IMG
    _IMG = ELFImage(path)
    srvport._init_regs()


def _keys(starts):
    return {a: srvport.linked_key(_IMG, _IMG.funcs[a]) for a in starts}


def keys_of(path, jobs):
    _init(path)
    st = sorted(_IMG.funcs)
    chunks = [st[i::jobs * 4] for i in range(jobs * 4)]
    out = {}
    with mp.get_context('fork').Pool(jobs) as pool:
        for r in pool.imap_unordered(_keys, chunks):
            out.update(r)
    return _IMG, out


def main(argv):
    jobs = int(argv[0]) if argv else max(1, os.cpu_count() // 2)
    S, sk = keys_of(cfg.SRV, jobs)
    T, tk = keys_of(cfg.STRIPPED, jobs)
    pairs = srvport.twin_port(T, tk, S, sk)
    out = {str(sa): [ta, conf, meth] for ta, (sa, conf, meth, ev) in pairs.items()}
    json.dump(out, open(cfg.scratch('port_srv.json'), 'w'))
    print(f'server.so {len(T.funcs)} functions, server_srv.so {len(S.funcs)}; paired {len(out)}')


if __name__ == '__main__':
    main(sys.argv[1:])
