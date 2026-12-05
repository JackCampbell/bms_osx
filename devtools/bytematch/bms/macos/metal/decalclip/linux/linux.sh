#!/bin/bash
# Lane bms-r13-decalclip (from bms-r12-flashshadow): retail Linux i386 (362892/26713286 + hotfix 26768221) under Xvfb + llvmpipe; bm_c2a5c cylinder-store label poses (lane bms-r13-decalclip).
set -eu
mkdir -p /stage/{bin,bms/{bin,cfg,save},hl2,platform,scratch,home/.steam/sdk32}
cd /stage
printf "480\n" > steam_appid.txt
install -m755 /retail/bms_linux .
ln -sfn /retail/bin/* bin/
ln -sfn /retail/bms/bin/* bms/bin/
# hotfix 26768221 overlays engine.so and client.so
ln -sfn /hotfix/bin/engine.so bin/engine.so
ln -sfn /hotfix/bms/bin/client.so bms/bin/client.so
for f in /content/bms/*; do
  if [ -f "$f" ]; then ln -sfn "$f" bms/; fi
done
ln -sfn /content/bms/cfg/* bms/cfg/
ln -sfn /content/hl2/* hl2/
cp -rsf /content/platform/. platform/
ln -sfn /retail/bin/steamclient.so home/.steam/sdk32/steamclient.so
ln -sfn /retail/bin/steamclient.so steamclient.so
rm -f bms/cfg/skill_manifest.cfg
cp /content/bms/cfg/skill_manifest.cfg bms/cfg/skill_manifest.cfg
chmod u+w bms/cfg/skill_manifest.cfg
printf '\nexec dc_post\n' >> bms/cfg/skill_manifest.cfg
cp /lane/linux/dc_post.cfg bms/cfg/dc_post.cfg
export HOME=/stage/home TMPDIR=/stage/scratch SteamAppId=480 SteamGameId=480 LIBGL_ALWAYS_SOFTWARE=1 LP_NUM_THREADS=4 SDL_AUDIODRIVER=dummy
qt=/stage/bin/thirdparty/qt-5.9.x-linux-x86-g++-32
export LD_LIBRARY_PATH="$qt/lib:/stage/bin" QT_QPA_PLATFORM_PLUGIN_PATH="$qt/plugins/platforms" QT_PLUGIN_PATH="$qt/plugins"
export QML2_IMPORT_PATH="$qt/qml" LOCPATH=/demos/linux-locales LC_ALL=en_US.UTF-8
ulimit -n 2048
ulimit -c 0
set +e
xvfb-run -a -s '-screen 0 1024x768x24 +extension GLX' timeout -k 5 ${FS_TIMEOUT:-2400} env LD_PRELOAD=/demos/steam-offline-fixture-v2.so ./bms_linux -game bms -oldgameui -windowed -w 960 -h 600 -novid -nosound -nojoy -nobreakpad -condebug -insecure +engine_no_focus_sleep 0 +mat_queue_mode 0 +map bm_c2a5c
echo rc=$?
out=/out/${RUN_NAME:-run}
mkdir -p "$out"
cp -f bms/console.log "$out/" 2>/dev/null
cp -f bms/screenshots/* "$out/" 2>/dev/null
ls -la "$out"
