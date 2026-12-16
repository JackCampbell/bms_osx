#!/usr/bin/env python3
"""Import the release VPC graph produced by gen_makefiles.sh (hl2mp, then bms)."""
import argparse
import json
from pathlib import Path
import re
import shlex
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'linux'))
from plan import read_modules, release_text, Tree, var


SYSTEM_LIBS = {
    'libcrypto.a': 'OPENSSL', 'libssl.a': 'OPENSSL', 'libcryptopp.a': 'CRYPTOPP',
    'libcurl.a': 'CURL', 'libcurlssl.a': 'CURL', '-lcurl-gnutls': 'CURL',
    'libedit.a': 'EDIT', 'libpng.a': 'PNG', 'libprotobuf.a': 'PROTOBUF',
    'libz.a': 'ZLIB', '-lSDL2': 'SDL', '-lsteam_api': 'STEAM',
    '-lfreetype': 'FREETYPE', '-lopenvr_api': 'OPENVR',
}
# The client objects reference no protobuf symbols. OpenVR has no arm64 build;
# sourcevr/openvr_darwin.cpp loads it at run time instead.
DARWIN_UNUSED = {'PROTOBUF', 'OPENVR'}
DROP_LIBS = {'-lrt', '-lopenal', '-lfontconfig', '-ltcmalloc_minimal', 'libtelemetryx86.link.a'}
LINUX_DEFINES = {'LINUX', '_LINUX', '_DLL_EXT', '_EXTERNAL_DLL_EXT', 'PROJECTDIR', 'EXENAME'}
FRAMEWORKS = {
    'appframework': ['AppKit', 'IOKit', 'CoreVideo'],
    'engine': ['Carbon', 'AppKit', 'OpenAL', 'CoreAudio', 'AudioToolbox', 'AudioUnit',
               'SystemConfiguration', 'CoreFoundation'],
    'launcher': ['AppKit', 'CoreGraphics', 'Carbon', 'OpenGL'],
    'libtogl': ['AppKit', 'Carbon', 'OpenGL'],
    'shaderapidx9': ['OpenGL'],
    'libtier0': ['CoreServices'],
    'libvstdlib': ['CoreServices'],
    'vgui2': ['AppKit', 'CoreText'],
    'vguimatsurface': ['AppKit', 'CoreText'],
    'BlackMesaUI': ['OpenGL', 'AppKit'],
    'video_services': ['CoreGraphics', 'Carbon'],
}
DARWIN_SOURCES = {
    'sourcevr': ['openvr_darwin.cpp'],
    'appframework': ['glmrendererinfo_osx.mm', 'displaysync_osx.cpp', 'cocoamgr.mm', 'sdlwindow_osx.mm'],
    'engine': ['audio/private/snd_dev_openal.cpp', 'audio/private/snd_dev_mac_audioqueue.cpp', 'mac_game_ui.mm'],
    'libtogl': ['linuxwin/glmgrcocoa.mm'],
}
# Mac-only sources for both the client and the dedicated-server (srv) build of a project.
DARWIN_SOURCES_ALL_CONFIGS = {
    'vpklib': ['vpkprefetch_osx.cpp'],  # lane bms-r13-loadtime: level-load I/O trace and VPK prefetch
}


