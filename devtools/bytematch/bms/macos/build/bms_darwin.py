"""Black Mesa's 64-bit Darwin configuration, loaded only with --bms-arch."""
from pathlib import Path
import sys


WORK_ROOT = Path('/Volumes/Expansion/mac-ports/blackmesa-work')
STEAMWORKS_DYLIB = (WORK_ROOT / 'engine/steamworks-sys/0.9.0/steamworks-sys-0.9.0'
                   / 'lib/steam/redistributable_bin/osx/libsteam_api.dylib')
UI_RESOURCES = '/Volumes/Expansion/mac-ports/blackmesa-work/int12/inputs/resources'
FORMULAE = ('sdl2', 'freetype', 'fontconfig', 'curl', 'libogg', 'libvorbis', 'sdl2_mixer', 'qt@5')
QT_FRAMEWORKS = ('QtQuick', 'QtSvg', 'QtQml', 'QtNetwork', 'QtGui', 'QtCore')


def options(opt):
    opt.add_option('--bms-arch', choices=('arm64', 'x86_64'),
                   help='configure the Black Mesa Darwin build')
    opt.add_option('--bms-dedicated', action='store_true', help='build only the native dedicated server')
    opt.add_option('--bms-brew-opt', help='Homebrew opt directory for the target architecture')
    opt.add_option('--bms-steam-api', default=str(STEAMWORKS_DYLIB),
                   help='native Steamworks or Steam bridge dylib')
    opt.add_option('--bms-vendor-lib-dir', help='directory of native protobuf 2.6 and OpenVR libraries')
    opt.add_option('--bms-ui-resources', default=UI_RESOURCES, help='directory containing BlackMesaUI.qrc')
    opt.add_option('--bms-metal-corpus', help='MSL recorded by tometal (-mtl_dump_shaders) to build the tometal_shaders.*.metallib libraries from')
    opt.add_option('--bms-metal-recipes', help='pipeline recipe list (merge_recipes.py) shipped as bin/tometal_pipelines.bin')


