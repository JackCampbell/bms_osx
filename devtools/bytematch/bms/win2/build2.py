#!/usr/bin/env python3
"""bms-win-r2 Windows builder: uses prefix-win2, /MP2 max, CRT ftol3.obj, and win-r2 stand-ins.

Wraps devtools/bytematch/bms/win/{manifest,build}.py without modifying them (no merge conflicts
with bms-win-r1). Outputs go to <project>/Release/ in this worktree; stand-ins and ftol3.obj go
to devtools/bytematch/bms/win2/Release/ (git-ignored).

usage: build2.py [-j 2] [--files a.cpp,b.cpp] [--no-link] [--deps-existing] [--clean] MODULE...
"""
import argparse, fcntl, os, re, shutil, subprocess, sys, pefile
import hashlib
from pathlib import Path
import tarfile

HERE = os.path.dirname(os.path.abspath(__file__))
WIN_DIR = os.path.abspath(os.path.join(HERE, "..", "win"))
sys.path.insert(0, WIN_DIR)
sys.path.insert(0, HERE)

# Force win-r2 private wine prefix BEFORE importing win/build.py
WIN2_PREFIX = os.environ.setdefault(
    "BMS_WINEPREFIX",
    "/Volumes/Expansion/mac-ports/blackmesa-work/windows/prefix-win2",
)

import manifest as M
import build as B

REPO = M.REPO
DEPOT = "/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362894/26713286"
STANDIN2_DIR = "devtools/bytematch/bms/win2/Release"
LIBZ_OBJS = "/Volumes/Expansion/mac-ports/blackmesa-work/windows/libz"
SDK2013_LIB = "/Volumes/Storage/sco/source-sdk-2013/src/lib"
TP_CACHE = os.path.join(B.T, "thirdparty")
WIN2_COMPAT_INCLUDE = os.path.join(HERE, "compat-include")

# Valve VPC allows commas in semicolon-separated lists (e.g. client_bms.vpc AdditionalIncludeDirectories)
_orig_split_list = M.split_list
def _win2_split_list(value, sep):
    if not value:
        return []
    parts = re.split(r"[;,]", value) if sep == ";" else value.split()
    return [p.strip() for p in parts if p.strip() and not p.strip().startswith("%(")]
M.split_list = _win2_split_list
_orig_env = B.env
def _win2_env():
    e = _orig_env()
    extra_inc = []
    tp_inc = os.path.join(TP_CACHE, "include")
    if os.path.isdir(tp_inc):
        extra_inc.append("Z:" + tp_inc.replace("/", "\\"))
    if os.path.isdir(WIN2_COMPAT_INCLUDE):
        extra_inc.append("Z:" + WIN2_COMPAT_INCLUDE.replace("/", "\\"))
    if extra_inc:
        e["INCLUDE"] = e["INCLUDE"] + ";" + ";".join(extra_inc)
    return e
B.env = _win2_env

# Module aliases -> VPC paths
ALIASES = {
    "server": "game/server/server_bms.vpc",
    "server_bms": "game/server/server_bms.vpc",
    "client": "game/client/client_bms.vpc",
    "client_bms": "game/client/client_bms.vpc",
    "gameui2": "gameui2/GameUI2.vpc",
    "vaudio_vorbis": "vaudio_vorbis/vaudio_vorbis.vpc",
    "bms": "launcher_main",
    "vpk": "utils/vpk/vpk.vpc",
    "bspzip": "utils/bspzip/bspzip.vpc",
    "captioncompiler": "utils/captioncompiler/captioncompiler.vpc",
    "vvis_dll": "utils/vvis/vvis_dll.vpc",
    "vvis": "utils/vvis_launcher/vvis_launcher.vpc",
    "vrad_dll": "utils/vrad/vrad_dll.vpc",
    "vrad": "utils/vrad_launcher/vrad_launcher.vpc",
    "vbsp": "utils/vbsp/vbsp.vpc",
    "vbspinfo": "utils/vbspinfo/vbspinfo.vpc",
    "vtex_dll": "utils/vtex/vtex_dll.vpc",
    "vtex": "utils/vtex/vtex_launcher.vpc",
    "vtf2tga": "utils/vtf2tga/vtf2tga.vpc",
    "splitskybox": "utils/splitskybox/splitskybox.vpc",
    "height2normal": "utils/height2normal/height2normal.vpc",
    "height2ssbump": "utils/height2ssbump/height2ssbump.vpc",
    "normal2ssbump": "utils/normal2ssbump/normal2ssbump.vpc",
    "mksheet": "utils/mksheet/mksheet.vpc",
    "pfm2tgas": "utils/pfm2tgas/pfm2tgas.vpc",
    "glview": "utils/glview/glview.vpc",
    "shadercompile": "utils/shadercompile_launcher/shadercompile_launcher.vpc",
    "dmxconvert": "utils/dmxconvert/dmxconvert.vpc",
    "motionmapper": "utils/motionmapper/motionmapper.vpc",
    "studiomdl": "utils/studiomdl/studiomdl.vpc",
    "mdllib": "mdllib/mdllib.vpc",
    "unicode": "unicode/unicode.vpc",
    "video_services": "video/video_services.vpc",
}

# Output name overrides where BMS Jenkins differs from Valve VPC
OUTPUT_OVERRIDE = {
    "launcher_main": "bms",
}

# Extra project libraries missing from a VPC on Windows (e.g. matsys_controls uses CDmxElement)
_HAS_SERVER_VGUI = (
    os.path.exists(os.path.join(REPO, "game/server/vgui_gamedll_int.cpp"))
    and os.path.exists(os.path.join(REPO, "game/server/bms/bms_nav_ui.cpp"))
)

