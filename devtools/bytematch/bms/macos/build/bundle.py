#!/usr/bin/env python3
"""Optional arm64 Black Mesa.app packager, plus helpers for the default game layout."""
import argparse
import os
import plistlib
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


MACHO = {bytes.fromhex(x) for x in
         ('feedface', 'cefaedfe', 'feedfacf', 'cffaedfe', 'cafebabe', 'bebafeca')}
QML_MODULES = (
    'QtGraphicalEffects', 'QtQml', 'QtQuick', 'QtQuick.2', 'QtQuick.PrivateWidgets',
)
QT_KEEP = {
    'QtConcurrent', 'QtCore', 'QtDBus', 'QtGui', 'QtMacExtras',
    'QtMultimedia', 'QtMultimediaWidgets', 'QtNetwork', 'QtOpenGL',
    'QtPrintSupport', 'QtQml', 'QtQmlModels', 'QtQmlWorkerScript',
    'QtQuick', 'QtQuickControls2', 'QtQuickParticles', 'QtQuickShapes',
    'QtQuickTemplates2', 'QtQuickWidgets', 'QtSvg', 'QtWidgets',
    'QtXml',
}
BUNDLE_ID = 'com.crowbarcollective.blackmesa'
WORK_ROOT = Path('/Volumes/Expansion/mac-ports/blackmesa-work')
MIN_OS = '11.0'
SKIP_MACHO_SUFFIX = {
    '.qml', '.js', '.mjs', '.png', '.jpg', '.jpeg', '.gif', '.svg', '.icns',
    '.txt', '.plist', '.json', '.qmldir', '.qmltypes', '.qmlc', '.jsc',
    '.frag', '.vert', '.qsb', '.conf', '.xml', '.html', '.css', '.prl',
}


def run(cmd, **kwargs):
    return subprocess.run(cmd, check=True, **kwargs)


def otool_deps(path):
    text = subprocess.check_output(['otool', '-L', str(path)], text=True)
    deps = []
    for line in text.splitlines()[1:]:
        name = line.strip().split(' (', 1)[0]
        if name:
            deps.append(name)
    return deps


def is_macho(path):
    if not path.is_file() or path.is_symlink():
        return False
    if path.suffix.lower() in SKIP_MACHO_SUFFIX:
        return False
    with path.open('rb') as stream:
        return stream.read(4) in MACHO


def is_system_lib(name):
    return name.startswith('@') or name.startswith('/usr/lib/') or name.startswith('/System/')


def arches(path):
    text = subprocess.check_output(['lipo', '-info', str(path)], text=True)
    if 'are:' in text:
        return text.split('are:', 1)[1].split()
    if 'is architecture:' in text:
        return [text.split()[-1]]
    return []


def copy_macho(src, dest, target='arm64'):
    """Copy the target architecture's slice of src to dest. False when src has none."""
    dest = Path(dest)
    dest.parent.mkdir(parents=True, exist_ok=True)
    src = Path(src)
    arch = arches(src)
    if target not in arch:
        return False
    if dest.exists() and os.path.realpath(src) != os.path.realpath(dest):
        dest_arch = arches(dest) if dest.is_file() else []
        if dest_arch == [target] and arch == [target]:
            return True
        dest.chmod(dest.stat().st_mode | 0o200)
        dest.unlink()
    if len(arch) > 1:
        tmp = dest.with_name(dest.name + '.thin')
        run(['lipo', str(src), '-thin', target, '-output', str(tmp)])
        tmp.replace(dest)
        dest.chmod((src.stat().st_mode & 0o777) | 0o200)
    elif os.path.realpath(src) != os.path.realpath(dest):
        shutil.copy2(src, dest)
    dest.chmod(dest.stat().st_mode | 0o200)
    return True


def iter_macho(root):
    for path in root.rglob('*'):
        if is_macho(path):
            yield path