def configure(conf):
    if sys.platform != 'darwin':
        conf.fatal('--bms-arch requires macOS')
    arch = conf.options.bms_arch
    deployment = {'arm64': '11.0', 'x86_64': '10.15'}[arch]
    conf.env.BMS_ARCH = arch
    conf.env.BMS_MACOS_MIN = deployment     # also the shipped Metal shader libraries' target (build_metallib.py)
    conf.env.DEST_OS = 'darwin'
    if not conf.options.out:
        conf.fatal('Set --out to the directory for this architecture')

    conf.find_program('clang', var='CC')
    conf.find_program('clang++', var='CXX')
    conf.load('compiler_c compiler_cxx')
    conf.env.DEST_CPU = {'arm64': 'aarch64', 'x86_64': 'x86_64'}[arch]
    sdk = conf.cmd_and_log(['xcrun', '--sdk', 'macosx', '--show-sdk-path']).strip()
    flags = ['-arch', arch, '-isysroot', sdk, f'-mmacosx-version-min={deployment}']
    # --bms-arch returns before wscript applies --sanitize. Put the flags on
    # this list so CFLAGS, CXXFLAGS and LINKFLAGS all receive them; Clang
    # needs the runtime on the link line as well as at compile time.
    if conf.options.SANITIZE:
        flags += [f'-fsanitize={conf.options.SANITIZE}', '-fno-sanitize=vptr']
        if 'address' in conf.options.SANITIZE.split(','):
            flags.append('-fsanitize-recover=address')
    # Aliasing, floating-point and null-check behaviour as in the Linux release
    # build. Fused multiply-add stays off (IVP relies on a*b - a*b being zero).
    conf.env.CFLAGS = flags + ['-O2', '-fPIC', '-fno-omit-frame-pointer', '-g',
                               '-fno-strict-aliasing', '-ffast-math', '-fno-finite-math-only',
                               '-ffp-contract=off', '-fsigned-char',
                               '-fno-delete-null-pointer-checks', '-Werror=return-type']
    conf.env.CXXFLAGS = conf.env.CFLAGS + ['-std=gnu++11']
    conf.env.LINKFLAGS = flags + ['-Wl,-headerpad_max_install_names']
    if arch == 'arm64':
        conf.env.LINKFLAGS += ['-Wl,-dead_strip,-dead_strip_dylibs']
    conf.env.cxxshlib_PATTERN = '%s.dylib'
    conf.env.cshlib_PATTERN = '%s.dylib'
    conf.env.DEFINES = [
        'OSX=1', '_OSX=1', 'POSIX=1', '_POSIX=1', 'PLATFORM_POSIX=1',
        'PLATFORM_64BITS=1', 'GNUC', 'COMPILER_GCC', 'NO_HOOK_MALLOC',
        'NO_MEMOVERRIDE_NEW_DELETE', 'OVERRIDE_V_DEFINES', '_DARWIN_UNLIMITED_SELECT',
        'FD_SETSIZE=10240', 'VPROF_LEVEL=1',
    ]
    if arch == 'arm64':
        conf.env.DEFINES += ['PLATFORM_ARM64=1']
    else:
        # Clang rejects Crypto++ 5.6.1's Intel-syntax inline assembly. The define
        # changes class alignment in its headers, so every file gets it.
        conf.env.DEFINES += ['CRYPTOPP_DISABLE_ASM']

    # An arm64 SDK can supply the Intel compile pass. Intel linkage still
    # requires Intel slices, so prefer /usr/local/opt when they are installed.
    brew = Path(conf.options.bms_brew_opt or
                ('/usr/local/opt' if arch == 'x86_64' and
                 all((Path('/usr/local/opt') / name).is_dir() for name in FORMULAE)
                 else '/opt/homebrew/opt'))
    conf.env.BMS_DEDICATED = conf.options.bms_dedicated
    for formula in (('sdl2', 'curl') if conf.env.BMS_DEDICATED else FORMULAE):
        if not (brew / formula).is_dir():
            conf.fatal(f'{formula} is missing under {brew}')

    packages = {
        'SDL': ('sdl2', 'SDL2', 'SDL2'),
        'FREETYPE': ('freetype', 'freetype', 'freetype2'),
        'FONTCONFIG': ('fontconfig', 'fontconfig', ''),
        'CURL': ('curl', 'curl', ''),
        'OGG': ('libogg', 'ogg', ''),
        'VORBIS': ('libvorbis', 'vorbis', ''),
        'SDL_MIXER': ('sdl2_mixer', 'SDL2_mixer', 'SDL2'),
    }
    for key, (formula, library, headers) in packages.items():
        prefix = brew / formula
        conf.env[f'INCLUDES_{key}'] = [str(prefix / 'include' / headers)]
        conf.env[f'LIBPATH_{key}'] = [str(prefix / 'lib')]
        conf.env[f'LIB_{key}'] = [library]
    conf.env.INCLUDES_SDL += [str(brew / 'sdl2' / 'include')]

    if not conf.env.BMS_DEDICATED:
        qt = brew / 'qt@5'
        conf.env.FRAMEWORKPATH_QT5 = [str(qt / 'lib')]
        conf.env.FRAMEWORK_QT5 = list(QT_FRAMEWORKS)
        conf.env.CXXFLAGS_QT5 = ['-F' + str(qt / 'lib')]
        conf.env.INCLUDES_QT5 = [str(qt / 'include')] + [
            str(qt / 'lib' / (name + '.framework') / 'Headers') for name in QT_FRAMEWORKS
        ]
        for tool in ('moc', 'rcc'):
            conf.find_program(tool, path_list=[str(qt / 'bin')], var='QT_' + tool.upper())
        version = ''.join(conf.cmd_and_log(conf.env.QT_MOC + ['-v'], output=0))
        if '5.15.' not in version:
            conf.fatal(f'BlackMesaUI requires Qt 5.15, found {version.strip()}')
        conf.env.MOC_ST = '-o'
        conf.env.MOCCPPPATH_ST = '-I%s'
        conf.env.MOCDEFINES_ST = '-D%s'
        conf.env.BMS_QT = str(qt)
        conf.env.BMS_RESOURCES = str(Path(conf.options.bms_ui_resources).resolve())
        if not Path(conf.env.BMS_RESOURCES, 'BlackMesaUI.qrc').is_file():
            conf.fatal('BlackMesaUI.qrc missing. Set --bms-ui-resources to the extracted resources.')

    conf.env.LIB_ZLIB = ['z']
    conf.env.LIB_EDIT = ['edit']
    conf.env.LIB_ICONV = ['iconv']
    for key, formula, libs in (('OPENSSL', 'openssl@3', ['ssl', 'crypto']),
                               ('PNG', 'libpng', ['png'])):
        prefix = brew / formula
        conf.env[f'INCLUDES_{key}'] = [str(prefix / 'include')]
        conf.env[f'LIBPATH_{key}'] = [str(prefix / 'lib')]
        conf.env[f'LIB_{key}'] = libs

    vendor = conf.options.bms_vendor_lib_dir
    # Crypto++ is built from external/crypto++-5.61 by the project graph.
    for key, library in (('PROTOBUF', 'protobuf'), ('OPENVR', 'openvr_api')):
        conf.env[f'LIB_{key}'] = [library]
        if vendor:
            conf.env[f'LIBPATH_{key}'] = [str(Path(vendor).resolve())]

    steam = Path(conf.options.bms_steam_api).resolve()
    if not steam.is_file():
        conf.fatal('Set --bms-steam-api to a native Steamworks or Steam bridge dylib')
    conf.env.BMS_STEAM = str(steam)
    if conf.options.bms_metal_corpus:
        conf.env.BMS_METAL_CORPUS = str(Path(conf.options.bms_metal_corpus).resolve())
    if conf.options.bms_metal_recipes:
        conf.env.BMS_METAL_RECIPES = str(Path(conf.options.bms_metal_recipes).resolve())
    conf.env.LIBPATH_STEAM = [str(Path(conf.bldnode.abspath()) / 'game' / 'bin')]
    conf.env.LIB_STEAM = ['steam_api']
    conf.msg('Black Mesa Darwin target', f'{arch}, macOS {deployment}, dependencies under {brew}')