EXTRA_PROJ_LIBS = {
    "gameui": ["dmxloader"],
    "server_bms": ["vgui_controls"] if _HAS_SERVER_VGUI else [],
}
EXTRA_PREBUILT_LIBS = {
    "vvis_dll": ["lib/public/libz.lib"],
    "vrad_dll": ["lib/public/libz.lib"],
}
EXTRA_SYS_LIBS = {
    "gameui": ["rpcrt4.lib"],
    "client_bms": ["rpcrt4.lib", "wsock32.lib"],
    "server_bms": ["rpcrt4.lib"],
    "dmxconvert": ["rpcrt4.lib"],
    "studiomdl": ["rpcrt4.lib"],
}
# Extra WIN32 sources omitted from Linux-authored BMS VPCs (present in server_base.vpc [$WIN32])
EXTRA_SOURCES = {
    "server_bms": [
        {"path": "game/server/h_export.cpp", "lang": "c++", "pch": None},
        {"path": "public/haptics/haptic_utils.cpp", "lang": "c++", "pch": None},
    ] + ([
        {"path": "public/vgui_controls/vgui_controls.cpp", "lang": "c++", "pch": None},
        {"path": "game/server/vgui_gamedll_int.cpp", "lang": "c++", "pch": "use"},
        {"path": "game/server/bms/bms_nav_ui.cpp", "lang": "c++", "pch": "use"},
        {"path": "game/server/NavUI/NavUI.cpp", "lang": "c++", "pch": "use"},
        {"path": "game/server/NavUI/NavMenu.cpp", "lang": "c++", "pch": "use"},
        {"path": "game/server/NavUI/SelectionTool.cpp", "lang": "c++", "pch": "use"},
        {"path": "game/server/NavUI/MeshTool.cpp", "lang": "c++", "pch": "use"},
        {"path": "game/server/NavUI/AttributeTool.cpp", "lang": "c++", "pch": "use"},
    ] if _HAS_SERVER_VGUI else []),
    "client_bms": [
        {"path": "game/client/bms/bms_input_win.cpp", "lang": "c++", "pch": "use"},
    ],
}
# Prebuilt libs that map to a built-in VPC library project
PREBUILT_TO_PROJECT = {
    "lib/common/libjpeg.lib": "jpeglib",
    "lib/public/vmpi.lib": "utils/vmpi/vmpi.vpc",
    "lib/public/fgdlib.lib": "fgdlib/fgdlib.vpc",
    "lib/public/datamodel.lib": "datamodel/datamodel.vpc",
    "lib/public/dmserializers.lib": "dmserializers/dmserializers.vpc",
    "lib/public/mdlobjects.lib": "mdlobjects/mdlobjects.vpc",
    "lib/public/movieobjects.lib": "movieobjects/movieobjects.vpc",
    "lib/public/nvtristrip.lib": "utils/nvtristriplib/nvtristriplib.vpc",
}

# Prebuilt / external libs handled by stand-ins or SDK 2013 prebuilts
STANDIN2_MAP = {
    "lib/public/libz.lib": "libz",
    "libz.lib": "libz",
    "steam_api.lib": "steam_api",
    "libogg.lib": "libogg",
    "libvorbis.lib": "libvorbis",
    "lib/common/libcurl.lib": "sdk_common_libcurl",
    "libprotobuf.lib": "sdk_public_libprotobuf",
    "lib/public/ATI_Compress_MT_VC10.lib": "ati",
    "lib/public/nvtc.lib": "nvtc",
    "lib/public/libpng.lib": "tp_libpng",
    "libpng.lib": "tp_libpng",
    "lib/public/2013/release/cryptlib.lib": "tp_cryptlib",
    "lib/public/socketlib.lib": "empty",
    "lib/common/binkw32.lib": "empty",
}

# The engine and server share StudioRender's math globals. Only the engine
# changes the interface order.
# Keep separate archive directories even when a build reuses dependencies.
ARCHIVE_OVERRIDES = {
    "engine": {"mathlib": "mathlib_studio", "interfaces": "interfaces_engine"},
    "server_bms": {"mathlib": "mathlib_studio"},
}

# Extra per-project defines needed on Windows
EXTRA_PROJ_DEFINES = {
    "bitmap": ["NO_X360_XDK"],
    "vtf": ["NO_X360_XDK"],
    "engine": ["NO_X360_XDK", "BMS_WIN32"],
    "mathlib_studio": [B.MATHLIB_VARIANTS["mathlib_studio"]],
    "interfaces_engine": ["BMS_WIN32"],
    "gameui": ["NO_X360_XDK"],
    "vguimatsurface": ["NO_X360_XDK"],
    "client_bms": ["NO_X360_XDK", "BMS_WIN32"],
    "server_bms": ["NO_X360_XDK", "BMS_WIN32_SERVER"] + (["SERVER_USES_VGUI"] if _HAS_SERVER_VGUI else []),
    "dedicated": ["NO_X360_XDK"],
    "replay": ["NO_X360_XDK"],
    "bsppack": ["NO_X360_XDK"],
}

# Crowbar Jenkins Release builds omit debug_dll_check.cpp (Rich header Utc1800_CPP count confirms);
# client_link_standins.cpp is Linux-only ELF __attribute__((weak)) scaffolding;
# init_0205.cpp implements C_BlackMesaRootPanel (replacing hl2/vgui_rootpanel_hl2.cpp).
SKIP_SOURCES = {
    "common/debug_dll_check.cpp",
    "game/client/bms/client_link_standins.cpp",
    "game/client/hl2/vgui_rootpanel_hl2.cpp",
}


def resolve_module_name(name):
    return ALIASES.get(name.lower(), name)


def ensure_import_lib(stem):
    out_rel = os.path.join(STANDIN2_DIR, stem + ".lib")
    out_abs = os.path.join(REPO, out_rel)
    if os.path.exists(out_abs):
        return out_rel
    d = os.path.join(REPO, STANDIN2_DIR)
    os.makedirs(d, exist_ok=True)
    pe = pefile.PE(os.path.join(DEPOT, "bin", stem + ".dll"), fast_load=True)
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_EXPORT"]])
    def_path = os.path.join(d, stem + ".def")
    with open(def_path, "w") as f:
        f.write(f"LIBRARY {stem}.dll\nEXPORTS\n")
        for sym in pe.DIRECTORY_ENTRY_EXPORT.symbols:
            if sym.name:
                f.write("    %s\n" % sym.name.decode())
    proj = os.path.dirname(STANDIN2_DIR)
    log = os.path.join(d, "_build.log")
    rc, _ = B.run_in(proj, "lib", ["/nologo", "/MACHINE:X86", f"/DEF:Release\\{stem}.def", f"/OUT:Release\\{stem}.lib"], log)
    if rc or not os.path.exists(out_abs):
        raise RuntimeError(f"failed to generate {stem}.lib (rc={rc})")
    print(f"  import library {out_rel} (from {stem}.dll exports)")
    return out_rel


def replay_png(project):
    """Build libpng with precise division. /fp:fast pools a reciprocal with strtools.obj."""
    root = "libpng-1.5.2"
    archive = Path(os.environ.get("BMS_WIN_LIBPNG", Path(B.T, "work", "thirdparty", root + ".tar.gz")))
    output = Path(project, "Release", "libpng")
    folder = Path(REPO, output)
    folder.mkdir(parents=True, exist_ok=True)
    units = "png pngerror pngget pngmem pngpread pngread pngrio pngrtran pngrutil pngset pngtrans pngwio pngwrite pngwtran pngwutil".split()
    headers = "png.h pngconf.h pngdebug.h pnginfo.h pngpriv.h pngstruct.h scripts/pnglibconf.h.prebuilt".split()
    with archive.open("rb") as stream:
        if hashlib.sha256(stream.read()).hexdigest() != "1ed281810348dbb61d02465c0dff854c17b826f5c5d76cce32bc0e6adca02156":
            raise ValueError(f"Expected the libpng 1.5.2 source archive at {archive}")
        stream.seek(0)
        with tarfile.open(fileobj=stream, mode="r:gz") as source:
            for name in headers + [unit + ".c" for unit in units]:
                dest = "pnglibconf.h" if name.endswith(".prebuilt") else name
                (folder / dest).write_bytes(source.extractfile(root + "/" + name).read())

    prefix = "Release\\libpng\\"
    flags = ["/nologo", "/c", "/O2", "/MT", "/Gy", "/GS-", "/arch:SSE", "/fp:precise",
             "/Gd", "/Z7", "/W0", "/DWIN32", "/D_WINDOWS", "/DNDEBUG", "/D_LIB", "/D_MBCS",
             "/D_USING_V110_SDK71_", "/TC", "/MP2", "/I" + B.relto(project, "public/zlib"),
             "/Fo" + prefix]
    log = folder.parent / "_build.log"
    for tool, args, suffix in [("cl", flags, ".c"), ("lib", ["/nologo", "/OUT:" + prefix + "libpng.lib"], ".obj")]:
        rc, _ = B.run_in(project, tool, args + [prefix + unit + suffix for unit in units], log)
        if rc:
            raise RuntimeError(f"Replay libpng {tool} failed with code {rc}. See {log}")
    return str(output / "libpng.lib")


