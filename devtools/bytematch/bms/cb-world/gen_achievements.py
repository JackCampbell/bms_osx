#!/usr/bin/env python3
"""Draft game/server/bms/bms_achievements.cpp from the retail Create_/Init/ListenForEvents code.

usage: gen_achievements.py > draft.cpp
Classes come in helper-registration (= Create_) order. Event handlers other than
ListenForEvents are emitted as declarations only; their bodies are written by hand.
"""
import json
import os
import re
import struct
import sys

import capstone

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'server'))
import rdis  # noqa: E402

MANIFEST = os.path.join(HERE, '..', 'manifest-server', 'server.manifest.json')
VTABLES = '/Volumes/Storage/sco/bms-survey/layouts-scratch/retail/server_srv.json'

im = rdis.Image(rdis.SO)
cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
cs.detail = True
X = capstone.x86


def func(name_rx):
    rx = re.compile(name_rx)
    for n, a, s in im.funcs:
        if rx.search(n):
            return a, s
    return None


def insns(addr, size):
    return list(cs.disasm(im.bytes_at(addr, size), addr))


def gotref(ins):
    for op in ins.operands:
        if op.type == X.X86_OP_MEM and op.mem.base in (X.X86_REG_EBX, X.X86_REG_ECX) and op.mem.index == 0:
            return (im.got + op.mem.disp) & 0xffffffff
    return None


def cstr(addr):
    for name, (a, d) in im.data.items():
        if a <= addr < a + len(d):
            o = addr - a
            return d[o:d.index(b'\0', o)].decode()
    return None


def strarg(ins):
    t = gotref(ins)
    if t is None:
        return None
    n = im.name_at(t)
    if n and n.startswith("'"):
        return cstr(t)
    return None


def parse_create(cls):
    a, s = func(r'^_ZL\d+Create_%sv$' % cls)
    out = {'hidden': 0}
    last_str = None
    for ins in insns(a, s):
        if ins.mnemonic == 'lea':
            st = strarg(ins)
            if st is not None:
                last_str = st
        if ins.mnemonic == 'mov' and ins.operands[0].type == X.X86_OP_MEM and ins.operands[0].mem.base == X.X86_REG_ESI:
            disp = ins.operands[0].mem.disp
            src = ins.operands[1]
            if disp == 0xc:
                out['name'] = last_str
            elif disp == 0x14 and src.type == X.X86_OP_IMM:
                out['id'] = src.imm
            elif disp == 0x28 and src.type == X.X86_OP_IMM:
                out['points'] = src.imm
            elif disp == 0x2c and src.type == X.X86_OP_IMM:
                out['hidden'] = src.imm
            elif disp not in (0, 8):
                out.setdefault('other', []).append((disp, ins.op_str))
    return out


SETTERS = {
    '_ZN16CBaseAchievement8SetFlagsEi': 'SetFlags',
    '_ZN16CBaseAchievement15SetVictimFilterEPKc': 'SetVictimFilter',
    '_ZN16CBaseAchievement18SetInflictorFilterEPKc': 'SetInflictorFilter',
    '_ZN16CBaseAchievement17SetAttackerFilterEPKc': 'SetAttackerFilter',
    '_ZN16CBaseAchievement16SetMapNameFilterEPKc': 'SetMapNameFilter',
    '_ZN16CBaseAchievement18SetComponentPrefixEPKc': 'SetComponentPrefix',
}


def parse_init(cls):
    f = func(r'^_ZN%d%s4InitEv$' % (len(cls), cls))
    if not f:
        return None
    a, s = f
    stmts = []
    pending = {}
    arr = None
    for ins in insns(a, s):
        ops = ins.operands
        if ins.mnemonic == 'lea' and ops[1].type == X.X86_OP_MEM:
            t = gotref(ins)
            n = im.name_at(t) if t is not None else None
            if n and 'pszComponentNames' in n:
                arr = t
            st = strarg(ins)
            if st is not None:
                pending['str'] = st
        if ins.mnemonic == 'mov' and ops[0].type == X.X86_OP_MEM:
            m = ops[0].mem
            if m.base == X.X86_REG_ESP and m.disp == 4 and ops[1].type == X.X86_OP_IMM:
                pending['imm'] = ops[1].imm
            elif m.base not in (X.X86_REG_ESP, X.X86_REG_EBP):
                if m.disp == 0x1c:
                    stmts.append(('SetGoal', ops[1].imm if ops[1].type == X.X86_OP_IMM else 'm_iNumComponents'))
                elif m.disp == 0x4c:
                    stmts.append(('m_iNumComponents', ops[1].imm))
                elif m.disp == 0x48:
                    stmts.append(('m_pszComponentNames', arr))
                else:
                    stmts.append(('store', m.disp, ins.op_str))
        if ins.group(capstone.CS_GRP_CALL) and ops[0].type == X.X86_OP_IMM:
            n = im.name_at(ops[0].imm)
            if n in SETTERS:
                arg = pending.get('imm') if SETTERS[n] == 'SetFlags' else pending.get('str')
                stmts.append((SETTERS[n], arg))
            elif 'get_pc_thunk' not in (n or ''):
                stmts.append(('call', n))
            pending = {}
    return stmts


