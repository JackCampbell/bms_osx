#!/usr/bin/env python3
"""Generate a skeleton .h/.cpp for a Crowbar CAI_*Behavior TU from retail data.

usage: genbeh.py <tu path, e.g. game/server/bms/ai_behavior_chase.cpp> [--print]

- datadesc / ConVars: the datatables lane's cpp/server_srv/<file>.cpp (retail order)
- schedule provider: string references of the retail InitCustomSchedules in order
  (ACT_/TASK_/COND_/SCHED_/SQUAD_SLOT_/AE_ names and the DEFINE_SCHEDULE texts)
- methods: the manifest's functions for the TU; logic methods get stub bodies to fill in
Writes <tu>.cpp and <tu>.h next to each other (refuses to overwrite unless --force).
"""
import json
import os
import re
import sys

import capstone
from elftools.elf.elffile import ELFFile

HERE = os.path.dirname(os.path.abspath(__file__))
TREE = os.path.abspath(os.path.join(HERE, '..', '..', '..', '..'))
SO = '/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362892/26713286/bms/bin/server_srv.so'
MANIFEST = os.path.join(TREE, 'devtools/bytematch/bms/manifest-server/server.manifest.json')
DT = os.path.join(TREE, 'devtools/bytematch/bms/datatables/cpp/server_srv')

BOILER = {'GetName', 'LoadedSchedules', 'GetDataDescMap', 'GetBaseMap', 'InitCustomSchedules', 'LoadSchedules',
          'GetClassScheduleIdSpace', 'GetSchedulingErrorName'}

# return type, virtual, const-ness for common behavior/base methods
KNOWN = {
    'CanSelectSchedule': 'bool', 'SelectSchedule': 'int', 'StartTask': 'void', 'RunTask': 'void',
    'GatherConditions': 'void', 'GatherConditionsNotActive': 'void', 'BuildScheduleTestBits': 'void',
    'TranslateSchedule': 'int', 'NPC_TranslateActivity': 'Activity', 'OnStartSchedule': 'void',
    'BeginScheduleSelection': 'void', 'EndScheduleSelection': 'void', 'KeyValue': 'bool', 'Precache': 'void',
    'Spawn': 'void', 'CleanupOnDeath': 'void', 'SelectFailSchedule': 'int', 'OnScheduleChange': 'void',
    'Event_Killed': 'void', 'OnChangeActiveWeapon': 'void', 'ShouldIgnoreSound': 'bool', 'OnRestore': 'void',
    'UpdateOnRemove': 'void', 'IsInterruptable': 'bool', 'IsNavigationUrgent': 'bool', 'ShouldAlwaysThink': 'bool',
    'InitializeBehavior': 'void', 'OnUpdateShotRegulator': 'void', 'HandleAnimEvent': 'void',
    'ShouldPlayerAvoid': 'bool', 'OnTakeDamage_Alive': 'int', 'MaxYawSpeed': 'float', 'Weapon_TranslateActivity': 'Activity',
    'GetFlinchActivity': 'Activity', 'OnSeeEntity': 'void', 'OnFriendDamaged': 'void', 'IsValidEnemy': 'bool',
    'BestEnemy': 'CBaseEntity *', 'IsCrouching': 'bool', 'GetReasonableFacingDist': 'float',
    'ShouldAlwaysTransition': 'bool', 'FValidateHintType': 'bool', 'SetDefaultEyeOffset': 'void',
    'OnStateChange': 'void', 'MovementCost': 'bool', 'Teleport': 'void',
}
ARGNAMES = {'Task_t const*': 'const Task_t *pTask', 'Activity': 'Activity activity', 'int': 'int iValue',
            'bool': 'bool bValue', 'float': 'float flValue', 'char const*, char const*': None,
            'CBaseEntity*, bool': None, 'inputdata_t&': 'inputdata_t &inputdata',
            'CTakeDamageInfo const&': 'const CTakeDamageInfo &info', 'animevent_t*': 'animevent_t *pEvent',
            'CBaseEntity*': 'CBaseEntity *pEntity', 'Vector const&': 'const Vector &vec',
            'CAI_Hint*': 'CAI_Hint *pHint'}
SPECIAL_ARGS = {'KeyValue': 'const char *szKeyName, const char *szValue',
                'CleanupOnDeath': 'CBaseEntity *pCulprit, bool bFireDeathOutput',
                'TranslateSchedule': 'int scheduleType', 'SelectFailSchedule': 'int failedSchedule, int failedTask, AI_TaskFailureCode_t taskFailCode',
                'OnStartSchedule': 'int scheduleType'}