def ensure_standin2(kind, prebuilt):
    if kind in ("steam_api", "libogg", "libvorbis"):
        return ensure_import_lib(kind)
    if kind in ("ati", "nvtc"):
        return B.bitmap_library(STANDIN2_DIR, kind, prebuilt)
    if kind == "empty":
        return None
    if kind == "sdk_common_libcurl":
        out_rel = os.path.join(STANDIN2_DIR, "libcurl.lib")
        if not os.path.exists(os.path.join(REPO, out_rel)):
            os.makedirs(os.path.join(REPO, STANDIN2_DIR), exist_ok=True)
            os.symlink(os.path.join(SDK2013_LIB, "common/libcurl.lib"), os.path.join(REPO, out_rel))
        return out_rel
    if kind == "sdk_public_libprotobuf":
        out_rel = os.path.join(STANDIN2_DIR, "libprotobuf.lib")
        if not os.path.exists(os.path.join(REPO, out_rel)):
            os.makedirs(os.path.join(REPO, STANDIN2_DIR), exist_ok=True)
            os.symlink(os.path.join(SDK2013_LIB, "public/libprotobuf.lib"), os.path.join(REPO, out_rel))
        return out_rel
    if kind in ("tp_libpng", "tp_cryptlib"):
        fn = "libpng.lib" if kind == "tp_libpng" else "cryptlib.lib"
        out_rel = os.path.join(STANDIN2_DIR, fn)
        if not os.path.exists(os.path.join(REPO, out_rel)):
            os.makedirs(os.path.join(REPO, STANDIN2_DIR), exist_ok=True)
            os.symlink(os.path.join(TP_CACHE, "lib", fn), os.path.join(REPO, out_rel))
        return out_rel
    if kind == "cryptopp_compat":
        out_rel = os.path.join(STANDIN2_DIR, "cryptopp_compat.lib")
        if os.path.exists(os.path.join(REPO, out_rel)):
            return out_rel
        d = os.path.join(REPO, STANDIN2_DIR)
        os.makedirs(d, exist_ok=True)
        src = os.path.join(d, "cryptopp_compat.cpp")
        with open(src, "w") as f:
            f.write('#pragma comment(linker, "/alternatename:?DEFAULT_CHANNEL@CryptoPP@@3PBDB=?_win2_dc@@3PBDB")\n'
                    'extern const char *_win2_dc = "";\n'
                    'namespace CryptoPP { extern const char *DEFAULT_CHANNEL = ""; }\n')
        proj = os.path.dirname(STANDIN2_DIR)
        log = os.path.join(d, "_build.log")
        B.run_in(proj, "cl", ["/nologo", "/c", "/O2", "/MT", "/GS", "/Z7", "/FoRelease\\cryptopp_compat.obj", "Release\\cryptopp_compat.cpp"], log)
        B.run_in(proj, "lib", ["/nologo", "/OUT:Release\\cryptopp_compat.lib", "Release\\cryptopp_compat.obj"], log)
        return out_rel

    out_rel = os.path.join(STANDIN2_DIR, os.path.basename(prebuilt))
    out_abs = os.path.join(REPO, out_rel)
    if os.path.exists(out_abs):
        return out_rel
    d = os.path.join(REPO, STANDIN2_DIR)
    os.makedirs(d, exist_ok=True)
    log = os.path.join(d, "_build.log")
    proj = os.path.dirname(STANDIN2_DIR)
    if kind == "libz":
        objs = []
        for f in sorted(os.listdir(LIBZ_OBJS)):
            if f.endswith(".obj"):
                o = "libz_" + f
                shutil.copyfile(os.path.join(LIBZ_OBJS, f), os.path.join(d, o))
                objs.append("Release\\" + o)
        rc, _ = B.run_in(proj, "lib", ["/nologo", "/OUT:Release\\" + os.path.basename(prebuilt)] + objs, log)
        print("  stand-in %s rc=%d (%d objs)" % (out_rel, rc, len(objs)))
        return out_rel
    raise KeyError(kind)


def engine_steam_api(sdk):
    """Resolve the x86 import library without overwriting the shared stand-in."""
    library = Path(sdk, "redistributable_bin", "steam_api.lib").resolve()
    expected = "9209583d27793c3533c873c593a4698b5f8938ff09e87aba816686dea682f603"
    if hashlib.sha256(library.read_bytes()).hexdigest() != expected:
        raise ValueError(f"Expected the Steamworks 1.52 Win32 import library at {library}")
    return "Z:" + str(library).replace("/", "\\")


def engine_link_sources(sources):
    """Keep VPC order except for the client session and Workshop objects."""
    workshop = {"engine/cblackmesaworkshopbase.cpp", "engine/cblackmesaworkshopclient.cpp"}
    ordered, tail = [], []
    for source in sources:
        if source["path"].lower() in workshop:
            tail.append(source)
        else:
            ordered.append(source)
    # The session manager follows cdll_engine_int and precedes the demo player.
    session = next((s for s in ordered if s["path"] == "engine/cl_sessionmanager.cpp"), None)
    demo = next((s for s in ordered if s["path"] == "engine/cl_demo.cpp"), None)
    if session and demo:
        ordered.remove(session)
        ordered.insert(ordered.index(demo), session)
    return ordered + tail


# The Win32 server places these objects together just before the navigation
# mesh. The SDK puts Func_Monitor in Source Files and BMS supplies its own
# ai_allymanager. See reports/windows-server-order.md for the map comparison.
SERVER_HL2_ORDER = (
    "npc_playercompanion",
    "ai_behavior_actbusy", "ai_behavior_functank", "ai_behavior_holster", "ai_behavior_operator",
    "ai_allymanager", "env_speaker", "env_starfield", "rotorwash",
    "func_monitor", "func_tank", "script_intro", "script_intro_shared",
    "npc_bullseye", "npc_crow", "proto_sniper",
)

