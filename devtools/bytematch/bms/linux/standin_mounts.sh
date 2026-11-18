# Sourced by build_tree.sh and gen_makefiles.sh: docker -v arguments that overlay standins.sh
# output on the tree paths the VPC makefiles reference. Sets MOUNTS (array). Needs SRC, STANDINS.
STANDIN_DIRS="thirdparty/libedit-3.1 thirdparty/telemetry/lib thirdparty/gperftools-2.0"
MOUNTS=()
for d in $STANDIN_DIRS; do
  if [ -d "$STANDINS/$d" ]; then
    mkdir -p "$SRC/$d"
    MOUNTS+=(-v "$STANDINS/$d:/workspace/src/$d:ro")
  fi
done
[ -d "$STANDINS/syslib" ] && MOUNTS+=(-v "$STANDINS/syslib:/standins/syslib:ro")