def parse_steam_inf(path):
    values = {}
    for line in path.read_text().splitlines():
        if '=' in line:
            key, value = line.split('=', 1)
            values[key.strip()] = value.strip()
    return values


def make_icns(bmp, dest):
    with tempfile.TemporaryDirectory() as tmp:
        iconset = Path(tmp) / 'AppIcon.iconset'
        iconset.mkdir()
        png = Path(tmp) / 'icon.png'
        run(['sips', '-s', 'format', 'png', str(bmp), '--out', str(png)],
            stdout=subprocess.DEVNULL)
        for size in (16, 32, 128, 256, 512, 1024):
            out = iconset / f'icon_{size}x{size}.png'
            run(['sips', '-z', str(size), str(size), str(png), '--out', str(out)],
                stdout=subprocess.DEVNULL)
            if size <= 512:
                retina = iconset / f'icon_{size}x{size}@2x.png'
                run(['sips', '-z', str(size * 2), str(size * 2), str(png), '--out', str(retina)],
                    stdout=subprocess.DEVNULL)
        run(['iconutil', '-c', 'icns', str(iconset), '-o', str(dest)])


def extract_game_icon(content_bms, dest_bmp):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'playtest'))
    from content import Content
    dest_bmp.write_bytes(Content(content_bms).read('resource/game-icon.bmp'))


def write_info_plist(path, steam, icon_name):
    version = steam.get('PatchVersion', '100002')
    short = version
    if version.isdigit() and len(version) >= 2:
        short = f'{int(version[:-5] or "0")}.{int(version[-5:-3] or "0")}.{int(version[-3:])}'
    plist = {
        'CFBundleDevelopmentRegion': 'en',
        'CFBundleDisplayName': 'Black Mesa',
        'CFBundleExecutable': 'Black Mesa',
        'CFBundleIconFile': icon_name,
        'CFBundleIdentifier': BUNDLE_ID,
        'CFBundleInfoDictionaryVersion': '6.0',
        'CFBundleName': 'Black Mesa',
        'CFBundlePackageType': 'APPL',
        'CFBundleShortVersionString': short,
        'CFBundleVersion': version,
        'LSMinimumSystemVersion': MIN_OS,
        'NSHighResolutionCapable': True,
        'NSSupportsAutomaticGraphicsSwitching': True,
        'NSPrincipalClass': 'NSApplication',
        'CFBundleSupportedPlatforms': ['MacOSX'],
    }
    path.write_bytes(plistlib.dumps(plist))


def first_party(game):
    files = [game / 'bms_osx', game / 'srcds_osx']
    files.extend(sorted(p for p in (game / 'bin').glob('*.dylib') if p.is_file()))
    files.extend(sorted(p for p in (game / 'bms/bin').glob('*.dylib') if p.is_file()))
    return [p for p in files if p.is_file() and not p.is_symlink()]


def copy_framework(src_fw, dest, arch='arm64'):
    if dest.exists():
        shutil.rmtree(dest)
    shutil.copytree(src_fw, dest, symlinks=True, ignore=shutil.ignore_patterns(
        'Headers', '*.prl', '*_debug*', 'Qt*.prl'))
    binary_rel = Path('Versions/5') / src_fw.stem
    src_bin = src_fw / binary_rel
    dest_bin = dest / binary_rel
    if dest_bin.is_symlink():
        dest_bin = dest_bin.resolve()
    if src_bin.is_file():
        copy_macho(src_bin, dest_bin, arch)


def copy_qml_tree(src_qml, dest, arch='arm64'):
    dest.mkdir(parents=True, exist_ok=True)
    for name in QML_MODULES:
        src = src_qml / name
        if not src.exists():
            continue
        target = dest / name
        if target.exists():
            shutil.rmtree(target)
        shutil.copytree(src, target, symlinks=True, ignore=shutil.ignore_patterns(
            'designer', '*.qmlc', '*.jsc'))
        for binary in target.rglob('*'):
            if is_macho(binary):
                copy_macho(binary, binary, arch)


