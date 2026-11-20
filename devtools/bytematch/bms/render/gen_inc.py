#!/usr/bin/env python3
"""Write materialsystem/stdshaders/fxctmp9/*.inc from retail combo tables (combos.py --json).

Black Mesa's headers are the Source 2013 fxc_prep.pl output (static init expressions only) with
CS:GO's index constructor arguments, ( pShaderShadow, params ) and ( pShaderAPI ) (retail Windows
constructors end in ret 8 / ret 4), followed by CS:GO's CreateCFuntionToSpewSkippedCombo block
(ShaderComboInformation_t arrays, ShaderComboSemantics_t, a static ConstructMe registration).
Retail registers one table per included header from each TU's static initializer.

- header whose combo table already equals retail: keep the 2013 body, (re)append the block;
- otherwise: regenerate the body from the retail table, taking static init expressions from the
  old header or, for new shaders, the expression the 2013 headers use for that combo name.

usage: gen_inc.py <combos.json> <fxctmp9 dir> [--dry-run]
"""
import sys, os, re, json, glob, argparse, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from incparse import parse_inc

MARK = '\nstatic const ShaderComboInformation_t s_'
MARK2 = '\nstatic const ShaderComboSemantics_t '


def helper_var(name, lo, hi):
    v, b = 'm_n' + name, 'm_b' + name
    return (f"private:\n\tint {v};\n#ifdef _DEBUG\n\tbool {b};\n#endif\npublic:\n"
            f"\tvoid Set{name}( int i )\n\t{{\n\t\tAssert( i >= {lo} && i <= {hi} );\n\t\t{v} = i;\n"
            f"#ifdef _DEBUG\n\t\t{b} = true;\n#endif\n\t}}\n"
            f"\tvoid Set{name}( bool i )\n\t{{\n\t\t{v} = i ? 1 : 0;\n#ifdef _DEBUG\n\t\t{b} = true;\n#endif\n\t}}\n")


def body_2013(shader, dyn, sta, inits, unchecked=()):
    base = shader.lower()
    prefix = 'vsh_' if re.search(r'_vs\d', shader) else 'psh_'
    o = ['#include "shaderlib/cshader.h"\n', f'class {base}_Static_Index\n{{\n']
    o += [helper_var(*c) for c in sta]
    o.append(f'public:\n\t{base}_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )\n\t{{\n')
    for n, lo, hi in sta:
        if n in inits:
            o.append(f'#ifdef _DEBUG\n\t\tm_b{n} = true;\n#endif // _DEBUG\n\t\tm_n{n} = {inits[n]};\n')
        else:
            o.append(f'#ifdef _DEBUG\n\t\tm_b{n} = false;\n#endif // _DEBUG\n\t\tm_n{n} = 0;\n')
    o.append('\t}\n\tint GetIndex()\n\t{\n'
             '\t\t// Asserts to make sure that we aren\'t using any skipped combinations.\n'
             '\t\t// Asserts to make sure that we are setting all of the combination vars.\n#ifdef _DEBUG\n')
    if sta:
        o.append('\t\tbool bAllStaticVarsDefined = ' + ' && '.join('m_b' + n for n, _, _ in sta) + ';\n')
        o.append('\t\tAssert( bAllStaticVarsDefined );\n')
    o.append('#endif // _DEBUG\n\t\treturn ')
    scale = 1
    for n, lo, hi in dyn:
        scale *= hi - lo + 1
    for n, lo, hi in sta:
        o.append(f'( {scale} * m_n{n} ) + ')
        scale *= hi - lo + 1
    o.append('0;\n\t}\n};\n')
    o.append(f'#define shaderStaticTest_{base} ' +
             ''.join(f'{prefix}forgot_to_set_static_{n} + ' for n, _, _ in sta if n not in inits) + '0\n')
    o.append(f'class {base}_Dynamic_Index\n{{\n')
    o += [helper_var(*c) for c in dyn]
    o.append(f'public:\n\t{base}_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )\n\t{{\n')
    for n, lo, hi in dyn:
        o.append(f'#ifdef _DEBUG\n\t\tm_b{n} = false;\n#endif // _DEBUG\n\t\tm_n{n} = 0;\n')
    o.append('\t}\n\tint GetIndex()\n\t{\n'
             '\t\t// Asserts to make sure that we aren\'t using any skipped combinations.\n'
             '\t\t// Asserts to make sure that we are setting all of the combination vars.\n#ifdef _DEBUG\n')
    if dyn:
        o.append('\t\tbool bAllDynamicVarsDefined = ' + ' && '.join('m_b' + n for n, _, _ in dyn) + ';\n')
        o.append('\t\tAssert( bAllDynamicVarsDefined );\n')
    o.append('#endif // _DEBUG\n\t\treturn ')
    scale = 1
    for n, lo, hi in dyn:
        o.append(f'( {scale} * m_n{n} ) + ')
        scale *= hi - lo + 1
    o.append('0;\n\t}\n};\n')
    o.append(f'#define shaderDynamicTest_{base} ' +
             ''.join(f'{prefix}forgot_to_set_dynamic_{n} + ' for n, _, _ in dyn if n not in unchecked) + '0\n')
    return ''.join(o)