def component_names(addr, count):
    a, d = im.data['.data.rel.ro'] if a_in(addr, '.data.rel.ro') else im.data['.data']
    names = []
    for i in range(count):
        p = struct.unpack('<I', d[addr - a + 4 * i:addr - a + 4 * i + 4])[0]
        names.append(cstr(p))
    return names


def a_in(addr, sec):
    if sec not in im.data:
        return False
    a, d = im.data[sec]
    return a <= addr < a + len(d)


def parse_listen(cls):
    f = func(r'^_ZN%d%s15ListenForEventsEv$' % (len(cls), cls))
    if not f:
        return None
    a, s = f
    evs = []
    for ins in insns(a, s):
        if ins.mnemonic == 'lea':
            st = strarg(ins)
            if st is not None:
                evs.append(st)
    return evs


FLAGS = {
    0x0001: 'ACH_LISTEN_KILL_EVENTS', 0x0002: 'ACH_LISTEN_MAP_EVENTS', 0x0004: 'ACH_LISTEN_COMPONENT_EVENTS',
    0x0020: 'ACH_HAS_COMPONENTS', 0x0040: 'ACH_SAVE_WITH_GAME', 0x0080: 'ACH_SAVE_GLOBAL',
    0x0100: 'ACH_FILTER_ATTACKER_IS_PLAYER', 0x0200: 'ACH_FILTER_VICTIM_IS_PLAYER_ENEMY',
    0x0400: 'ACH_FILTER_FULL_ROUND_ONLY',
}


def flagstr(v):
    parts = [n for b, n in sorted(FLAGS.items()) if v & b]
    rest = v & ~sum(b for b in FLAGS if v & b)
    if rest:
        parts.append(hex(rest))
    return ' | '.join(parts) if parts else '0'


def main():
    d = json.load(open(MANIFEST))
    t = next(t for t in d['tus'] if t['file'].endswith('bms_achievements.cpp'))
    ff = d['function_fields']
    vt = json.load(open(VTABLES))['classes']
    order = [re.match(r'Create_(\w+)\(\)', dict(zip(ff, r))['dem']).group(1)
             for r in t['functions'] if dict(zip(ff, r))['dem'].startswith('Create_')]
    handlers = {}
    for r in t['functions']:
        f = dict(zip(ff, r))
        m = re.match(r'(\w+)::(FireGameEvent_Internal|Event_EntityKilled|GetActivationEventName|GetEvaluationEventName)', f['dem'])
        if m:
            handlers.setdefault(m.group(1), []).append(m.group(2))
    print('// DRAFT generated by gen_achievements.py')
    for cls in order:
        c = parse_create(cls)
        base = vt[cls]['bases'][0][0]
        print(f'\n//{"-" * 77}\nclass {cls} : public {base}\n{{')
        stmts = parse_init(cls)
        if stmts is not None:
            print('\tvirtual void Init()\n\t{')
            arr = next((s[1] for s in stmts if s[0] == 'm_pszComponentNames'), None)
            num = next((s[1] for s in stmts if s[0] == 'm_iNumComponents'), None)
            if arr is not None:
                print('\t\tstatic const char *pszComponentNames[] =\n\t\t{')
                for n in component_names(arr, num):
                    print(f'\t\t\t"{n}",')
                print('\t\t};')
            for s in stmts:
                if s[0] == 'SetGoal':
                    print(f'\t\tSetGoal( {s[1]} );')
                elif s[0] == 'SetFlags':
                    print(f'\t\tSetFlags( {flagstr(s[1])} );')
                elif s[0] == 'm_pszComponentNames':
                    print('\t\tm_pszComponentNames = pszComponentNames;')
                elif s[0] == 'm_iNumComponents':
                    print('\t\tm_iNumComponents = ARRAYSIZE( pszComponentNames );')
                elif s[0] in SETTERS.values():
                    print(f'\t\t{s[0]}( "{s[1]}" );')
                else:
                    print(f'\t\t// ?? {s}')
            print('\t}')
        evs = parse_listen(cls)
        if evs is not None:
            print('\n\tvirtual void ListenForEvents()\n\t{')
            for e in evs:
                print(f'\t\tListenForGameEvent( "{e}" );')
            print('\t}')
        for h in handlers.get(cls, []):
            print(f'\n\t// TODO {h}')
        print('};')
        hidden = 'true' if c.get('hidden') else 'false'
        if c.get('other'):
            print(f'// ?? Create_ stores {c["other"]}')
        if hidden == 'true':
            print(f'DECLARE_ACHIEVEMENT_( {cls}, {c.get("id")}, "{c.get("name")}", NULL, {c.get("points")}, true );')
        else:
            print(f'DECLARE_ACHIEVEMENT( {cls}, {c.get("id")}, "{c.get("name")}", {c.get("points")} );')


if __name__ == '__main__':
    main()