# The BMS VPC lists sources by directory. The Win32 server instead groups
# them by feature after world.cpp. A trailing * keeps the rest of a family
# in filename order. Explicit names take precedence over family matches.
# See reports/windows-server-order.md for the procedure and startup evidence.
SERVER_BMS_ORDER = (
    "bm_ai_depositions", "bm_damage", "bm_eventlog", "bms_ammodef", "bms_client",
    "bms_game_instance_data", "bms_gamevars_shared", "bms_hitgroup_special",
    "bms_shareddefs", "bms_usermessages", "bms_achievements", "logic_achievement",
    "attackcomponent_*", "gamesystem_attackprocessor", "behaviortreenode_*",
    "bms_bot_temp", "ai_bot_*", "botai*", "groundbotai*",
    "nextbot", "nextbotgroundlocomotion", "nextbotmanager", "simple_bot",
    "nextbotbodyinterface", "nextbotcomponentinterface", "nextbotintentioninterface",
    "nextbotinterface", "nextbotlocomotioninterface", "nextbotvisioninterface",
    "func_nav_prerequisite", "nextbotchasepath", "nextbotpath*", "nextbotplayer*",
    "bot_zombie", "entity_player_base", "director*",
    "animated_follower", "camera_death", "bm_healthcharger", "bm_suitcharger", "bm_basecharger",
    "env_*", "filter_*", "func_*", "entity_mp_gamerules", "entity_roundstart", "entity_roundwin",
    "mp_round_time", "info_*", "item_*", "item_basepickup", "logic_*", "misc_*",
    "point_weaponstrip", "prop_*", "lensflare", "bm_ambient_generic", "te_bullet", "te_tau_beam",
    "bms_tracerbullet", "bms_triggers", "trigger_*", "music_track",
    "bms_gamemovement", "bms_movedata", "bms_playermove", "hl_gamemovement",
    "bm_mp_*", "bm_sp_gamerules", "bms_dm_entityfilter", "bms_grstatebase",
    "bms_intermissionstate", "bms_roundstate", "bms_warmupstate",
    "achievementsystem", "autoaimsystem", "bms_auto_map_loader", "bms_gib_manager_*",
    "bms_mp_statistics", "bms_ragdoll_manager", "chapterunlocksystem", "charactersystem",
    "cratespewmanager", "entityinfosystem", "gravityresetter", "inboundtramhack",
    "physicscachesystem", "squadmanagersystem", "grenade_*", "bms_basedetenator",
    "bms_basegrenade", "bms_baseprojectile", "bm_heatmap", "bm_killstreak_announcer",
    "characterfile", "bm_nav_*", "ai_base*", "ai_behavior_*", "ai_behavior_assault_marine",
    "ai_behavior_assault_shared", "ai_rotorwash", "bms_debug_npcs", "gamesystem_tacticalawareness",
    "ai_goal_throw_prop", "npc_hecu_marine", "npc_gman", "npc_human_*", "npc_apache",
    "npc_osprey", "npc_sentry_*", "npc_vehicle_*", "npc_xenturret", "ai_motor_track", "npc_*",
    "bm_params_*", "bms_pickup_controller", "playercollector", "bms_player", "bms_player_shared",
    "bm_playeranimstate", "bms_shared_utils", "dopplereffecthelper", "dynamiclighthelper",
    "particleemitterhelper", "targetmotionevent", "bm_voicemanager", "te_blackmesa_shot",
    "weapon_*", "bms_weapon_*", "weapon_gluon", "weapon_gluon_shared", "bms_viewmodel",
)


def server_bms_order(stem):
    if stem in SERVER_BMS_ORDER:
        return SERVER_BMS_ORDER.index(stem)
    for index, name in enumerate(SERVER_BMS_ORDER):
        if name.endswith("*") and stem.startswith(name[:-1]):
            return index
    return len(SERVER_BMS_ORDER)


# The Linux VPC gives some of the Win32 source files numbered names. Sort
# these with their original peers in Source Files. The value names the next
# object in that folder. See reports/windows-client-order.md.
CLIENT_SOURCE_BEFORE = {
    "init_0197": "beam_shared.cpp",       # Workshop importer
    "init_0331": "death_pose.cpp",        # CSM parallel splits
    "hud_chat": "hud_closecaption.cpp",
    "init_0533": "initializer.cpp",       # Steam Input
    "init_0547": "obstacle_pushaway.cpp",  # Light editor
    "init_0002": "stringregistry.cpp",    # Steam ID
}

# Use the initializer number alone for the reconstructed units. Keep the
# rest of each family in filename order unless it has an explicit position.
CLIENT_BMS_ORDER = (
    "bms_ammodef", "init_0198", "c_bms_clientragdoll", "hl2_clientmode", "bms_gamevars_shared",
    "bms_input_win", "bms_shareddefs", "botai*", "c_botai", "c_nextbot", "entity_player_base",
    "director_common", "c_director_resource", "init_0242", "init_0243", "fx_tracer",
    "c_animated_follower", "camera_death", "bm_healthcharger", "bm_suitcharger", "bm_basecharger",
    "c_env_*", "env_*", "c_func_bm_tracktrain", "func_simpleladder", "init_0218",
    "info_teleport_destination", "c_item_battery", "init_0266", "c_prop_*", "prop_*",
    "lensflare", "c_bm_ambient_generic", "te_brassejectmanager", "te_bullet", "te_tau_beam",
    "trigger_*", "c_music_track", "init_0240", "bms_gamemovement", "bms_movedata",
    "init_0203", "hl_gamemovement", "bm_mp_*", "bm_sp_gamerules", "bms_grstatebase",
    "bms_intermissionstate", "bms_roundstate", "bms_warmupstate", "init_0003", "init_0004",
    "bms_gib_manager_*", "bms_ragdoll_manager", "init_0238", "init_0275", "init_0276", "init_0277",
    "init_0278", "bms_proxyuimessage", "init_0280", "c_stickybolt", "c_grenade_hornet",
    "bms_basedetenator", "bms_basegrenade", "bms_baseprojectile", "init_0241", "bm_killstreak_announcer",
    "init_0254", "init_0255", "init_0256", "init_0257", "init_0258", "init_0259", "init_0260",
    "init_0261", "init_0262", "init_0263", "init_0264", "characterfile", "c_npc_human_assassin",
    "c_npc_zombie_hev", "c_npc_sentry_ground", "c_npc_alien_slave", "c_barnacle", "c_npc_*",
    "init_0265", "bm_params_manager", "bm_params_weapons", "loadingscreen_resize", "bms_player_shared",
    "c_bms_player", "bm_playeranimstate", "init_0204", "init_0206", "init_0286", "init_0288",
    "init_0289", "init_0282", "init_0283", "init_0284", "init_0285", "init_0205", "init_0248",
    "init_0290", "init_0291", "init_0292", "hud_credits", "init_0293", "init_0294", "init_0295",
    "hud_deathnotice", "init_0297", "init_0298", "hud_health", "init_0300", "init_0301", "init_0251",
    "hud_itempickup", "init_0303", "init_0304", "init_0305", "init_0306", "init_0308",
    "hud_weaponselection", "init_0309", "init_0310", "te_blackmesa_shot", "weapon_*",
    "bms_weapon_base*", "init_0237", "weapon_gluon_shared", "bms_viewmodel", "episodic_screenspaceeffects",
)


