#!/bin/bash
# one line per run: menu/walk metrics
M=/Volumes/Expansion/mac-ports/blackmesa-work/worktrees/bms-r11-warmvariants/devtools/bytematch/bms/macos/metalcache
L=/Volumes/Expansion/mac-ports/blackmesa-work/bms-r11-warmvariants
for r in "$@"; do python3 $M/menu_metrics.py $L/evidence/$r/stdout.log | python3 -c "
import json,sys; d=list(json.load(sys.stdin).values())[0]; b=json.load(open('$L/evidence/$r/busy.json'))
print('$r', 'menu@%s'%d.get('first_menu_s'), 'menu>50:%s worst:%s rows30s:%s'%(d.get('menu_30s_over_50ms'),d.get('menu_30s_worst_ms'),d.get('menu_30s_rows_drawn')), 'rows:%s'%d.get('total_preload_draws'), 'map:%s'%d.get('request_to_first_map_present_s'), 'walk>50:%s worst:%s links:%s'%(d.get('walk_over_50'),d.get('walk_worst_ms'),d.get('walk_links')), 'stalls:%s'%d.get('walk_stalls_ms'), 'load:%.1f'%b['before']['load'][0], 'fails:%s'%d.get('worker_failures'))"; done
