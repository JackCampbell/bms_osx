#!/usr/bin/env python3
"""List the ccl-hud lane's TUs from the client manifest.

tus.py                 summary per TU
tus.py <link> [...]    items and every function (address, size, name, confidence, evidence)
"""
import json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
MANIFEST = os.path.join(HERE, '..', 'manifest-client', 'client.manifest.json')
LIST = '/Volumes/Storage/sco/bms-survey/briefs/crowbar-client-hud.txt'


TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))


def lane_links():
    """(link, path) per lane TU; the VPC stub name when the suggested path isn't in the tree."""
    out = []
    lines = list(open(LIST))
    extra = os.path.join(HERE, 'extra_tus.txt')
    if os.path.exists(extra):
        lines += list(open(extra))
    for line in lines:
        if '# link' in line:
            path = line.split('\t')[0].strip()
            link = int(line.split('# link ')[1].split(',')[0])
            stub = line.split(' stub ')[1].split(',')[0].strip()
            if stub != 'None' and not os.path.exists(os.path.join(TREE, path)):
                path = stub
            out.append((link, path))
    return out


def demangle(names):
    names = [n or '' for n in names]
    p = subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True)
    return p.stdout.split('\n')[:len(names)]


def main():
    m = json.load(open(MANIFEST))
    tus = {t['link_index']: t for t in m['tus']}
    links = lane_links()
    if len(sys.argv) == 1:
        for link, path in links:
            t = tus[link]
            named = sum(1 for f in t['functions'] if f[2])
            print(f"{link:4d} {t['n_functions']:4d} fns {t['bytes']:6d} B named {named:3d}  {path}  init={t['init']}")
        return
    for a in sys.argv[1:]:
        t = tus[int(a)]
        print(f"=== link {a} path={t.get('path')} init={t['init']} class={t.get('classification')}")
        print('items:', json.dumps(t.get('items'), indent=None))
        dem = demangle([f[2] for f in t['functions']])
        for f, d in zip(t['functions'], dem):
            print(f"  {f[0]} {f[1]:6d} {f[3]:.2f} {f[4]:22s} {d}")


if __name__ == '__main__':
    main()
