import json,sys
W='/Volumes/Expansion/mac-ports/blackmesa-work/windows/'
CORE=['engine','gameui','vgui2','vguimatsurface','serverbrowser','launcher','launcher_main','unitlib','shaderapiempty','soundemittersystem','stdshader_dbg','scenefilecache','replay','dedicated','client_bms','server_bms']
def agg(paths):
    t=dict(funcs=0,found=0,bytes=0,found_bytes=0,strict=0,strict_bytes=0,named_bytes=0,named=0,exact=0,rc=0,ro=0,rcb=0,rob=0)
    for p in paths:
        s=json.load(open(p))['summary']
        t['funcs']+=s['funcs']; t['found']+=s['found']; t['bytes']+=s['bytes']; t['found_bytes']+=s['found_bytes']
        t['strict']+=s['strict']; t['strict_bytes']+=s['strict_bytes']; t['named_bytes']+=s['named_bytes']; t['named']+=s['named']; t['exact']+=s['exact']
        t['rc']+=s['retail_covered_funcs']; t['ro']+=s['retail_own_funcs']; t['rcb']+=s['retail_covered_bytes']; t['rob']+=s['retail_own_bytes']
    return t
def show(tag,t):
    print('%s: found %d/%d fns (%.2f%%), %d/%d B (%.4f%%), exact %d, strict %d, strict B / named B = %.2f%% (strict B/ bytes %.2f%%), retail non-CRT covered %d/%d fns, %d/%d B (%.2f%%)'%(
        tag,t['found'],t['funcs'],100*t['found']/t['funcs'],t['found_bytes'],t['bytes'],100*t['found_bytes']/t['bytes'],t['exact'],t['strict'],100*t['strict_bytes']/t['named_bytes'],100*t['strict_bytes']/t['bytes'],t['rc'],t['ro'],t['rcb'],t['rob'],100*t['rcb']/t['rob']))
old=[W+'win2-out/measure/%s.json'%m for m in CORE]
show('win-r2 (per-module win2 JSONs)',agg(old))
new=[W+'int9-out/FC/measure/%s.json'%m for m in CORE[:14]]+[W+'int9-out/FB/measure/client_bms.json',W+'int9-out/FA/measure/server_bms.json']
show('int9 (final)',agg(new))
# lane-final hybrid: win-r2 non-big + win-r3 client + win-r5 server
hyb=[W+'win2-out/measure/%s.json'%m for m in CORE[:14]]+[W+'win3-out/measure/wave17_clean_final/client_bms.json',W+'win5-out/measure/server_bms_final_0overlay.json']
show('lane-final hybrid (win-r2 14 + win-r3 client + win-r5 server)',agg(hyb))
