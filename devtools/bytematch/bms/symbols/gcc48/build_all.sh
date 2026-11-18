#!/bin/bash
# Build anchor objects for every source tree (leak, bm, sdk) with the recovered Black Mesa flags.
# Superseded by ../cref.py, which uses the VPC recipe-r3 builds; leak_failures.tsv lists where
# the TUs this hand-written job list could not compile were built there.
cd "$(dirname "$0")"
W=/Volumes/Expansion/mac-ports/blackmesa-work/symbols
S=$W/src
for t in leak:$S/leak bm:$S/bm sdk:/Volumes/Storage/sco/source-sdk-2013/src; do
  tag=${t%%:*}; root=${t#*:}
  python3 gen_jobs.py $tag $root > $W/jobs_$tag.txt
  echo "$tag: $(wc -l < $W/jobs_$tag.txt) jobs"
  ./build.sh $root $W/jobs_$tag.txt $W/objs/$tag base
done
