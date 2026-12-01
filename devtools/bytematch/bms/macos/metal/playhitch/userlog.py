import re, sys, collections
L = open(sys.argv[1], errors='replace').read().split('\n')
H = re.compile(r'\[tometal\] hitch ([\d.]+) ms:.*?(\d+) budgeted pipeline waits ([\d.]+) ms.*draws waited for (\d+) translations ([\d.]+) ms')
loading = True; mp = None; since_load = 99; out = []
for i, l in enumerate(L):
    if re.search(r'LevelShutdownPreEntity|Loading game from|\[tometal\] map ', l):
        loading = True
    m = re.search(r'\[tometal\] map (\S+)', l)
    if m: mp = m.group(1)
    if 'Redownloading all lightmaps' in l:
        loading = False; since_load = 0
    m = H.search(l)
    if not m: continue
    ms = float(m.group(1))
    ctx = ' '.join(L[max(0, i-4):i+3])
    nxt = ' '.join(L[i+1:i+8])
    if loading: c = 'load'
    elif since_load < 3: c = 'load-tail'          # the first 3 hitch frames after a load ends
    elif '.qml' in ctx: c = 'ui'
    elif re.search(r'LevelShutdownPreEntity|Loading game from', nxt): c = 'before-load'
    else: c = 'play'
    since_load += 1
    out.append((c, ms, mp, i, float(m.group(3)) + float(m.group(5))))
cnt = collections.Counter(o[0] for o in out); print('total', len(out), dict(cnt))
play = [o for o in out if o[0] == 'play']
b = collections.Counter('50-100' if o[1] < 100 else '100-250' if o[1] < 250 else '250-1000' if o[1] < 1000 else '>1000' for o in play)
print('play sizes', dict(b)); print('play per map', dict(collections.Counter(o[2] for o in play)))
print('play with metal waits >1ms', sum(1 for o in play if o[4] > 1))
# runs of consecutive hitch lines
run = 0; runs = []
prev = -10
for o in out:
    if o[3] == prev + 1: run += 1
    else:
        if run >= 10: runs.append((run, start, o[2]))
        run = 1; start = o[3]
    prev = o[3]
print('runs of >=10 consecutive hitch lines', runs)
print('play >= 250:', [(o[1], o[2], o[3]+1) for o in play if o[1] >= 250])
print()
burst = set(range(22803, 22803+70))
for o in play:
    if o[3] in burst: continue
    prev = [x[:110] for x in L[max(0,o[3]-3):o[3]] if x.strip()]
    print(f'{o[1]:7.1f} {o[2]} L{o[3]+1} mtlwait {o[4]:.1f} | ' + ' || '.join(p.replace('[tometal] ','') for p in prev))
