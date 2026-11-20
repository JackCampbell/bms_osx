# stgen.py: write StartTask model variants. Case units keyed by task index (hex digit); 'D' = default.
import re, sys
T='/Users/yashsingh/.t3/worktrees/source-engine/t3-c8020865-354385bc6112222d/'
src=open(T+'game/server/bms/npc_nihilanth.cpp').read()
def func(sig):
    i=src.index(sig); j=src.index('\n}\n', i)+3; return src[i:j]
inc=src[:src.index('// memdbgon')]
inc=re.sub(r'#include "npc_nihilanth.h"', '#include "npc_nihilanth.h"', inc)
pre='\n'.join(l for l in inc.splitlines() if l.startswith('#include')) + '\n#include "tier0/memdbgon.h"\n'
pre+='int ACT_NIHILANTH_HEAL;\nint ACT_NIHILANTH_ATTACK_SUMMON_LOOP;\nint ACT_NIHILANTH_ATTACK_TELE_PROP_LOOP;\n\n'
callees=''.join(func('void CNPC_Nihilanth::%s( void )'%n)+'\n' for n in ('Zap1Start','Zap1End','Zap2Start','Zap2End'))
callees+=func('bool CNPC_Nihilanth::HealingEnd( void )')+'\n'
st=func('void CNPC_Nihilanth::StartTask( const Task_t *pTask )')
body=st[st.index('\t{\n')+3:st.rindex('\t}\n}')]
# split into units at 'case'/'default' lines that follow a 'break;' (or the start)
units=[]; cur=[]
for l in body.splitlines(keepends=True):
    if re.match(r'\t(case|default)', l) and (not cur or re.search(r'break;\n$', ''.join(cur).rstrip('\n')+'\n') or ''.join(cur).strip().endswith('break;')):
        if cur: units.append(''.join(cur))
        cur=[]
    cur.append(l)
units.append(''.join(cur))
enum=['ZAP_P1_START','ZAP_P1_END','ZAP_P2_START','ZAP_P2_END','ZAP_FF_START','ZAP_FF_END','BEAM_SWIPE_START','BEAM_SWIPE_END','HEALING_FIND_DICKS','HEALING_EXECUTE','HEALING_END','VORTEX_SHIELD_CREATE','SUMMON','SUMMON_ONLY_GATHER','TELE_PROP','WAIT_TILL_DEATHS_EMBRACE']
U={}
for u in units:
    m=re.match(r'\tcase TASK_NIHILANTH_(\w+):', u)
    k='D' if u.startswith('\tdefault') else '%x'%enum.index(m.group(1))
    U[k]=u.rstrip('\n')+'\n\n'
for k, n in (('A', 5), ('B', 6), ('C', 7)):
    U[k] = '\tcase TASK_NIHILANTH_%s:\n\t\tTaskComplete();\n\t\tbreak;\n\n' % enum[n]
U['F'] = '\tcase TASK_NIHILANTH_%s:\n\t\tTaskComplete();\n\t\tbreak;\n\n' % enum[0xf]
U['G'] = '\tcase TASK_NIHILANTH_ZAP_FF_START:\n\t\tLaunchFinalFlash();\n\tcase TASK_NIHILANTH_ZAP_FF_END:\n\tcase TASK_NIHILANTH_BEAM_SWIPE_START:\n\tcase TASK_NIHILANTH_BEAM_SWIPE_END:\n\t\tTaskComplete();\n\t\tbreak;\n\n'
U['H'] = '\tcase TASK_NIHILANTH_BEAM_SWIPE_START:\n\tcase TASK_NIHILANTH_BEAM_SWIPE_END:\n\t\tTaskComplete();\n\t\tbreak;\n\n'
def write(path, order):
    s=pre+callees+'void CNPC_Nihilanth::StartTask( const Task_t *pTask )\n{\n\tswitch ( pTask->iTask )\n\t{\n'
    s+=''.join(U[k] for k in order).rstrip('\n')+'\n\t}\n}\n'
    open(path,'w').write(s)
if __name__=='__main__':
    print(sorted(U))
    for a in sys.argv[1:]:
        name, order = a.split('=')
        write(T+'obj_logs/npc3/model/st/'+name+'.cpp', order)
