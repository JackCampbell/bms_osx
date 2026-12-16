"""Black Mesa's 64-bit Darwin configuration (--build-games=bms on macOS)."""
import hashlib
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tarfile


# Valve's Steamworks redistributable for macOS (arm64 and x86_64), as packaged in the steamworks-sys crate.
STEAMWORKS_CRATE = 'https://static.crates.io/crates/steamworks-sys/steamworks-sys-0.9.0.crate'
STEAMWORKS_CRATE_SHA256 = '3b487041f3605bd8536079fc456c263ee6300a736b00c9bffdeec65328dbe4f3'
STEAMWORKS_MEMBER = 'steamworks-sys-0.9.0/lib/steam/redistributable_bin/osx/libsteam_api.dylib'
STEAMWORKS_SHA256 = '162b0c71e1e724582a884c95f2748cb20944a003e858c017dc6bdd10c18e1536'
FORMULAE = ('sdl2', 'freetype', 'fontconfig', 'curl', 'libogg', 'libvorbis', 'sdl2_mixer', 'qt@5',
            'openssl@3', 'libpng')
QT_FRAMEWORKS = ('QtQuick', 'QtSvg', 'QtQml', 'QtNetwork', 'QtGui', 'QtCore')


def options(opt):
    opt.add_option('--bms-arch', choices=('arm64', 'x86_64'),
                   help='configure the Black Mesa Darwin build for this architecture (default with '
                        '--build-games=bms: this Mac\'s)')
    opt.add_option('--bms-dedicated', action='store_true', help='build only the native dedicated server')
    opt.add_option('--bms-brew-opt', help='Homebrew opt directory for the target architecture')
    opt.add_option('--bms-steam-api',
                   help='native Steamworks or Steam bridge dylib (default: download the Steamworks redistributable)')
    opt.add_option('--bms-vendor-lib-dir', help='directory of native protobuf 2.6 and OpenVR libraries')


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def fetch_steamworks(conf, folder):
    """libsteam_api.dylib in folder, downloaded and checked the first time."""
    dylib = folder / 'libsteam_api.dylib'
    if dylib.is_file() and sha256(dylib) == STEAMWORKS_SHA256:
        return dylib
    folder.mkdir(parents=True, exist_ok=True)
    crate = folder / 'steamworks-sys.crate'
    conf.start_msg('Downloading the Steamworks redistributable')
    if subprocess.run(['curl', '-fsSL', '-o', str(crate), STEAMWORKS_CRATE]).returncode != 0:
        conf.end_msg('failed', color='RED')
        conf.fatal(f'Could not download {STEAMWORKS_CRATE}. Check the connection, or set --bms-steam-api.')
    if sha256(crate) != STEAMWORKS_CRATE_SHA256:
        conf.end_msg('checksum mismatch', color='RED')
        conf.fatal(f'{STEAMWORKS_CRATE} does not have the expected checksum')
    with tarfile.open(crate) as archive:
        dylib.write_bytes(archive.extractfile(STEAMWORKS_MEMBER).read())
    crate.unlink()
    if sha256(dylib) != STEAMWORKS_SHA256:
        conf.fatal(f'{STEAMWORKS_MEMBER} does not have the expected checksum')
    conf.end_msg('ok')
    return dylib


def default_brew(arch):
    """The Homebrew opt directory for arch: brew's own prefix when it builds for arch, else the standard one."""
    standard = {'arm64': '/opt/homebrew', 'x86_64': '/usr/local'}[arch]
    brew = shutil.which('brew')
    if brew and platform.machine() == arch:
        prefix = subprocess.run([brew, '--prefix'], capture_output=True, text=True).stdout.strip()
        if prefix:
            return Path(prefix) / 'opt'
    return Path(standard) / 'opt'


def configure(conf):
    if sys.platform != 'darwin':
        conf.fatal('The Black Mesa build requires macOS')
    arch = conf.options.bms_arch or platform.machine()
    if arch not in ('arm64', 'x86_64'):
        conf.fatal(f'Unsupported Mac architecture {arch}')
    deployment = {'arm64': '11.0', 'x86_64': '10.15'}[arch]
    conf.env.BMS_ARCH = arch
    conf.env.BMS_MACOS_MIN = deployment
    conf.env.DEST_OS = 'darwin'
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
                 else default_brew(arch)))
    conf.env.BMS_DEDICATED = conf.options.bms_dedicated
    needed = ('sdl2', 'curl') if conf.env.BMS_DEDICATED else FORMULAE
    missing = [formula for formula in needed if not (brew / formula).is_dir()]
    if missing:
        conf.fatal(f'Missing under {brew}: {" ".join(missing)}. Install them with: brew install {" ".join(missing)}')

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

    if conf.options.bms_steam_api:
        steam = Path(conf.options.bms_steam_api).resolve()
        if not steam.is_file():
            conf.fatal(f'--bms-steam-api: {steam} does not exist')
    else:
        steam = fetch_steamworks(conf, Path(conf.bldnode.abspath()) / 'steamworks')
    conf.env.BMS_STEAM = str(steam)
    conf.env.LIBPATH_STEAM = [str(Path(conf.bldnode.abspath()) / 'game' / 'bin')]
    conf.env.LIB_STEAM = ['steam_api']
    conf.msg('Black Mesa Darwin target', f'{arch}, macOS {deployment}, dependencies under {brew}')