DEFAULT_RET = {'bool': 'false', 'int': '0', 'float': '0.0f', 'Activity': 'ACT_INVALID', 'CBaseEntity *': 'NULL'}
FTYPES = {'FIELD_BOOLEAN': 'bool', 'FIELD_INTEGER': 'int', 'FIELD_FLOAT': 'float', 'FIELD_TIME': 'float',
          'FIELD_EHANDLE': 'EHANDLE', 'FIELD_VECTOR': 'Vector', 'FIELD_POSITION_VECTOR': 'Vector',
          'FIELD_STRING': 'string_t', 'FIELD_CLASSPTR': 'CBaseEntity *', 'FIELD_SHORT': 'short',
          'FIELD_CHARACTER': 'char', 'FIELD_COLOR32': 'color32', 'FIELD_VECTOR2D': 'Vector2D', 'FIELD_FUNCTION': None}
FSIZE = {'bool': 1, 'int': 4, 'float': 4, 'EHANDLE': 4, 'Vector': 12, 'string_t': 4, 'CBaseEntity *': 4, 'short': 2,
         'char': 1, 'color32': 4, 'Vector2D': 8}


class Retail:
    def __init__(self):
        f = open(SO, 'rb')
        e = ELFFile(f)
        self.secs = [(s['sh_addr'], s.data()) for s in e.iter_sections() if s['sh_addr'] and s['sh_type'] != 'SHT_NOBITS']
        self.gotplt = e.get_section_by_name('.got.plt')['sh_addr']
        self.syms = {}
        for s in e.get_section_by_name('.symtab').iter_symbols():
            if s['st_info']['type'] == 'STT_FUNC' and s['st_size']:
                self.syms[s.name] = (s['st_value'], s['st_size'])

    def at(self, a, n):
        for b, d in self.secs:
            if b <= a < b + len(d):
                return d[a - b:a - b + n]
        return None

    def cstr(self, a):
        d = self.at(a, 4096)
        if d is None:
            return None
        s = d.split(b'\0')[0]
        try:
            return s.decode('latin-1')
        except Exception:
            return None

    def strings(self, name, events=None):
        addr, size = self.syms[name]
        cs = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        out = []
        for i in cs.disasm(self.at(addr, size), addr):
            if events is not None:
                mi = re.match(r'mov dword ptr \[.*\], (0x[0-9a-f]+)$', i.mnemonic + ' ' + i.op_str)
                if mi and 0x186a0 <= int(mi.group(1), 16) < 0x190000:
                    events.append(('imm', int(mi.group(1), 16)))
                if i.mnemonic == 'mov' and re.match(r'\w+, dword ptr \[ebx - 0x[0-9a-f]+\]$', i.op_str):
                    events.append(('got', None))
                if i.mnemonic == 'mov' and re.match(r'dword ptr \[ebx [+-] 0x[0-9a-f]+\], eax$', i.op_str):
                    events.append(('local', None))
            m = re.match(r'(lea|mov) \w+, (dword ptr )?\[e[bc]x ([+-]) (0x[0-9a-f]+)\]', i.mnemonic + ' ' + i.op_str)
            if m and i.mnemonic == 'lea':
                a = self.gotplt + (int(m.group(4), 16) * (1 if m.group(3) == '+' else -1))
                s = self.cstr(a)
                if s and (s.isprintable() or '\n' in s or '\t' in s):
                    out.append(s)
                    if events is not None:
                        events.append(('str', s))
        return out