def combos_block(shader, dyn, sta):
    o = []
    if dyn:
        o.append(f'\nstatic const ShaderComboInformation_t s_DynamicComboArray_{shader}[{len(dyn)}] = \n{{\n')
        o += [f'\t{{ "{n}", {lo}, {hi} }},\n' for n, lo, hi in dyn]
        o.append('};\n')
    if sta:
        o.append(f'\nstatic const ShaderComboInformation_t s_StaticComboArray_{shader}[{len(sta)}] = \n{{\n')
        o += [f'\t{{ "{n}", {lo}, {hi} }},\n' for n, lo, hi in sta]
        o.append('};\n')
    o.append(f'static const ShaderComboSemantics_t {shader}_combos =\n{{\n\t"{shader}", ')
    o.append(f's_DynamicComboArray_{shader}, {len(dyn)}, ' if dyn else 'NULL, 0, ')
    o.append(f's_StaticComboArray_{shader}, {len(sta)} ' if sta else 'NULL, 0 ')
    o.append('\n};\n')
    o.append(f'\nclass ConstructMe_{shader}\n{{\npublic:\n\tConstructMe_{shader}()\n\t{{\n'
             f'\t\tGetShaderDLL()->AddShaderComboInformation( &{shader}_combos );\n\t}}\n}};\n')
    o.append(f'\nstatic ConstructMe_{shader} s_ConstructMe_{shader};\n')
    return ''.join(o)


def strip_block(txt):
    for m in (MARK, MARK2):
        i = txt.find(m)
        if i >= 0:
            txt = txt[:i]
    return txt.rstrip('\n') + '\n'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('combos')
    ap.add_argument('dir')
    ap.add_argument('--dry-run', action='store_true')
    a = ap.parse_args()
    R = json.load(open(a.combos))['shaders']
    files = {os.path.basename(p)[:-4].lower(): p for p in glob.glob(os.path.join(a.dir, '*.inc'))}
    # consensus static init expression per combo name across the existing headers
    known = collections.defaultdict(collections.Counter)
    parsed = {}
    for k, p in files.items():
        parsed[k] = parse_inc(p)
        for cls in parsed[k].values():
            for n, x in cls.get('static', {}).get('inits', {}).items():
                known[n][x] += 1
    known = {n: c.most_common(1)[0][0] for n, c in known.items()}
    stats = collections.Counter()
    for shader, t in sorted(R.items()):
        dyn, sta = t['dynamic'], t['static']
        k = shader.lower()
        path = files.get(k, os.path.join(a.dir, shader + '.inc'))
        old = parsed.get(k, {}).get(k)
        if old and old.get('static', {}).get('combos', []) == sta and \
                old.get('dynamic', {}).get('combos', []) == dyn:
            body = strip_block(open(path).read())
            stats['kept'] += 1
        else:
            inits = dict(old['static']['inits']) if old and 'static' in old else {}
            prev = {c[0] for c in old.get('static', {}).get('combos', [])} if old else set()
            for n, _, _ in sta:
                if n not in inits and n in known and not old:
                    inits[n] = known[n]
                elif n not in inits and old and n not in prev:
                    # combo Crowbar added to an existing shader: "= 0" emits the same constructor
                    # as no initializer, it only lifts the forgot_to_set check for unported code
                    inits[n] = '0'
            prevd = {c[0] for c in old.get('dynamic', {}).get('combos', [])} if old else set()
            unchecked = [n for n, _, _ in dyn if old and n not in prevd]
            relaxed = [n for n, v in inits.items() if v == '0' and old and n not in prev] + unchecked
            if relaxed:
                print(f"  {shader}: unchecked new combos {relaxed}")
            body = body_2013(shader, dyn, sta, {n: v for n, v in inits.items() if n in {c[0] for c in sta}},
                             unchecked)
            stats['regenerated' if old else 'new'] += 1
        txt = body + combos_block(shader, dyn, sta)
        if not a.dry_run:
            open(path, 'w').write(txt)
    print(dict(stats))


if __name__ == '__main__':
    main()