def graph(source):
    modules = read_modules(source / 'devtools/bytematch/bms/linux/modules.tsv')
    paths = {(m['projdir'], m['makefile']): m for m in modules}
    tree = Tree(source)
    plan, _ = tree.plan(modules)
    # Native media has to be built even though Linux ships video_services as a prebuilt.
    plan += [dict(projdir='video', makefile='video_services_linux32.mak',
                 output='../../game/bin/video_services.so', conftype='dll', config='client',
                 extraflags='')]
    outputs = {}
    for row in plan:
        key = (row['projdir'], row['makefile'])
        basename = Path(row['output']).name
        if row['conftype'] == 'lib':
            name = Path(basename).stem
            target = 'lib/' + name.removeprefix('lib')
        else:
            name = paths.get(key, {'id': 'video_services'})['id']
            target = 'game/' + ('bms/bin/' if '/bms/bin/' in row['output'] else 'bin/') + name
            if row['conftype'] == 'exe':
                target = 'game/' + {'bms_linux': 'bms_osx', 'srcds_linux': 'srcds_osx'}[name]
        outputs[key] = (name, target)
    archives = {Path(row['output']).name: outputs[row['projdir'], row['makefile']][0]
                for row in plan if row['conftype'] == 'lib'}
    dylibs = {'-l' + name[3:]: name for name in ('libtier0', 'libtier0_srv', 'libvstdlib',
                                                'libvstdlib_srv', 'libtogl')}
    internal_libs = archives | dylibs
    result = {}
    for row in plan:
        directory, makefile = row['projdir'], row['makefile']
        name, target = outputs[directory, makefile]
        raw = release_text((source / directory / makefile).read_text(errors='replace'))
        project = tree.projs[directory, makefile]
        role = name.removesuffix('_srv')
        defines = [arg[2:] for arg in shlex.split(var(raw, 'DEFINES'))
                   if arg.startswith('-D') and arg[2:].split('=')[0] not in LINUX_DEFINES]
        includes = re.search(r'^INCLUDEDIRS\s*\+=\s*(.*)$', raw, re.M)
        includes = shlex.split(includes[1]) if includes else []
        links = []
        packages = []
        for item in project['libfiles'] + shlex.split(var(raw, 'SystemLibraries')):
            dep = Path(item).name if item.endswith('.a') else item
            if item.startswith('-L') or dep in DROP_LIBS:
                continue
            if dep in internal_libs:
                links.append(internal_libs[dep])
            elif SYSTEM_LIBS.get(dep) in DARWIN_UNUSED:
                continue
            elif dep in SYSTEM_LIBS:
                packages.append(SYSTEM_LIBS[dep])
            else:
                raise ValueError(f'{makefile}: unmapped link input {item}')
        if name == 'BlackMesaUI':
            # The Cocoa replacement for the GLX context bridge, and the Video options' Display row (SDL).
            project['sources'] = [*project['sources'], 'cocoa_gl_context.mm',
                                  'BlackMesaUIMacDisplays.cpp', 'moc_BlackMesaUIMacDisplays.cpp']
            packages += ['QT5', 'SDL']
            defines += ['NDEBUG', '_REENTRANT', 'QT_NO_DEBUG',
                        *('QT_' + lib + '_LIB' for lib in ('QUICK', 'SVG', 'QML', 'NETWORK', 'GUI', 'CORE'))]
            includes += ['.']
        if name == 'vaudio_vorbis':
            packages += ['VORBIS', 'OGG']
            defines += ['NDEBUG']
            includes += ['../public']
        if name == 'shaderapidx9':
            packages += ['SDL']
        if role in ('vgui_surfacelib', 'vgui2', 'vguimatsurface'):
            packages += ['FREETYPE', 'FONTCONFIG']
        if role in ('engine', 'filesystem_stdio', 'video_services'):
            packages += ['ICONV']
        if name == 'launcher':
            packages += ['SDL_MIXER']
        if row['conftype'] != 'lib' and ('appframework' in links or 'appframework_srv' in links):
            frameworks = list(dict.fromkeys(FRAMEWORKS.get(role, []) + FRAMEWORKS['appframework']))
        else:
            frameworks = FRAMEWORKS.get(role, [])
        flags = ['-fvisibility=hidden'] if var(raw, 'SymbolVisibility') == 'hidden' or name == 'vaudio_vorbis' else []
        flags += shlex.split(row['extraflags'])
        result[name] = dict(dir=directory, makefile=makefile, target=target,
                            kind={'exe': 'program', 'dll': 'shlib', 'lib': 'stlib'}[row['conftype']],
                            dedicated=row['config'] == 'srv', defines=list(dict.fromkeys(defines)),
                            includes=includes, links=links, packages=list(dict.fromkeys(packages)),
                            frameworks=frameworks, flags=flags, sources=list(dict.fromkeys(project['sources'])))
        if role == 'ivp_physics':
            result[name]['cxxflags'] = ['-include', 'alloca.h']
        if role in DARWIN_SOURCES and row['config'] != 'srv':
            result[name]['darwin_additions'] = DARWIN_SOURCES[role]
        if role in DARWIN_SOURCES_ALL_CONFIGS:
            result[name]['darwin_additions'] = DARWIN_SOURCES_ALL_CONFIGS[role]
    result['video_quicktime'] = dict(
        dir='video', target='game/bin/video_quicktime', kind='shlib', dedicated=False,
        defines=['NDEBUG', 'DLLNAME=video_quicktime'],
        includes=['.', '../public', '../public/tier0', '../public/tier1', '../common'],
        links=['tier1', 'tier2', 'interfaces', 'libtier0', 'libvstdlib'], packages=[],
        frameworks=['AVFoundation', 'CoreMedia', 'CoreVideo', 'AudioToolbox', 'Foundation'],
        flags=['-fvisibility=hidden'],
        sources=['video_quicktime/avfoundation_video.mm', '../public/tier0/memoverride.cpp'],
        pending_source='video_quicktime/avfoundation_video.mm')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path, help='tree containing generated int12 makefiles')
    args = parser.parse_args()
    # Keep each source in its Linux order and keep each project's other fields together.
    print('{')
    projects = graph(args.source)
    for index, (name, project) in enumerate(projects.items(), 1):
        sources = project.pop('sources')
        print(f'  {json.dumps(name)}: {{')
        for key, value in project.items():
            print(f'    {json.dumps(key)}: {json.dumps(value)},')
        print('    "sources": [')
        print(',\n'.join('      ' + json.dumps(source) for source in sources))
        print('    ]\n  }' + (',' if index < len(projects) else ''))
    print('}')


if __name__ == '__main__':
    main()
