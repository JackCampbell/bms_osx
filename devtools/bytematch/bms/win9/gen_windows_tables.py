import json,sys,os
sys.path.insert(0,'.')
import compare_win as C
W='/Volumes/Expansion/mac-ports/blackmesa-work/windows/'
R1='/Volumes/Storage/sco/bms-survey/win-r1-scratch/measure-w2e/'
pct=lambda a,b:100.0*a/max(1,b)
def row(label, newp, oldp, oldtag):
    sn=json.load(open(newp))['summary']; so=json.load(open(oldp))['summary']
    _,le,lf,ge,gf=C.cmp(oldp,newp,label)
    return '| `%s` | %d / %d (%.4f%%) | %d / %d (%.4f%%) | %d → %d | %d → %d | %+d / -%d | %+d / -%d | %s |'%(
        label, sn['found'],sn['funcs'],pct(sn['found_bytes'],sn['bytes']), so['found'],so['funcs'],pct(so['found_bytes'],so['bytes']),
        so.get('exact',0),sn.get('exact',0), so.get('strict',0), sn.get('strict',0), ge, le, gf, lf, oldtag)
hdr='| module | int9 found fns / total (% B) | lane found fns / total (% B) | exact (lane → int9) | strict (lane → int9) | exact gained / lost | found gained / lost | lane baseline |\n|---|---|---|---|---|---|---|---|'
out=[]
def section(title, items):
    out.append('### '+title+'\n'); out.append(hdr)
    for it in items:
        out.append(row(*it))
    out.append('')
FA,FB,FC,FD=[W+'int9-out/%s/measure/'%s for s in ('FA','FB','FC','FD')]
section('Core-16 vs `bms-win-r2` (e854a2567)', [(m,FC+m+'.json',W+'win2-out/measure/%s.json'%m,'win-r2') for m in ['engine','gameui','vgui2','vguimatsurface','serverbrowser','launcher','launcher_main','unitlib','shaderapiempty','soundemittersystem','stdshader_dbg','scenefilecache','replay','dedicated']]+[('client_bms',FB+'client_bms.json',W+'win2-out/measure/client_bms.json','win-r2'),('server_bms',FA+'server_bms.json',W+'win2-out/measure/server_bms.json','win-r2')])
section('`client.dll` vs `bms-win-r3` (59eed543b) and `server.dll` vs `bms-win-r5` (1fe60c559)', [('client_bms',FB+'client_bms.json',W+'win3-out/measure/wave17_clean_final/client_bms.json','win-r3'),('server_bms',FA+'server_bms.json',W+'win5-out/measure/server_bms_final_0overlay.json','win-r5')])
section('Render / physics DLLs vs `bms-win-r4` (r5-final)', [(m,FD+m+'.json',W+'win4-out/measure/r5-final/%s.json'%m,'win-r4') for m in ['stdshader_dx9','vphysics','materialsystem','studiorender','shaderapidx9']])
section('Other `bms-win-r1` DLLs vs win-r1 final (`measure-w2e`)', [(m,FD+m+'.json',R1+m+'.json','win-r1') for m in ['tier0','vstdlib','datacache','inputsystem','filesystem_stdio']])
tools='vrad_dll vvis_dll bsppack vtex_dll mdllib vpk bspzip captioncompiler unicode vbsp studiomdl vbspinfo vtf2tga height2normal height2ssbump normal2ssbump mksheet splitskybox motionmapper vrad_launcher vvis_launcher vtex_launcher pfm2tgas dmxconvert glview vaudio_speex shadercompile_dll texturecompile_dll shadercompile_launcher video_services AdminServer sourcevr elementviewer hlmv mysql_wrapper'.split()
section('35 SDK tool PEs vs win-r1 final (`measure-w2e`)', [(m,FD+m+'.json',R1+m+'.json','win-r1') for m in tools])
open('windows_tables.md','w').write('\n'.join(out))
print('\n'.join(out)[:3000])