def copy_plugins(src_plugins, dest, groups, arch='arm64'):
    for group in groups:
        src = src_plugins / group
        if not src.is_dir():
            continue
        for plugin in src.glob('*.dylib'):
            if plugin.name.endswith('_debug.dylib'):
                continue
            copy_macho(plugin, dest / group / plugin.name, arch)


def framework_rpath(path):
    parts = Path(path).parts
    for i, part in enumerate(parts):
        if part.endswith('.framework'):
            return '@rpath/' + '/'.join(parts[i:])
    return None


GAME_RPATHS = (
    '@executable_path/bin',
    '@executable_path/bin/thirdparty/qt5/lib',
    '@loader_path',
    '@loader_path/thirdparty/qt5/lib',
)
APP_RPATHS = (
    '@executable_path/../Frameworks',
    '@executable_path/bin',
    '@loader_path',
)


def rewrite_binary(path, bundled, rpaths=APP_RPATHS):
    try:
        deps = otool_deps(path)
    except subprocess.CalledProcessError:
        return
    is_lib = path.suffix == '.dylib' or any(part.endswith('.framework') for part in path.parts)
    cmd = ['install_name_tool']
    if is_lib:
        ident = framework_rpath(path) or ('@rpath/' + path.name)
        if not deps or deps[0] != ident:
            cmd.extend(['-id', ident])
        start = 1 if deps else 0
    else:
        start = 0
    for dep in deps[start:]:
        if is_system_lib(dep):
            continue
        new = bundled.get(dep) or bundled.get(os.path.basename(dep))
        if not new:
            new = framework_rpath(dep) or ('@rpath/' + os.path.basename(dep))
        if dep != new:
            cmd.extend(['-change', dep, new])
    cmd.append(str(path))
    if len(cmd) > 2:
        subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    for value in rpaths:
        subprocess.run(['install_name_tool', '-add_rpath', value, str(path)],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def bundled_map(root):
    bundled = {}
    for path in iter_macho(root):
        bundled[path.name] = '@rpath/' + path.name
        fw = framework_rpath(path)
        if fw:
            bundled[path.name] = fw
            bundled[fw[len('@rpath/'):]] = fw
    return bundled


ENTITLEMENTS = Path(__file__).with_name('entitlements.plist')


def adhoc_sign(path):
    cmd = ['codesign', '--force', '--sign', '-', str(path)]
    if ENTITLEMENTS.is_file() and path.suffix != '.dylib' and '.framework/' not in str(path):
        cmd = ['codesign', '--force', '--sign', '-',
               '--options', 'runtime', '--entitlements', str(ENTITLEMENTS), str(path)]
    proc = subprocess.run(cmd, capture_output=True, text=True)
    if proc.returncode != 0:
        raise subprocess.CalledProcessError(proc.returncode, cmd, proc.stdout, proc.stderr)


def adhoc_sign_tree(root, skip=()):
    nested = sorted(iter_macho(root), key=lambda p: len(p.parts), reverse=True)
    for path in nested:
        if path in skip:
            continue
        print('codesign', path.relative_to(root), flush=True)
        adhoc_sign(path)


def write_qt_conf(path, prefix):
    path.write_text(
        '[Paths]\n'
        f'Prefix = {prefix}\n'
        'Plugins = plugins\n'
        'Imports = qml\n'
        'Qml2Imports = qml\n'
    )


def vendor_qt(dest_qt, qt_src, arch='arm64'):
    if dest_qt.exists():
        shutil.rmtree(dest_qt)
    copy_plugins(qt_src / 'plugins', dest_qt / 'plugins',
                 ('platforms', 'imageformats', 'iconengines', 'styles', 'bearer'), arch)
    copy_qml_tree(qt_src / 'qml', dest_qt / 'qml', arch)
    lib = dest_qt / 'lib'
    lib.mkdir(parents=True, exist_ok=True)
    for fw in sorted((qt_src / 'lib').glob('Qt*.framework')):
        if fw.stem in QT_KEEP:
            print('framework', fw.name, flush=True)
            copy_framework(fw, lib / fw.name, arch)


def place_external(external, dest_fw, dest_libs, already, arch='arm64'):
    copied_fw = {name for name in already if name.endswith('.framework')}
    names = set(already)
    for name, path in sorted(external.items()):
        if name.endswith('.framework'):
            stem = Path(name).stem
            if name.startswith('Qt') and stem not in QT_KEEP:
                continue
            if name in copied_fw:
                continue
            print('framework', name, flush=True)
            copy_framework(path, dest_fw / name, arch)
            copied_fw.add(name)
            continue
        if any(part.endswith('.framework') for part in path.parts):
            continue
        if 'plugins' in path.parts or 'qml' in path.parts:
            continue
        if name in names:
            continue
        if name.startswith('Qt') and name not in QT_KEEP:
            continue
        print('lib', name, flush=True)
        copy_macho(path, dest_libs / name, arch)
        names.add(name)


def vendor_into_game(game, qt_src, arch='arm64', deps=None):
    """Copy Qt and non-system dylibs into a Valve-style game root, then rewrite and sign.

    deps is a prefix of per-library installs (<deps>/<name>/lib), such as the Intel dependency build
    (build_intel_deps.sh); its libraries are found before Homebrew's."""
    if qt_src is not None:
        vendor_qt(game / 'bin/thirdparty/qt5', qt_src, arch)
    external = collect_external(list(iter_macho(game)), deps)
    already = {p.name for p in iter_macho(game)}
    already.update(p.name for p in (game / 'bin/thirdparty/qt5/lib').glob('*.framework'))
    place_external(external, game / 'bin/thirdparty/qt5/lib', game / 'bin', already, arch)
    # Homebrew dylibs often depend on siblings via @rpath; collect_external
    # resolves those names through the Cellar.
    more = collect_external(list(iter_macho(game)), deps)
    already = {p.name for p in iter_macho(game)}
    already.update(p.name for p in (game / 'bin/thirdparty/qt5/lib').glob('*.framework'))
    place_external(more, game / 'bin/thirdparty/qt5/lib', game / 'bin', already, arch)
    # sdl2-compat dlopens @loader_path/libSDL3.dylib; other stubs use the same pattern.
    brew = brew_dylib_index(deps)
    dest_libs = game / 'bin'
    for path in list(iter_macho(dest_libs)):
        try:
            text = subprocess.check_output(['strings', str(path)], text=True, errors='replace')
        except subprocess.CalledProcessError:
            continue
        for line in text.splitlines():
            if not (line.startswith('@loader_path/') and line.endswith('.dylib')):
                continue
            name = Path(line).name
            if (dest_libs / name).exists():
                continue
            src = brew.get(name)
            if not src:
                continue
            print('lib', name, flush=True)
            copy_macho(src, dest_libs / name, arch)
    bundled = bundled_map(game)
    for path in iter_macho(game):
        print('rewrite', path.name, flush=True)
        rewrite_binary(path, bundled, GAME_RPATHS)
    missing = unresolved_dylibs(game)
    if missing:
        raise ValueError('Dependencies missing from the stage:\n' + '\n'.join(missing))
    if qt_src is not None:
        write_qt_conf(game / 'qt.conf', 'bin/thirdparty/qt5')
        fonts = Path(__file__).with_name('fonts.conf')
        if fonts.is_file():
            shutil.copy2(fonts, game / 'fonts.conf')
    adhoc_sign_tree(game)


def unresolved_dylibs(game):
    """@rpath and @loader_path dylibs that a staged binary needs and no staged file provides."""
    staged = {p.name for p in game.rglob('*.dylib')}
    missing = set()
    for path in iter_macho(game):
        for dep in otool_deps(path):
            if dep.startswith('@') and '.framework/' not in dep and Path(dep).name not in staged:
                missing.add(f'{path.relative_to(game)}: {dep}')
    return sorted(missing)


def brew_dylib_index(deps=None):
    index = {}
    roots = [Path('/opt/homebrew/lib'), Path('/usr/local/lib')]
    for opt in ('/opt/homebrew/opt', '/usr/local/opt', *([deps] if deps else [])):
        base = Path(opt)
        if base.is_dir():
            roots.extend(base.glob('*/lib'))
    for root in roots:
        if not root.is_dir():
            continue
        for lib in root.glob('*.dylib'):
            if lib.is_file() and not lib.is_symlink():
                index[lib.name] = lib
            elif lib.is_symlink():
                try:
                    index[lib.name] = lib.resolve()
                except OSError:
                    pass
    return index


def collect_external(paths, deps=None):
    found = {}
    stack = list(paths)
    seen = set()
    brew = brew_dylib_index(deps)
    while stack:
        path = Path(stack.pop())
        if path in seen or not path.is_file():
            continue
        seen.add(path)
        try:
            deps = otool_deps(path)
        except subprocess.CalledProcessError:
            continue
        for dep in deps[1:]:
            # Homebrew libraries name some siblings as @rpath/<name> (libbrotlidec to
            # libbrotlicommon, libwebp to libsharpyuv). Resolve those through the Cellar too.
            if dep.startswith('/usr/lib/') or dep.startswith('/System/'):
                continue
            candidate = Path(dep)
            if dep.startswith('@'):
                if '.framework/' in dep:
                    continue
                dep_path = brew.get(candidate.name)
            else:
                dep_path = candidate if candidate.is_file() else brew.get(candidate.name)
            if not dep_path or not Path(dep_path).is_file():
                continue
            dep_path = Path(dep_path)
            # Keyed by the name the dependent asks for, which is usually a Cellar symlink.
            found[candidate.name] = dep_path
            stack.append(dep_path)
            if '.framework/' in str(dep_path):
                fw = Path(str(dep_path).split('.framework/')[0] + '.framework')
                found[fw.name] = fw
    return found


def compile_wrapper(dest):
    source = Path(__file__).with_name('bundle_wrapper.c')
    run(['clang', '-arch', 'arm64', '-mmacosx-version-min=' + MIN_OS, '-Os',
         '-Wl,-headerpad_max_install_names', '-o', str(dest), str(source)])


def bundle(args):
    arm_game = args.arm_game.resolve(strict=True)
    out = args.out.resolve()
    if not out.is_relative_to(WORK_ROOT.resolve()):
        raise ValueError(f'Bundle only under {WORK_ROOT}')
    app = out / 'Black Mesa.app'
    if app.exists():
        raise ValueError(f'{app} already exists')
    qt_arm = args.qt_arm.resolve(strict=True)
    steam = parse_steam_inf((args.content / 'bms/steam.inf').resolve(strict=True)
                            if (args.content / 'bms/steam.inf').is_file()
                            else (arm_game / 'bms/steam.inf'))

    with tempfile.TemporaryDirectory(prefix='.bundle-', dir=out.parent if out.parent.exists() else None) as tmp:
        root = Path(tmp) / 'Black Mesa.app'
        contents = root / 'Contents'
        macos = contents / 'MacOS'
        frameworks = contents / 'Frameworks'
        plugins = contents / 'PlugIns'
        resources = contents / 'Resources'
        for directory in (macos / 'bin', macos / 'bms/bin', frameworks, plugins, resources / 'qml'):
            directory.mkdir(parents=True)

        for source in first_party(arm_game):
            rel = source.relative_to(arm_game)
            print('binary', rel, flush=True)
            copy_macho(source, macos / rel)

        plugin_groups = ('platforms', 'imageformats', 'iconengines', 'styles', 'bearer')
        copy_plugins(qt_arm / 'plugins', plugins, plugin_groups)
        copy_qml_tree(qt_arm / 'qml', resources / 'qml')

        qt_frameworks = [fw for fw in sorted((qt_arm / 'lib').glob('Qt*.framework'))
                         if fw.stem in QT_KEEP]

        seeds = list(iter_macho(macos)) + list(iter_macho(plugins)) + list(iter_macho(resources / 'qml'))
        for fw in qt_frameworks:
            binary = fw / 'Versions/5' / fw.stem
            if binary.is_file():
                seeds.append(binary)
        external = collect_external(seeds)

        copied_fw = set()
        macos_names = {p.name for p in iter_macho(macos)}
        for name, path in sorted(external.items()):
            if name.endswith('.framework'):
                stem = Path(name).stem
                if name.startswith('Qt') and stem not in QT_KEEP:
                    continue
                if name in copied_fw:
                    continue
                print('framework', name, flush=True)
                copy_framework(path, frameworks / name)
                copied_fw.add(name)
                continue
            if any(part.endswith('.framework') for part in path.parts):
                continue
            if 'plugins' in path.parts or 'qml' in path.parts:
                continue
            if name in macos_names:
                continue
            if name.startswith('Qt') and name not in QT_KEEP:
                continue
            print('lib', name, flush=True)
            copy_macho(path, frameworks / name)

        for fw in qt_frameworks:
            if fw.name not in copied_fw:
                print('framework', fw.name, flush=True)
                copy_framework(fw, frameworks / fw.name)
                copied_fw.add(fw.name)

        for extra in list(frameworks.iterdir()):
            if extra.is_file() and extra.suffix != '.dylib':
                extra.unlink()

        bundled = bundled_map(root)
        for path in iter_macho(root):
            print('rewrite', path.name, flush=True)
            rewrite_binary(path, bundled, APP_RPATHS)

        (macos / 'qt.conf').write_text(
            '[Paths]\nPrefix = ..\nFrameworks = Frameworks\n'
            'Plugins = PlugIns\nImports = Resources/qml\nQml2Imports = Resources/qml\n')
        shutil.copy2(Path(__file__).with_name('fonts.conf'), resources / 'fonts.conf')
        bmp = Path(tmp) / 'game-icon.bmp'
        extract_game_icon(args.content.resolve(strict=True) / 'bms', bmp)
        make_icns(bmp, resources / 'BlackMesa.icns')
        write_info_plist(contents / 'Info.plist', steam, 'BlackMesa')
        (contents / 'PkgInfo').write_text('APPL????')
        compile_wrapper(macos / 'Black Mesa')
        (resources / 'INSTALL.txt').write_text(
            'Optional packaging. The supported layout is bms_osx plus the retail bms.sh\n'
            'in the Steam Black Mesa folder. If you use this .app, put it next to\n'
            'bms/gameinfo.txt, or pass -contentdir / set BMS_CONTENT.\n')

        out.mkdir(parents=True, exist_ok=True)
        run(['xattr', '-cr', str(root)])
        adhoc_sign_tree(root, skip={macos / 'Black Mesa'})
        print('codesign bundle', flush=True)
        run(['codesign', '--force', '--sign', '-', str(root)])
        root.rename(app)
    print(app)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--arm-game', type=Path, required=True)
    parser.add_argument('--qt-arm', type=Path, default=Path('/opt/homebrew/opt/qt@5'))
    parser.add_argument('--content', type=Path,
                        default=Path('/Volumes/Expansion/mac-ports/blackmesa-depot/depots/362891/26768221'))
    parser.add_argument('--out', type=Path, required=True,
                        help='directory that will contain Black Mesa.app')
    args = parser.parse_args()
    try:
        bundle(args)
    except subprocess.CalledProcessError as error:
        detail = error.stderr or error.stdout or ''
        parser.exit(1, f'{error}\n{detail}')
    except (OSError, ValueError) as error:
        parser.exit(1, f'{error}\n')


if __name__ == '__main__':
    main()