def client_link_key(path):
    filename = os.path.basename(path)
    stem = Path(filename).stem
    if stem.startswith("init_"):
        stem = stem[:9]
    if stem in CLIENT_SOURCE_BEFORE:
        return "/source files", 0, CLIENT_SOURCE_BEFORE[stem], -1
    if stem in CLIENT_BMS_ORDER:
        return "/source files/bms", CLIENT_BMS_ORDER.index(stem), filename
    if "/bms/" in path or stem == "c_prop_scalable":
        for i, name in enumerate(CLIENT_BMS_ORDER):
            if name.endswith("*") and stem.startswith(name[:-1]):
                return "/source files/bms", i, filename
        return "/source files/bms", len(CLIENT_BMS_ORDER), filename
    return None


def game_link_sources(game, sources):
    """Recover the Win32 project folders lost in the flat Linux BMS manifests."""
    sdk = M.Module(game, f"game/{game}/{game}_hl2.vpc")
    folders = {sdk.p.rel(f["path"]).lower(): f["folder"].lower() for f in sdk.p.files}
    hl2_order = {name + ".cpp": i for i, name in enumerate(SERVER_HL2_ORDER)} if game == "server" else {}

    def folder(path):
        name = Path(path).stem
        # The server's session handler follows Replay and precedes Source Files.
        # This sort key represents its position, not a known VPC folder name.
        if game == "server" and path == "game/shared/sessionmanager.cpp":
            return "/session"
        if game == "server" and ("/navui/" in path or name in {
                "bms_nav_ui", "vgui_controls", "vgui_gamedll_int"}):
            return "/source files/ui"
        if "/bms/" in path:
            return "/source files/bms"
        if "/nextbot/" in path:
            return "/source files/bms/nextbot"
        if name.startswith("nav_"):
            return "/source files/navigation mesh"
        if path in folders:
            return folders[path]
        if "/hl2/" in path or "/episodic/" in path:
            return "/source files/hl2 dll"
        if name.startswith(("te_", "c_te_")):
            return "/source files/temporary entities"
        return "/source files"

    # Like Module.generator_order, visit a folder's files before its children.
    # Only the BMS inputs participate, including the Windows-only additions.
    def key(source):
        path = source["path"].lower()
        filename = os.path.basename(path)
        if game == "client":
            return client_link_key(path) or (folder(path), 0, filename, 0)
        if filename in hl2_order:
            return "/source files/hl2 dll", hl2_order[filename], filename
        if game == "server":
            stem = Path(filename).stem
            # Resolve the build factories before the game panels pull individual
            # controls out of vgui_controls.lib.
            if stem in {"vgui_controls", "vgui_gamedll_int"}:
                return "/source files/ui", 0, filename
            if stem == "bms_nav_ui":
                return "/source files/ui", len(hl2_order), ""
            # The server groups the achievement entity with the BMS achievements
            # and the public character sliders with the announcer and BM nav.
            if "/bms/" in path or "/nextbot/" in path or path in {
                    "game/server/logic_achievement.cpp", "public/characterfile.cpp"}:
                return "/source files/bms", server_bms_order(stem), filename
        return folder(path), len(hl2_order), filename

    return sorted(sources, key=key)


