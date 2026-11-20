#!/bin/bash
# feat.sh obj... : jumps/ret/sqrtss sequence of Init's clamp in layout order (from setne cl)
f=${F:-_ZN15CTakeDamageInfo4InitEP11CBaseEntityS1_S1_RK6VectorS4_S4_fii}
for o in "$@"; do
  s=$(./od.sh $o $f | grep -v R_386 | awk '/setne\tcl/{p=1} p && ($2 ~ /^j/ || $2=="ret" || $2=="sqrtss" || $2=="rsqrtss" || $2=="test") {printf "%s ", $2}')
  echo "$s| $o"
done