def cstring(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n').replace('\t', '\\t') + '"'


def main():
    args = sys.argv[1:]
    tu = args[0]
    force = '--force' in args
    m = json.load(open(MANIFEST))
    ff = m['function_fields']
    t = next(x for x in m['tus'] if x['file'] == tu)
    funcs = [dict(zip(ff, f)) for f in t['functions']]
    ics = [f for f in funcs if f['dem'].endswith('::InitCustomSchedules()')]
    cls = ics[0]['dem'].split('::')[0] if ics else next(f['dem'].split('::')[0] for f in funcs if '::' in f['dem'] and f['phase'] == 'text')
    R = Retail()
    decl = {'ACT_': [], 'TASK_': [], 'COND_': [], 'SCHED_': [], 'SQUAD_SLOT_': [], 'AE_': []}
    texts = []
    order = []
    values = {}
    extern_acts = set()
    if ics:
        ev = []
        R.strings(ics[0]['name'], ev)
        last = None
        for kind, v in ev:
            if kind == 'str':
                last = v
            elif kind == 'imm' and last and re.match(r'(TASK|COND|SCHED)_', last) and last not in values:
                values[last] = v
            elif kind in ('got', 'local') and last and last.startswith(('ACT_', 'AE_')):
                if kind == 'got':
                    extern_acts.add(last)
                last = None
        for s in R.strings(ics[0]['name']):
            if s.startswith('\n\tSchedule\n\t\t'):
                texts.append(s)
                continue
            for p in decl:
                if re.fullmatch(p + r'[A-Z0-9_]+', s):
                    decl[p].append(s)
                    order.append((p, s))
                    break
    # datatables
    base = os.path.splitext(os.path.basename(tu))[0]
    dtp = os.path.join(DT, base + '.cpp')
    dt = open(dtp).read() if os.path.exists(dtp) else ''
    convars = [l for l in dt.splitlines() if l.startswith(('ConVar ', 'static ConVar '))]
    dd = re.search(r'BEGIN_DATADESC\( %s \).*?END_DATADESC\(\)' % re.escape(cls), dt, re.S)
    ddtext = re.sub(r'\t//[^\n]*', '', dd.group(0)) if dd else None
    fields = []
    if dd:
        for mm in re.finditer(r'DEFINE_(?:KEY)?FIELD\( (\w+), (\w+)(?:, "[^"]*")? \),\s*// \+0x([0-9a-f]+)', dd.group(0)):
            fields.append((int(mm.group(3), 16), mm.group(1), FTYPES.get(mm.group(2), 'int')))
        for mm in re.finditer(r'DEFINE_EMBEDDED\( (\w+) \),\s*// \+0x([0-9a-f]+) td=(\w+)', dd.group(0)):
            fields.append((int(mm.group(2), 16), mm.group(1), mm.group(3)))
    fields.sort()
    # methods
    methods = []
    seen = set()
    for f in funcs:
        d = f['dem']
        mm = re.match(re.escape(cls) + r'::(~?\w+)\((.*)\)( const)?$', d)
        if not mm or mm.group(1) in seen:
            continue
        name, sig, const = mm.group(1), mm.group(2), bool(mm.group(3))
        if name in BOILER or name.startswith('~') or name == cls or name == 'CScheduleLoader':
            continue
        seen.add(name)
        ret = KNOWN.get(name)
        virtual = ret is not None
        if name in SPECIAL_ARGS:
            a = SPECIAL_ARGS[name]
        elif sig == '':
            a = 'void'
        else:
            a = ARGNAMES.get(sig) or ', '.join(x.strip().replace('const*', ' const *').replace('&', ' &') for x in sig.split(','))
        methods.append((name, ret or 'void', a, const, virtual))
    guard = base.upper() + '_H'
    lines = []
    w = lines.append
    w('//========= Copyright Crowbar Collective, All rights reserved. ============//')
    w('//')
    w('// Purpose: ')
    w('//')
    w('//=============================================================================//')
    w('')
    w('#ifndef %s' % guard)
    w('#define %s' % guard)
    w('#ifdef _WIN32')
    w('#pragma once')
    w('#endif')
    w('')
    w('#include "ai_behavior.h"')
    w('')
    w('class %s : public CAI_SimpleBehavior' % cls)
    w('{')
    w('\tDECLARE_CLASS( %s, CAI_SimpleBehavior );' % cls)
    if ddtext:
        w('\tDECLARE_DATADESC();')
    w('')
    w('public:')
    gn = R.strings(next(f['name'] for f in funcs if f['dem'] == cls + '::GetName()')) if any(f['dem'] == cls + '::GetName()' for f in funcs) else []
    w('\tvirtual const char *GetName() { return %s; }' % cstring(gn[0] if gn else cls))
    w('')
    for name, ret, a, const, virtual in methods:
        w('\t%s%s %s( %s )%s;' % ('virtual ' if virtual else '', ret, name, a if a != 'void' else 'void', ' const' if const else ''))
    if ics:
        w('')
        w('\tenum')
        w('\t{')
        for key in ('SCHED_', 'TASK_', 'COND_'):
            decl[key].sort(key=lambda n: values.get(n, 0))
        for i, s in enumerate(decl['SCHED_']):
            w('\t\t%s%s,\t// %s' % (s, ' = BaseClass::NEXT_SCHEDULE' if i == 0 else '', hex(values[s]) if s in values else '?'))
        w('\t\tNEXT_SCHEDULE%s,' % ('' if decl['SCHED_'] else ' = BaseClass::NEXT_SCHEDULE'))
        w('')
        for i, s in enumerate(decl['TASK_']):
            w('\t\t%s%s,\t// %s' % (s, ' = BaseClass::NEXT_TASK' if i == 0 else '', hex(values[s]) if s in values else '?'))
        w('\t\tNEXT_TASK%s,' % ('' if decl['TASK_'] else ' = BaseClass::NEXT_TASK'))
        w('')
        for i, s in enumerate(decl['COND_']):
            w('\t\t%s%s,' % (s, ' = BaseClass::NEXT_CONDITION' if i == 0 else ''))
        w('\t\tNEXT_CONDITION%s,' % ('' if decl['COND_'] else ' = BaseClass::NEXT_CONDITION'))
        w('\t};')
        w('')
        w('\tDEFINE_CUSTOM_SCHEDULE_PROVIDER;')
    w('')
    w('private:')
    off = None
    for o, n, ty in fields:
        w('\t%s\t%s;' % (ty, n))
    w('};')
    w('')
    w('#endif // %s' % guard)
    h = '\n'.join(lines) + '\n'

    c = []
    w = c.append
    w('//========= Copyright Crowbar Collective, All rights reserved. ============//')
    w('//')
    w('// Purpose: ')
    w('//')
    w('//=============================================================================//')
    w('')
    w('#include "cbase.h"')
    w('#include "%s.h"' % base)
    w('')
    w('// memdbgon must be the last include file in a .cpp file!!!')
    w('#include "tier0/memdbgon.h"')
    w('')
    for cv in convars:
        w(cv)
    if convars:
        w('')
    for s in decl['ACT_']:
        w('%sActivity %s;' % ('extern ' if s in extern_acts else '', s))
    for s in decl['AE_']:
        w('%sint %s;' % ('extern ' if s in extern_acts else '', s))
    if decl['ACT_'] or decl['AE_']:
        w('')
    for name, ret, a, const, virtual in methods:
        w('//-----------------------------------------------------------------------------')
        w('%s %s::%s( %s )%s' % (ret, cls, name, a, ' const' if const else ''))
        w('{')
        argn = [x.split()[-1].lstrip('*&') for x in a.split(',')] if a != 'void' else []
        if virtual and name in KNOWN:
            call = 'BaseClass::%s( %s )' % (name, ', '.join(argn)) if argn else 'BaseClass::%s()' % name
            w('\t%s%s;' % ('return ' if ret != 'void' else '', call))
        elif ret != 'void':
            w('\treturn %s;' % DEFAULT_RET.get(ret, '0'))
        w('}')
        w('')
    if ics:
        w('AI_BEGIN_CUSTOM_SCHEDULE_PROVIDER( %s )' % cls)
        w('')
        mac = {'ACT_': 'DECLARE_ACTIVITY', 'AE_': 'DECLARE_ANIMEVENT', 'TASK_': 'DECLARE_TASK',
               'COND_': 'DECLARE_CONDITION', 'SQUAD_SLOT_': 'DECLARE_SQUADSLOT'}
        for p, s in order:
            if p in mac:
                w('\t%s( %s )' % (mac[p], s))
        for s in texts:
            name = s[len('\n\tSchedule\n\t\t'):].split('\t')[0].split('\n')[0]
            body = s[len('\n\tSchedule\n\t\t') + len(name):]
            assert body.endswith('\n')
            w('')
            w('\tDEFINE_SCHEDULE')
            w('\t(')
            w('\t\t%s,' % name)
            w('')
            w('\t\t%s' % cstring(body[:-1]))
            w('\t)')
        w('')
        w('AI_END_CUSTOM_SCHEDULE_PROVIDER()')
        w('')
    if ddtext:
        w(ddtext)
        w('')
    cpp = '\n'.join(c)
    if '--print' in args:
        print(h)
        print(cpp)
        return
    for path, text in ((os.path.join(TREE, tu), cpp), (os.path.join(TREE, os.path.splitext(tu)[0] + '.h'), h)):
        if os.path.exists(path) and os.path.getsize(path) > 200 and not force:
            sys.exit(f'{path} exists; use --force')
        open(path, 'w').write(text)
    print('wrote', tu)


if __name__ == '__main__':
    main()