class Builder2(B.Builder):
    def __init__(self, a):
        super().__init__(a)
        self.use_ftol3 = not a.no_ftol3

    def compile(self, name, m):
        proj, out = m["project_dir"], self.outdir(m)
        os.makedirs(os.path.join(REPO, out), exist_ok=True)
        log = os.path.join(REPO, out, "_build.log")
        want = set(self.a.files.split(",")) if self.a.files else None
        extra_defs = EXTRA_PROJ_DEFINES.get(name.lower(), [])
        groups, order, failed = {}, [], []
        for s in m["sources"]:
            if s.get("missing"):
                print("  missing source %s" % s["path"])
                continue
            if s["path"] in SKIP_SOURCES:
                continue
            if want and os.path.basename(s["path"]) not in want and s["path"] not in want:
                continue
            obj_name = os.path.splitext(os.path.basename(s["path"]))[0] + ".obj"
            obj_abs = os.path.join(REPO, out, obj_name)
            if s["lang"] in ("c++", "c"):
                pch = s.get("pch")
                # server_bms.vpc omits /Yc on stdafx.cpp (Linux VPC ignored /Yc)
                if s["path"] == "game/server/stdafx.cpp":
                    pch = "create"
                # If a file marked /Yu doesn't actually #include the PCH header (e.g. public/*.cpp in
                # server_bms.vpc, empty init_*.cpp in client_bms.vpc, CBlackMesaWorkshopClient.cpp),
                # compile it without PCH to avoid MSVC C1010.
                if pch == "use":
                    hdr = s.get("pch_header") or m.get("pch_header")
                    if hdr:
                        with open(os.path.join(REPO, s["path"]), errors="replace") as source:
                            txt = source.read(8192)
                        if not re.search(r'#\s*include\s*["<]' + re.escape(hdr) + r'[">]', txt, re.I):
                            pch = None
                if self.a.skip_existing and os.path.exists(obj_abs):
                    if pch != "create":
                        continue
                    pf = (s.get("pch_file") or m.get("pch_file") or "$(IntDir)/%s.pch" % name)
                    pf = pf.replace("$(IntDir)/", "Release/").replace("$(IntDir)", "Release").replace("\\", "/")
                    if os.path.exists(os.path.join(REPO, proj, pf)):
                        continue
                cl = s.get("cl", m["cl"]) + B.FILE_CL.get(s["path"], [])
                if name == "server_bms" and s["path"] == "game/server/vgui_gamedll_int.cpp":
                    # VC12 keeps the four panel functions in declaration order without COMDAT sorting.
                    cl = ["/Gy-" if flag == "/Gy" else flag for flag in cl]
                if not self.a.zi:
                    cl = ["/Z7" if x == "/Zi" else x for x in cl]
                defs = s.get("defines", m["defines"]) + B.EXTRA_DEFINES + B.PROJECT_DEFINES.get(name, []) + extra_defs
                # dedupe preserving order
                defs = list(dict.fromkeys(defs))
                incs = s.get("includes", m["includes"])
                key = (tuple(cl), tuple(defs), tuple(incs), pch, s.get("pch_header"), s.get("pch_file"))
                if key not in groups:
                    groups[key] = []
                    order.append(key)
                groups[key].append(s["path"])
            elif s["lang"] == "asm":
                if self.a.skip_existing and os.path.exists(obj_abs):
                    continue
                rc, dt = B.run_in(proj, "ml", ["/nologo", "/safeseh", "/c", "/Cp", "/Zi",
                                               "/FoRelease\\" + obj_name, B.relto(proj, s["path"])], log)
                print("  ml %s rc=%d %.0fs" % (s["path"], rc, dt))
                if rc:
                    failed.append(s["path"])
            elif s["lang"] == "mc":
                base = os.path.splitext(os.path.basename(s["path"]))[0]
                rc, dt = B.run_in(proj, "mc", ["-um", B.relto(proj, s["path"]), "-z", base + "Events"], log)
                print("  mc %s rc=%d" % (s["path"], rc))
                if rc:
                    failed.append(s["path"])
            elif s["lang"] == "rc":
                res_abs = os.path.join(REPO, out, os.path.splitext(os.path.basename(s["path"]))[0] + ".res")
                if self.a.skip_existing and os.path.exists(res_abs):
                    continue
                rc, dt = B.run_in(proj, "rc", ["/nologo", "/d", "NDEBUG", "/l", "0x409",
                                               "/i", B.relto(proj, "devtools/bytematch/bms/win/rc-include"),
                                               "/fo", "Release\\" + os.path.splitext(os.path.basename(s["path"]))[0] + ".res",
                                               B.relto(proj, s["path"])], log)
                print("  rc %s rc=%d" % (s["path"], rc))
                if rc:
                    failed.append(s["path"])
        order.sort(key=lambda k: 0 if k[3] == "create" else 1)
        chunk_sz = max(1, self.a.chunk)
        for key in order:
            cl, defs, incs, pch, pch_hdr, pch_file = key
            all_files = groups[key]
            for i in range(0, len(all_files), chunk_sz):
                files = all_files[i:i + chunk_sz]
                args = ["/nologo", "/c"] + list(cl)
                if len(files) > 1 and self.a.jobs > 1:
                    args.append("/MP%d" % min(self.a.jobs, len(files)))
                args += ["/D" + d for d in defs if d]
                args += ["/I" + (B.relto(proj, inc) or ".") for inc in incs]
                if pch:
                    hdr = pch_hdr or m.get("pch_header")
                    if hdr:
                        pf = (pch_file or m.get("pch_file") or "$(IntDir)/%s.pch" % name).replace("$(IntDir)/", "Release\\").replace("$(IntDir)", "Release").replace("/", "\\")
                        args += ["/Yc" + hdr if pch == "create" else "/Yu" + hdr, "/Fp" + pf]
                args += ["/FoRelease\\", "/errorReport:none"]
                if self.a.zi:
                    args.append("/FdRelease\\vc120.pdb")
                args += [B.relto(proj, f) for f in files]
                rc, dt = B.run_in(proj, "cl", args, log)
                tag = " [pch %s]" % pch if pch else ""
                prog = " (%d/%d)" % (min(i + len(files), len(all_files)), len(all_files)) if len(all_files) > chunk_sz else ""
                print("  cl %d file(s)%s%s rc=%d %.0fs" % (len(files), tag, prog, rc, dt), flush=True)
                if rc:
                    # A failed cl invocation may leave objects from an earlier build.
                    failed.extend(files)
        return failed

    def build(self, name, dep=False):
        key = resolve_module_name(name)
        if key in self.built:
            return self.built[key]
        if any(key in overrides.values() for overrides in ARCHIVE_OVERRIDES.values()):
            project, variant = key.rsplit("_", 1)
            m = M.module(project)
            m["project_dir"] = os.path.join(m["project_dir"], variant)
            os.makedirs(os.path.join(REPO, m["project_dir"]), exist_ok=True)
        else:
            m = M.module(key)
        mod_stem = os.path.splitext(os.path.basename(key))[0] if key.endswith(".vpc") else key
        # Opt into the engine's original project inputs as a set. Keep the
        # stand-in build reproducible on machines without Steamworks 1.52.
        engine_sdk = os.environ.get("BMS_WIN_ENGINE_SDK") if mod_stem == "engine" else None
        if engine_sdk:
            # The VPC reader applies the last condition in the continued client
            # PCH list to every file. Only cl_null.cpp requires $DEDICATED.
            m["sources"] = [s for s in m["sources"] if s["path"] != "engine/cl_null.cpp"]
        if mod_stem == "client_bms":
            # BMS registers its DMX factory in bm_params_weapons.cpp. The VPC
            # drops weapon_parse.cpp but only drops its default factory on POSIX.
            m["sources"] = [s for s in m["sources"] if s["path"] != "game/shared/weapon_parse_default.cpp"]
        if mod_stem in OUTPUT_OVERRIDE:
            m["output"] = OUTPUT_OVERRIDE[mod_stem]
        overrides = ARCHIVE_OVERRIDES.get(mod_stem)
        if overrides:
            m["libs"] = [dict(lib, project=overrides[lib["project"]])
                         if lib.get("project") in overrides else lib for lib in m["libs"]]
        have_srcs = {s["path"].lower() for s in m["sources"]}
        for es in EXTRA_SOURCES.get(mod_stem.lower(), []):
            if es["path"].lower() not in have_srcs:
                m["sources"].append(dict(es))
                have_srcs.add(es["path"].lower())
        self.built[key] = m
        proj, out = m["project_dir"], self.outdir(m)
        deps = []
        lib_entries = []
        if m["type"] != "lib" and not self.a.no_deps:
            for l in m["libs"]:
                if l.get("project"):
                    d = self.build(l["project"], True)
                    deps.append(d)
                    lib_entries.append(("dep", d))
                elif l.get("implib"):
                    if l["implib"] == "steam_api":
                        lib_entries.append(("prebuilt", "steam_api.lib"))
                    else:
                        d = self.build(l["implib"], True)
                        deps.append(d)
                        lib_entries.append(("dep", d))
                elif l.get("prebuilt") and l["prebuilt"] in PREBUILT_TO_PROJECT:
                    d = self.build(PREBUILT_TO_PROJECT[l["prebuilt"]], True)
                    deps.append(d)
                    lib_entries.append(("dep", d))
                elif l.get("prebuilt"):
                    lib_entries.append(("prebuilt", l["prebuilt"]))
                elif l.get("external"):
                    lib_entries.append(("prebuilt", l["external"]))
            for extra_p in EXTRA_PROJ_LIBS.get(mod_stem.lower(), []):
                if not any(k == "dep" and v.get("output") == extra_p for k, v in lib_entries):
                    d = self.build(extra_p, True)
                    deps.append(d)
                    lib_entries.append(("dep", d))
            for extra_pb in EXTRA_PREBUILT_LIBS.get(mod_stem.lower(), []):
                lib_entries.append(("prebuilt", extra_pb))

        print("== %s (%s -> %s, %s, %d sources)" % (mod_stem, m["type"], m["output"], proj, len(m["sources"])))
        out_abs = os.path.join(REPO, out)
        if self.a.clean and not dep and os.path.isdir(out_abs):
            if os.path.islink(out_abs):
                for entry in os.listdir(out_abs):
                    ep = os.path.join(out_abs, entry)
                    if os.path.isdir(ep) and not os.path.islink(ep):
                        shutil.rmtree(ep)
                    else:
                        os.unlink(ep)
            else:
                shutil.rmtree(out_abs)
        os.makedirs(out_abs, exist_ok=True)
        if dep and self.a.deps_existing:
            # An existing archive is sufficient even in a tree without its loose objects.
            archive = os.path.join(out, m["output"] + ".lib")
            if os.path.isfile(os.path.join(REPO, archive)):
                if m["type"] == "lib":
                    m["_lib"] = archive
                else:
                    m["_implib"] = archive
                    ext = ".exe" if m["type"] == "exe" else ".dll"
                    m["_bin"] = os.path.join(out, m["output"] + ext)
                return m
            failed = self.compile(mod_stem, m)
        else:
            failed = [] if self.a.no_compile else self.compile(mod_stem, m)
        if failed:
            print("  FAILED (%d): %s" % (len(failed), " ".join(failed[:10])))
        if self.a.files and not self.a.link:
            return m
        log = os.path.join(REPO, out, "_build.log")
        objs = []
        asm_objs = []
        seen = set()
        sources = m["sources"]
        if mod_stem in ("client_bms", "server_bms"):
            sources = game_link_sources(m["output"], sources)
        elif mod_stem == "engine":
            sources = engine_link_sources(sources)
        for s in sources:
            if s["lang"] in ("c++", "c", "asm") and not s.get("missing") and s["path"] not in SKIP_SOURCES:
                o = os.path.splitext(os.path.basename(s["path"]))[0] + ".obj"
                if o.lower() in seen:
                    print("  warning: object name clash %s" % o)
                seen.add(o.lower())
                if os.path.exists(os.path.join(REPO, out, o)):
                    if s["lang"] == "asm":
                        asm_objs.append("Release\\" + o)
                    else:
                        objs.append("Release\\" + o)
                else:
                    print("  missing object %s" % o)
        # MSBuild Link task puts MASM outputs (pointeroverride.obj) before ClCompile outputs
        objs = asm_objs + objs
        m["_objs"] = [os.path.join(out, o.split("\\", 1)[1]) for o in objs]
        if m["type"] == "lib":
            rc, dt = B.run_in(proj, "lib", ["/nologo", "/OUT:Release\\%s.lib" % m["output"]] + objs, log)
            print("  lib %s.lib rc=%d %.0fs" % (m["output"], rc, dt))
            m["_lib"] = os.path.join(out, m["output"] + ".lib")
            return m
        if self.a.no_link:
            return m

        libs = []
        seen_libs = set()
        def add_lib(rel):
            if not rel:
                return
            k = rel.lower()
            if k not in seen_libs:
                seen_libs.add(k)
                libs.append(B.relto(proj, rel))

        output = m["output"].lower()
        sorted_archives = output in {"client", "engine", "gameui", "replay"}
        bundled_bitmap = sorted_archives or output == "vguimatsurface"
        sorted_references = bundled_bitmap or output in {
            "dedicated", "gameui2", "launcher", "server", "serverbrowser", "stdshader_dbg", "vaudio_vorbis", "vgui2",
        }
        project_refs = []
        for kind, val in lib_entries:
            if kind == "dep":
                path = val.get("_lib") or val.get("_implib")
                if bundled_bitmap and val["output"] == "bitmap":
                    path = self.sdk_bitmap(val)
                if (mod_stem == "client_bms" or output in ("engine", "server")) and val["output"] == "tier1":
                    # tier1.vpc includes the RPC import library in the archive.
                    # Resolve uniqueid.obj's imports on the first pass, keeping
                    # the original tier1.lib for the other DLLs.
                    args = ["/nologo", r"/OUT:Release\tier1.lib", B.relto(proj, path), "Rpcrt4.lib"]
                    rc, _ = B.run_in(proj, "lib", args, log)
                    if rc:
                        raise RuntimeError(f"Cannot archive tier1 with Rpcrt4.lib. See {log}")
                    path = os.path.join(out, "tier1.lib")
                if output == "vguimatsurface" and val["output"] == "vgui_surfacelib":
                    # The surface implementation precedes the sorted project references.
                    add_lib(path)
                elif sorted_references:
                    project_refs.append(B.relto(proj, path))
                else:
                    add_lib(path)
            else:
                pb = val
                if pb in B.SKIP_LIBS:
                    continue
                if engine_sdk and pb == "steam_api.lib":
                    project_refs.append(engine_steam_api(engine_sdk))
                elif output == "replay" and STANDIN2_MAP.get(pb) == "tp_libpng":
                    add_lib(replay_png(proj))
                elif pb in STANDIN2_MAP:
                    add_lib(ensure_standin2(STANDIN2_MAP[pb], pb))
                    if STANDIN2_MAP[pb] == "tp_cryptlib":
                        add_lib(ensure_standin2("cryptopp_compat", "cryptopp_compat.lib"))
                elif os.path.exists(os.path.join(REPO, pb)):
                    add_lib(pb)
                else:
                    print("  warning: skipping missing prebuilt %s" % pb)

        # MSBuild places project $Lib entries (e.g. lzma.lib with _LZMA_PROB32 LzmaDec.obj)
        # before source_dll_base's tier1.lib (alphabetical <AdditionalDependencies>).
        lzma_idx = next((i for i, x in enumerate(libs) if os.path.basename(x.replace("\\", "/")).lower() == "lzma.lib"), None)
        tier1_idx = next((i for i, x in enumerate(libs) if os.path.basename(x.replace("\\", "/")).lower() == "tier1.lib"), None)
        if lzma_idx is not None and tier1_idx is not None and lzma_idx > tier1_idx:
            libs.insert(tier1_idx, libs.pop(lzma_idx))

        # Match the archive order used by the retail links. Most of these
        # modules put ConnectInterfaces before the tier1 code.
        if output in {"datacache", "scenefilecache", "shaderapiempty", "soundemittersystem", "vstdlib"}:
            archives = {lib.rsplit("\\", 1)[-1].lower(): lib for lib in libs}
            tier1 = archives.get("tier1.lib")
            if tier1 is not None:
                early = {
                    "shaderapiempty": ("interfaces.lib", "tier0.lib"),
                    "vstdlib": ("interfaces.lib", "tier0.lib"),
                }.get(output, ("interfaces.lib",))
                for name in early:
                    if (archive := archives.get(name)) is not None:
                        libs.remove(archive)
                        libs.insert(libs.index(tier1), archive)

        # Static libraries' own prebuilts
        for d in deps:
            if d["type"] == "lib":
                for l in d["libs"]:
                    pb = l.get("prebuilt") or l.get("external")
                    if not pb or pb in B.SKIP_LIBS:
                        continue
                    if bundled_bitmap and d["output"] == "bitmap" and pb in B.STANDINS:
                        continue
                    if pb in STANDIN2_MAP:
                        add_lib(ensure_standin2(STANDIN2_MAP[pb], pb))
                    elif os.path.exists(os.path.join(REPO, pb)):
                        add_lib(pb)

        if sorted_archives:
            # Sort built dependencies and codecs together.
            project_refs.extend(libs)
            libs = []

        for f in m["file_libs"]:
            p = f["path"]
            if (f.get("missing") or not os.path.exists(os.path.join(REPO, p))) and p.lower().startswith("dx9sdk/lib/"):
                cand = "dx9sdk/lib/x86/" + os.path.basename(p)
                if os.path.exists(os.path.join(REPO, cand)):
                    p = cand
            if os.path.exists(os.path.join(REPO, p)):
                # The engine's three DirectSound GUIDs follow dmxloader in .rdata.
                if output == "engine" and os.path.basename(p).lower() == "dxguid.lib":
                    project_refs.append(B.relto(proj, p))
                else:
                    add_lib(p)
            else:
                print("  warning: missing file_lib %s" % p)

        res = ["Release\\" + os.path.splitext(os.path.basename(s["path"]))[0] + ".res"
               for s in m["sources"] if s["lang"] == "rc" and not s.get("missing")]
        res = [r for r in res if os.path.exists(os.path.join(REPO, proj, r.replace("\\", "/")))]
        ext = ".exe" if m["type"] == "exe" else ".dll"
        outname = m["output"] + ext
        # If Release is symlinked to slow external storage (/Volumes/Expansion), write the PDB
        # on fast internal SSD first and move it into Release/ after link (5-10x faster link).
        out_abs = os.path.join(REPO, out)
        use_tmp_pdb = os.path.islink(out_abs)
        tmp_pdb_rel = os.path.join(STANDIN2_DIR, "_tmp_%s.pdb" % m["output"])
        pdb_arg = B.relto(proj, tmp_pdb_rel) if use_tmp_pdb else ("Release\\%s.pdb" % m["output"])
        args = ["/NOLOGO"] + m["link"] + [
            "/OUT:Release\\" + outname,
            "/PDB:" + pdb_arg,
            "/MAP:Release\\%s.map" % m["output"],
            "/ERRORREPORT:NONE",
        ]
        if use_tmp_pdb or m["output"] in B.PDB_DIRECTORIES:
            args.append(B.pdb_altpath(m))
        if m["type"] == "dll":
            args.append("/DLL")
            args.append("/IMPLIB:Release\\%s.lib" % m["output"])
        if m.get("def_file"):
            args.append("/DEF:" + B.relto(proj, m["def_file"]))
        if self.a.force_unresolved:
            args.append("/FORCE:UNRESOLVED")

        if mod_stem == "engine":
            # Resolve the engine export before the first string reference.
            # VC12 then extracts interface.obj before strtools.obj from tier1.
            args.append("/INCLUDE:_CreateInterface")

        # Link objects (including the CRT conversion helpers)
        for o in m["link_objects"]:
            if o == "lib/public/ftol3.obj":
                if self.use_ftol3:
                    args.append(B.relto(proj, B.crt_ftol3(STANDIN2_DIR)))
            elif os.path.exists(os.path.join(REPO, o)):
                args.append(B.relto(proj, o))

        have_basenames = {os.path.basename(x.replace("\\", "/")).lower() for x in libs + project_refs}
        if have_basenames & {"sdk_s3tc.lib", "bitmap_sdk.lib"}:
            have_basenames.add("nvtc.lib")
        sys_libs = [s for s in m["system_libs"] if s.lower() not in have_basenames]
        for s in EXTRA_SYS_LIBS.get(mod_stem.lower(), []):
            if s.lower() not in {x.lower() for x in sys_libs}:
                sys_libs.append(s)
        args += objs + res
        if project_refs:
            # These MSBuild links place system and explicit inputs before project references.
            args += sys_libs + libs
            archives = {path.rsplit("\\", 1)[-1].lower(): path for path in project_refs}
            late_libs = []
            if output == "stdshader_dbg":
                # Resolve the CRT, its name aliases and import thunks before ConnectInterfaces.
                late_libs = ["libcmt.lib", "oldnames.lib", "kernel32.lib", archives.pop("interfaces.lib")]
            args += [archives[name] for name in sorted(archives)] + late_libs
        else:
            args += libs + sys_libs
        rc, dt = B.run_in(proj, "link", args, log)
        B.wineserver_kill()
        if use_tmp_pdb:
            tmp_pdb_abs = os.path.join(REPO, tmp_pdb_rel)
            if os.path.exists(tmp_pdb_abs):
                shutil.move(tmp_pdb_abs, os.path.join(out_abs, m["output"] + ".pdb"))
        print("  link %s rc=%d %.0fs" % (outname, rc, dt), flush=True)
        m["_implib"] = os.path.join(out, m["output"] + ".lib")
        m["_bin"] = os.path.join(out, outname)
        return m


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("modules", nargs="+")
    ap.add_argument("-j", "--jobs", type=int, default=2)
    ap.add_argument("--files", help="comma-separated sources to compile; skips lib/link unless --link")
    ap.add_argument("--link", action="store_true")
    ap.add_argument("--no-link", action="store_true")
    ap.add_argument("--no-compile", action="store_true")
    ap.add_argument("--no-deps", action="store_true")
    ap.add_argument("--deps-existing", action="store_true")
    ap.add_argument("--skip-existing", action="store_true", help="skip compiling sources whose .obj already exists")
    ap.add_argument("--chunk", type=int, default=25, help="max files per cl invocation")
    ap.add_argument("--clean", action="store_true")
    ap.add_argument("--no-ftol3", action="store_true", help="skip linking ftol3.obj")
    ap.add_argument("--zi", action="store_true", help="use /Zi + mspdbsrv instead of /Z7 (15x slower under wine)")
    ap.add_argument("--force-unresolved", action="store_true", help="pass /FORCE:UNRESOLVED to link (measurement link)")
    a = ap.parse_args()
    a.jobs = min(a.jobs, 2)  # Host load cap: at most /MP2
    if os.path.realpath(B.JENKINS_LINK) != os.path.realpath(REPO):
        sys.exit("%s must link to %s (ln -sfn %s %s)" % (B.JENKINS_LINK, REPO, REPO, B.JENKINS_LINK))
    lock = open(os.path.join(B.PREFIX, ".bms-win-build.lock"), "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except BlockingIOError:
        print("waiting for another build2.py in prefix-win2 ...", flush=True)
        fcntl.flock(lock, fcntl.LOCK_EX)
    b = Builder2(a)
    try:
        for n in a.modules:
            b.build(n)
    finally:
        B.wineserver_kill()


if __name__ == "__main__":
    main()
