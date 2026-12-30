#!/usr/bin/env python3
"""Generate docs/interfaces from the headers and the EXPOSE_* registrations.

    python3 devtools/interface_docs/generate.py          write the pages
    python3 devtools/interface_docs/generate.py --check  fail if they are out of date

Function positions are for the original 32-bit Linux and Windows builds. The first run downloads Valve's Source SDK 2013
(about 130 MB) to build/ to compare with.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
OUT = 'docs/interfaces'
PROJECTS = 'devtools/bytematch/bms/macos/build/projects.json'
# Source SDK 2013 Singleplayer, which most Black Mesa modders come from; the pages say what differs from it.
SDK_URL = 'https://github.com/ValveSoftware/source-sdk-2013.git'
SDK_COMMIT = '77567eb4bce8d7b6b7f73e929fcde3a331c0216e'
SDK = ROOT / 'build/source-sdk-2013.git'
# Valve's 2018 engine with multiplayer SDK 2013 game code, before any Black Mesa work. It covers the engine interfaces
# that the SDK leaves out, and tells Black Mesa's changes from the ones Valve made after the singleplayer SDK.
BASE = '2669e10447376e1d486eb88deeb4fd0a82c259c1'
PLATFORMS = ('linux', 'windows')
DEFINES = {
    'linux': 'POSIX _POSIX PLATFORM_POSIX LINUX _LINUX GNUC __GNUC__=4 COMPILER_GCC USE_SDL '
             'DX_TO_GL_ABSTRACTION VPROF_ENABLED __cplusplus=201103 NDEBUG',
    'windows': 'WIN32 _WIN32 _WINDOWS PLATFORM_WINDOWS PLATFORM_WINDOWS_PC PLATFORM_WINDOWS_PC32 IS_WINDOWS_PC=1 '
               'COMPILER_MSVC COMPILER_MSVC32 _MSC_VER=1800 _M_IX86=600 VPROF_ENABLED __cplusplus=199711 NDEBUG',
}
# Per-DLL defines come from PROJECTS, which lists the Linux build's; these are not set on Windows.
LINUX_ONLY = {'GNUC', 'POSIX', '_POSIX', 'COMPILER_GCC', 'DX_TO_GL_ABSTRACTION', 'GL_GLEXT_PROTOTYPES', 'USE_SDL',
              'USE_WEBM_FOR_REPLAY'}
WINDOWS_ONLY = {'engine': ['BMS_WIN32'], 'client': ['BMS_WIN32'], 'server': ['BMS_WIN32_SERVER']}
MAC_ONLY = {'video_quicktime'}
# PROJECTS lists the Linux sources; Windows builds these instead.
WINDOWS_SOURCES = {'inputsystem/inputsystem_linux32.cpp': 'inputsystem/inputsystem_win32.cpp',
                   'vgui2/src/system_posix.cpp': 'vgui2/src/System.cpp'}
# Returned by a listed function, but nothing in the shipped game implements them.
UNUSED = {'IClientReplay', 'IHTML', 'IReplayCamera', 'IReplayMovieRenderer', 'IReplayPerformancePlaybackHandler',
          'IServerGCLobby', 'IToolSystem'}
PROXY_SUFFIX = '_IMaterialProxy003'


# ---- reading the tree -------------------------------------------------------------------------

class Tree:
    """The working tree, or the files below prefix in one commit of a repository."""

    def __init__(self, ref=None, repo=ROOT, prefix=''):
        self.ref, self.repo, self.prefix = ref, repo, prefix
        cmd = ['git', 'ls-tree', '-r', '--name-only', ref] if ref else ['git', 'ls-files', '-co', '--exclude-standard']
        out = subprocess.run(cmd, cwd=repo, capture_output=True, text=True, check=True).stdout
        self.paths = [p for p in (q[len(prefix):] for q in out.splitlines() if q.startswith(prefix))
                      if p.endswith(('.h', '.cpp', '.mm')) and not p.startswith(('external/', 'thirdparty/', 'devtools/'))]
        self.raw = {}
        self.cooked = {}
        self.dll_defines = {}
        if ref:
            self._load([p for p in self.paths if p.endswith('.h')])

    def _load(self, paths):
        ask = ''.join(f'{self.ref}:{self.prefix}{p}\n' for p in paths).encode()
        out = subprocess.run(['git', 'cat-file', '--batch'], cwd=self.repo, input=ask, capture_output=True, check=True).stdout
        at = 0
        for path in paths:
            end = out.index(b'\n', at)
            size = int(out[at:end].split()[2])
            self.raw[path] = out[end + 1:end + 1 + size].decode('utf-8', 'replace').replace('\r\n', '\n')
            at = end + size + 2

    def text(self, path):
        if path not in self.raw and self.ref:
            if path in self.paths:
                self._load([path])
            else:
                self.raw[path] = ''
        elif path not in self.raw:
            self.raw[path] = (ROOT / path).read_text('utf-8', 'replace').replace('\r\n', '\n')
        return self.raw[path]

    def active(self, path, platform, module=''):
        """(text with the other platforms' lines blanked, the same with comments and strings blanked)"""
        key = path, platform, module
        if key not in self.cooked:
            text = preprocess(self.text(path), DEFINES[platform] + ' ' + self.defines(platform, module))
            self.cooked[key] = text, blank(text)
        return self.cooked[key]


    def defines(self, platform, module):
        listed = self.dll_defines.get(module, [])
        if platform == 'windows':
            listed = [d for d in listed if d.split('=')[0] not in LINUX_ONLY] + WINDOWS_ONLY.get(module, [])
        return ' '.join(listed)


def sdk():
    """The singleplayer SDK, downloaded on first use."""
    if subprocess.run(['git', 'cat-file', '-e', SDK_COMMIT], cwd=SDK if SDK.is_dir() else ROOT, capture_output=True).returncode:
        print('downloading Source SDK 2013...', file=sys.stderr)
        try:
            subprocess.run(['git', 'init', '-q', '--bare', str(SDK)], check=True)
            subprocess.run(['git', 'fetch', '-q', '--depth', '1', SDK_URL, SDK_COMMIT], cwd=SDK, check=True)
        except subprocess.CalledProcessError:
            sys.exit('could not download Source SDK 2013')
    return Tree(SDK_COMMIT, SDK, 'src/')


def blank(text, strings=True):
    """Replace comments (and string contents) with spaces, keeping every offset."""
    pattern = r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\''

    def sub(m):
        s = m.group()
        if s[0] in '"\'':
            return s[0] + re.sub(r'[^\n]', ' ', s[1:-1]) + s[-1] if strings else s
        return re.sub(r'[^\n]', ' ', s)
    return re.sub(pattern, sub, text, flags=re.S)


def preprocess(text, defines):
    """Blank inactive #if branches and all directives. Unknown macros count as undefined."""
    macros = dict((d.split('=') + ['1'])[:2] for d in defines.split())
    methods = {}  # function-like macros that declare a virtual function
    clean = blank(text, strings=False).split('\n')
    lines = text.split('\n')
    stack = []  # [parent active, any branch taken, this branch active]
    i = 0
    while i < len(lines):
        first = i
        directive = clean[i]
        while directive.rstrip().endswith('\\') and i + 1 < len(lines):
            i += 1
            directive = directive.rstrip()[:-1] + ' ' + clean[i]
        i += 1
        m = re.match(r'\s*#\s*(\w+)\s*(.*)', directive)
        live = stack[-1][2] if stack else True
        if not m:
            if not live:
                lines[first:i] = [''] * (i - first)
            continue
        word, rest = m.group(1), m.group(2).strip()
        if word in ('if', 'ifdef', 'ifndef'):
            if word == 'if':
                value = evaluate(rest, macros)
            else:
                value = (rest.split()[0] in macros) == (word == 'ifdef')
            stack.append([live, value, live and value])
        elif word == 'elif' and stack:
            top = stack[-1]
            value = not top[1] and evaluate(rest, macros)
            top[1], top[2] = top[1] or value, top[0] and value
        elif word == 'else' and stack:
            top = stack[-1]
            top[2], top[1] = top[0] and not top[1], True
        elif word == 'endif' and stack:
            stack.pop()
        elif live and word == 'define':
            d = re.match(r'(\w+)(\()?\s*(.*)', rest)
            if d and not d.group(2):
                macros[d.group(1)] = d.group(3)
            elif d and re.search(r'\bvirtual\b', rest):
                names, _, body = d.group(3).partition(')')
                methods[d.group(1)] = [n.strip() for n in names.split(',')], ' '.join(body.split())
        elif live and word == 'undef':
            macros.pop(rest, None)
        lines[first:i] = [''] * (i - first)
    for macro, (names, body) in methods.items():
        for n, line in enumerate(lines):
            call = re.match(r'(\s*)%s\s*\(' % macro, line)
            if call:
                _, values, rest = split_parameters(line)
                filled = re.sub(r'\w+', lambda w: dict(zip(names, values)).get(w.group(), w.group()), body)
                lines[n] = call.group(1) + filled + rest.lstrip(';')
    return '\n'.join(lines)


def evaluate(expr, macros):
    expr = re.sub(r'defined\s*(?:\(\s*(\w+)\s*\)|(\w+))',
                  lambda m: str(int((m.group(1) or m.group(2)) in macros)), expr)
    for _ in range(5):
        expr = re.sub(r'\b[A-Za-z_]\w*\b(\s*\([^()]*\))?',
                      lambda m: '0' if m.group(1) else f'({macros.get(m.group(), "0").strip() or "0"})', expr)
    expr = re.sub(r'\b(0x[0-9a-fA-F]+|\d+)[uUlL]*\b', r'\1', expr)
    expr = expr.replace('&&', ' and ').replace('||', ' or ')
    expr = re.sub(r'!(?!=)', ' not ', expr)
    if not re.fullmatch(r'(?:0x[0-9a-fA-F]+|[\d\s()<>=!+*/%&|^~-]|and|or|not)+', expr):
        return False
    try:
        return bool(eval(expr, {'__builtins__': {}}))
    except (SyntaxError, TypeError, ZeroDivisionError):
        return False


# ---- classes ----------------------------------------------------------------------------------

CLASS = re.compile(r'\b(?:abstract_class|class|struct)\s+(?:(?:[A-Z][A-Z0-9_]*_(?:CLASS|INTERFACE|EXPORT|ALIGN\w*)'
                   r'|__declspec\s*\([^)]*\)|NO_VTABLE)\s+)*(\w+)\s*(?:final\s*)?(?::(?!:)\s*([^{};()]*))?\{')


class Function:
    def __init__(self, text, comment, line):
        self.comment, self.line = comment, line
        text = re.sub(r'^(?:\s*(?:public|private|protected)\s*:(?!:))+', '', text).strip()
        text = re.sub(r'\s+', ' ', re.sub(r'\bvirtual\b', ' ', text)).strip()
        self.declaration = re.sub(r'\s*=\s*0$', '', re.sub(r'\s*\b(?:OVERRIDE|override)\b', '', text)).strip()
        head, params, self.tail = split_parameters(self.declaration)
        self.name = re.search(r'(operator\s*\S+|~?\s*\w+)\s*$', head).group(1).replace(' ', '')
        self.params = params
        self.key = self.name, tuple(parameter_type(p) for p in params), 'const' in self.tail.split()

    @property
    def is_destructor(self):
        return self.name.startswith('~')


def split_parameters(text):
    """'int Foo( char a, int b ) const' -> ('int Foo', ['char a', 'int b'], 'const')"""
    start = text.index('(', text.index('operator()') + 10) if 'operator()' in text else text.index('(')
    depth, parts, last = 0, [], start + 1
    for i in range(start, len(text)):
        c = text[i]
        if c in '([{<':
            depth += 1
        elif c in ')]}>':
            depth -= 1
        if (c == ',' and depth == 1) or depth == 0:
            parts.append(text[last:i].strip())
            last = i + 1
            if depth == 0:
                break
    return text[:start].strip(), [p for p in parts if p and p != 'void'], text[last:].strip()


def parameter_type(text):
    text = re.sub(r'\s*=.*', '', text)
    text = re.sub(r'\b(IN|OUT|INOUT)_\w*CAP\([^)]*\)', '', text)
    text = re.sub(r'\b(class|struct|enum|IN|OUT|INOUT)\b', '', text)
    text = re.sub(r'\bintp\b', 'int', text)  # the same type in a 32-bit build
    if not re.search(r'\(\s*\*', text):
        m = re.fullmatch(r'\s*(.*?[\w*&>\]])(\s*)\b(\w+)\s*((?:\[[^\]]*\])*)\s*', text)
        words = {'int', 'char', 'short', 'long', 'float', 'double', 'bool', 'unsigned', 'const', 'void', 'signed'}
        if m and m.group(3) not in words and m.group(1).strip() not in ('const', 'unsigned', 'signed'):
            text = m.group(1) + ('*' if m.group(4) else '')
    text = re.sub(r'\bconst\s+(\w+(?:\s*::\s*\w+)*)', r'\1 const', text)
    return re.sub(r'\s+', '', text)


class Interface:
    """One class as one platform sees it: its own virtual functions, in source order."""

    def __init__(self, name, path, line, bases, comment, functions, names):
        self.name, self.path, self.line, self.bases = name, path, line, bases
        self.comment, self.functions, self.names = comment, functions, names


def matching_brace(text, start):
    depth = 0
    for i in range(start, len(text)):
        if text[i] == '{':
            depth += 1
        elif text[i] == '}':
            depth -= 1
            if not depth:
                return i
    return len(text)


def parse_class(tree, path, platform, module, name, namespace=None):
    text, masked = tree.active(path, platform, module)
    for m in CLASS.finditer(masked):
        if m.group(1) != name:
            continue
        inside = enclosing_namespaces(masked, m.start())
        if namespace and namespace not in inside:
            continue
        if not namespace and any(re.search(r'V\d+$', n) for n in inside):
            continue  # an old version kept for compatibility
        if re.search(r'\b%s\s*$' % name, m.group(2) or ''):
            continue  # an alias such as "class ISurface : public vgui::ISurface"
        end = matching_brace(masked, m.end() - 1)
        bases = [re.sub(r'\b(public|private|protected|virtual)\b', '', b).strip()
                 for b in (m.group(2) or '').split(',') if b.strip()]
        functions, names = parse_body(text, masked, m.end(), end)
        return Interface(name, path, line_of(text, m.start()), bases, comment_before(text, m.start()), functions, names)


def enclosing_namespaces(masked, offset):
    return [m.group(1) for m in re.finditer(r'\bnamespace\s+(\w+)\s*\{', masked[:offset])
            if matching_brace(masked, m.end() - 1) > offset]


def line_of(text, offset):
    return text.count('\n', 0, offset) + 1


def parse_body(text, masked, start, end):
    functions, names = [], []
    i = begin = start
    while i < end:
        c = masked[i]
        if c == '(':
            depth = 1
            while depth and i + 1 < end:
                i += 1
                depth += {'(': 1, ')': -1}.get(masked[i], 0)
        elif c in ';{':
            stop = i
            statement = masked[begin:stop]
            if c == '{':
                i = matching_brace(masked, i)
                after = re.match(r'\s*;', masked[i + 1:end])
                if after:
                    i += after.end()
            first = begin + len(statement) - len(statement.lstrip())
            called = re.search(r'(~?\w+)\s*\(', statement)
            if called and not re.search(r'\bfriend\b|\btypedef\b', statement):
                if re.search(r'\bvirtual\b', statement) and not re.match(r'\s*(class|struct)\b', statement):
                    source = blank(text[first:stop], strings=False)
                    source = re.sub(r'\s*:\s*\w+\s*\(.*$', '', source, flags=re.S) if c == '{' else source
                    functions.append(Function(source, comment_for(text, masked, first, i, end), line_of(text, first)))
                    names.append(functions[-1].name)
                else:
                    names.append(called.group(1))
            begin = i + 1
        i += 1
    return functions, names


def tidy(comment):
    lines = []
    for line in comment.split('\n'):
        line = re.sub(r'^\s*(?://+|/\*+|\*+/?)|\*+/\s*$', '', line).strip()
        line = re.sub(r'^(?:Purpose|purpose)\s*:\s*', '', line)
        if re.fullmatch(r'[-=*/#\s]*', line):
            line = ''
        if re.match(r'(?:Input|Output)\s*:|NOTENOTE|\$NoKeywords', line):
            break
        lines.append(line)
    text = ' '.join(' '.join(lines).split())
    return '' if re.fullmatch(r'\W*', text) or looks_like_code(text) else text


def looks_like_code(text):
    return bool(re.search(r';\s*$|\bvirtual\b|^#|=\s*0\b', text))


def comment_before(text, offset):
    """The comment block ending on the line above offset, with no blank line between."""
    lines = text[:text.rfind('\n', 0, offset) + 1].split('\n')[:-1]
    block = []
    while lines:
        line = lines[-1].strip()
        if line.startswith('//') or (block and not line.endswith('*/') and block[0].endswith('*/') and '/*' not in ''.join(block)):
            block.insert(0, lines.pop().strip())
        elif line.endswith('*/') and (line.startswith(('/*', '*')) or '/*' not in line):
            block.insert(0, lines.pop().strip())
        else:
            break
    return tidy('\n'.join(block))


def comment_for(text, masked, start, stop, end):
    """A function's trailing comment, else the comment above it."""
    eol = text.find('\n', stop)
    rest = text[stop + 1:eol if eol >= 0 else end].strip()
    if rest.startswith(('//', '/*')):
        trailing = tidy(rest)
        if trailing:
            return trailing
    return comment_before(text, start)


# ---- finding definitions ----------------------------------------------------------------------

class Classes:
    def __init__(self, tree):
        self.tree = tree
        self.where = {}
        self.aliases = {}
        for path in tree.paths:
            if path.endswith('.h'):
                self.aliases.update((new, old) for old, new in
                                    re.findall(r'^\s*typedef\s+(\w+)\s+(\w+);', tree.text(path), re.M))
                for name in set(re.findall(r'\b(?:abstract_class|class|struct)\s+(?:[A-Z_]+\s+)*(\w+)[^;{}()]*\{', tree.text(path))):
                    self.where.setdefault(name, []).append(path)
        self.cache = {}

    def find(self, name, platform, module, near, namespace=None):
        """near: files that may hold the class; the first is the file using it."""
        name = name.split('::')[-1].strip()
        key = name, platform, module, near[0], namespace
        if key not in self.cache:
            self.cache[key] = self._find(name, platform, module, near, namespace)
        return self.cache[key]

    def _find(self, name, platform, module, near, namespace):
        top = near[0].split('/')[0]
        rank = {p: i for i, p in enumerate(near)}
        paths = [p for p in near if p not in self.where.get(name, [])][:1] + sorted(
            self.where.get(name, []),
            key=lambda p: (rank.get(p, len(rank)), not p.startswith('public/'), p.split('/')[0] != top, len(p), p))
        for path in paths:
            found = parse_class(self.tree, path, platform, module, name, namespace)
            if found:
                return found
        if namespace:
            return self.find(name, platform, module, near)
        if name in self.aliases:
            return self.find(self.aliases[name], platform, module, near)


def slots(classes, interface, platform, module, namespace=None):
    """[(function, class that declares it)] in vtable order; an unsupported base raises LookupError."""
    table = []
    for n, base in enumerate(interface.bases):
        parent = classes.find(base, platform, module, [interface.path], namespace)
        if not parent:
            raise LookupError(f'{interface.path}: base class {base} of {interface.name} not found')
        inherited = slots(classes, parent, platform, module, namespace)
        if n and inherited and table:
            continue  # a second base has its own table
        table += inherited
    have = {('~',) if f.is_destructor else f.key for f, _ in table}
    new = [f for f in interface.functions if (('~',) if f.is_destructor else f.key) not in have]
    if platform == 'windows':  # MSVC keeps overloads together, last declared first
        order = {}
        for name in interface.names:
            order.setdefault(name, len(order))
        new = [f for _, f in sorted(enumerate(new), key=lambda e: (order[e[1].name], -e[0]))]
    return table + [(f, interface.name) for f in new]


def numbered(table, platform):
    """GCC gives a virtual destructor two positions, MSVC one."""
    at, out = 0, []
    for function, owner in table:
        out.append((at, function, owner))
        at += 2 if function.is_destructor and platform == 'linux' else 1
    return out


# ---- registrations ----------------------------------------------------------------------------

class Registration:
    def __init__(self, version, interface, namespace, implementation, path, line, platforms, factory=None):
        self.factory = factory
        self.version, self.interface, self.namespace = version, interface, namespace
        self.implementation, self.path, self.line, self.platforms = implementation, path, line, platforms
        self.macro = None  # the macro naming the version
        self.windows = None  # (path, line) when Windows registers it in another file


def modules():
    """({source path: {shipped DLL}}, through the static libraries each DLL links; {DLL: its defines})"""
    projects = json.loads((ROOT / PROJECTS).read_text())
    owners, defines = {}, {}

    def sources(name, seen):
        project = projects.get(name)
        if not project or name in seen:
            return
        seen.add(name)
        for source in project['sources']:
            yield str((ROOT / project['dir'] / source).resolve().relative_to(ROOT))
        for link in project['links']:
            if projects.get(link, {}).get('kind') == 'stlib':
                yield from sources(link, seen)

    for name, project in projects.items():
        if project['kind'] == 'shlib' and not name.endswith('_srv') and name not in MAC_ONLY:
            dll = re.sub('^lib(?=tier0|vstdlib|togl)', '', name)
            defines[dll] = project['defines']
            for source in sources(name, set()):
                owners.setdefault(source, set()).add(dll)
    return owners, defines


def version_strings(tree):
    """{macro: {platform: string}}; a macro defined twice keeps every value with its file."""
    found = {}
    for path in tree.paths:
        text = tree.text(path)
        for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+"([^"\n]*)"', text, re.M):
            found.setdefault(m.group(1), []).append((path, m.group(2)))
    return found


def resolve_version(expr, versions, near):
    out = ''
    for string, macro in re.findall(r'"([^"]*)"|(\w+)', expr):
        if macro:
            values = versions.get(macro)
            if not values:
                return None
            here = [v for p, v in values if p in near] or [v for p, v in values if p.startswith('public/')] \
                or [v for _, v in values]
            string = here[0]
        out += string
    return out


def registrations(tree, owners, versions):
    out = {}
    owners = {**owners, **{windows: owners[linux] for linux, windows in WINDOWS_SOURCES.items()}}
    headers = [p for p in tree.paths if p.endswith('.h') and 'EXPOSE_' in tree.text(p)
               and p not in ('public/tier1/interface.h', 'public/unitlib/unitlib.h')]
    for path in sorted(tree.paths, key=lambda p: p in WINDOWS_SOURCES.values()):
        raw = tree.text(path)
        if path in owners:
            dlls = owners[path]
        elif path in headers:
            folder, name = path.rsplit('/', 1)
            dlls = set().union(*(owners[p] for p in owners if p.startswith(folder) and (ROOT / p).exists()
                                 and name in tree.text(p) and path in includes(tree, p)[1:]), set())
        else:
            continue
        if 'EXPOSE_' not in raw:
            continue
        for dll in dlls:
            for platform in PLATFORMS if path not in WINDOWS_SOURCES.values() else ('windows',):
                text, masked = tree.active(path, platform, dll)
                for m in re.finditer(r'\bEXPOSE_(INTERFACE_FN|INTERFACE|SINGLE_INTERFACE(?:_GLOBALVAR(?:_WITH_NAMESPACE)?)?)\s*\(', masked):
                    args = split_parameters(blank(text[m.start():m.start() + 600], strings=False))[1]
                    namespace = None
                    if m.group(1).endswith('NAMESPACE'):
                        namespace = args.pop(1).rstrip(': ')
                    implementation, interface = args[0], args[1]
                    version = resolve_version(args[2], versions, includes(tree, path))
                    interface = {'ICVar': 'ICvar', 'CVAudio': 'IVAudio'}.get(interface, interface)
                    if version is None:
                        print(f'warning: {path}: unknown version {args[2]}', file=sys.stderr)
                        continue
                    key = dll, version, interface
                    line = line_of(text, m.start())
                    if platform == 'windows' and path in WINDOWS_SOURCES:
                        continue
                    if key in out:
                        out[key].platforms.add(platform)
                        if path in WINDOWS_SOURCES.values():
                            out[key].windows = path, line
                    elif m.group(1) == 'INTERFACE_FN':
                        factory = re.sub(r'^\(.*?\)\s*', '', implementation)
                        out[key] = Registration(version, interface, namespace, None, path, line, {platform}, factory)
                    else:
                        out[key] = Registration(version, interface, namespace, implementation, path, line, {platform})
                    out[key].macro = args[2].strip()
    # BlackMesaUI writes its own CreateInterface instead of using the macros.
    path = 'blackmesaui/BlackMesaUI.cpp'
    line = line_of(tree.text(path), tree.text(path).index('*CreateInterface('))
    out['BlackMesaUI', '', 'IProxyExternalUI'] = Registration(
        '', 'IProxyExternalUI', None, 'BlackMesaUIInstance', path, line, set(PLATFORMS))
    return out


def includes(tree, path, cache={}):
    """path, then the tree headers it includes, directly or not (nearest first)."""
    if path in cache:
        return cache[path]
    if not cache.get(None):
        cache[None] = {}
        for p in tree.paths:
            cache[None].setdefault(p.rsplit('/', 1)[-1].lower(), []).append(p)
    order, queue = [path], [path]
    while queue:
        current = queue.pop(0)
        for name in re.findall(r'^\s*#\s*include\s+["<]([^">]+)[">]', tree.text(current), re.M):
            name = name.replace('\\', '/').lstrip('./').lower()
            options = [p for p in cache[None].get(name.rsplit('/', 1)[-1], []) if ('/' + p.lower()).endswith('/' + name)]
            if not options:
                continue
            here = current.rsplit('/', 1)[0]
            best = min(options, key=lambda p: (p.rsplit('/', 1)[0] != here, p.split('/')[0] != current.split('/')[0]
                                               and not p.startswith('public/'), len(p)))
            if best not in order:
                order.append(best)
                queue.append(best)
    cache[path] = order
    return order


# ---- pages ------------------------------------------------------------------------------------

def cell(text):
    return re.sub(r'(?<!\\)\|', r'\\|', text).replace('<', '&lt;')


def code(text):
    return '`' + text.replace('|', '\\|') + '`'


def link(path, line, label=None):
    return f'[{label or path}](../../{path}#L{line})'


def anchor(text):
    return re.sub(r'[^\w\- ]', '', text.lower()).replace(' ', '-')


class Docs:
    def __init__(self):
        self.tree = Tree()
        self.classes = Classes(self.tree)
        self.owners, self.tree.dll_defines = modules()
        self.registrations = registrations(self.tree, self.owners, version_strings(self.tree))
        try:
            old = Tree(BASE)
        except subprocess.CalledProcessError:
            sys.exit(f'commit {BASE[:9]} is needed to mark what Black Mesa added; fetch the full history first')
        single = sdk()
        self.old = {'sp': Classes(single), 'engine': Classes(old)}
        self.sdk_versions = version_strings(single)
        self.base = {}
        self.problems = []
        self.interfaces = {}   # dll -> [(registration, {platform: (Interface, table)})]
        for (dll, _, _), reg in sorted(self.registrations.items(), key=lambda e: (e[0][0].lower(), e[0][2].lower(), e[0][1])):
            self.interfaces.setdefault(dll, []).append((reg, self.tables(reg, dll)))

    def tables(self, reg, dll):
        out = {}
        for platform in PLATFORMS:
            if platform not in reg.platforms:
                continue
            found = self.classes.find(reg.interface, platform, dll, includes(self.tree, reg.path), reg.namespace)
            if not found:
                self.problems.append(f'{dll}: {reg.interface} ({reg.path}) has no class definition on {platform}')
                continue
            try:
                out[platform] = found, numbered(slots(self.classes, found, platform, dll, reg.namespace), platform)
            except (LookupError, ValueError, AttributeError) as error:
                self.problems.append(f'{dll}: {reg.interface} on {platform}: {error}')
        return out

    def old_functions(self, which, name, platform, path):
        """{key: name} of the interface in the SP SDK ('sp') or the 2018 engine ('engine'); None if it has no such class."""
        key = which, name, platform, path
        if key not in self.base:
            classes = self.old[which]
            old = classes.find(name, platform, '', [path])
            self.base[key] = None if not old else {f.key: f.name for f, _ in slots(classes, old, platform, '')
                                                   if not f.is_destructor}
        return self.base[key]

    def objects(self):
        """Interfaces with no version name that a listed function returns: [(name, how to get it, tables)]"""
        listed = UNUSED | {t[0].name for es in self.interfaces.values() for _, ts in es for t in ts.values()}
        queue = [(dll, tables) for dll, es in self.interfaces.items() for _, tables in es]
        found = {}
        while queue:
            dll, tables = queue.pop(0)
            for platform, (interface, table) in tables.items():
                for _, function, _ in table:
                    head = split_parameters(function.declaration)[0]
                    m = re.match(r'(?:const\s+)?(?:\w+::)?(I[A-Z]\w+)\s*(?:const\s*)?[*&]', head)
                    if not m or m.group(1) in listed:
                        continue
                    listed.add(m.group(1))
                    got = {}
                    for p in PLATFORMS:
                        near = includes(self.tree, interface.path)
                        c = self.classes.find(m.group(1), p, dll, near)
                        if c:
                            try:
                                got[p] = c, numbered(slots(self.classes, c, p, dll), p)
                            except LookupError as error:
                                self.problems.append(f'{m.group(1)}: {error}')
                    if len(got) == 2 and all(t for _, t in got.values()):
                        found[m.group(1)] = f'{interface.name}::{function.name}', got
                        queue.append((dll, got))
        return found

    def objects_page(self, found):
        out = ['# Objects', '', 'Interfaces without a version name. You get one by calling a function on another interface. '
               '[Back to the index](README.md).', '']
        for name, (source, tables) in sorted(found.items(), key=lambda e: e[0].lower()):
            interface = tables['linux'][0]
            state = self.status(tables)[0]
            out += [f'## {name}', '']
            if interface.comment:
                out += [cell(interface.comment), '']
            out += [f'- **Returned by:** `{source}()`', f'- **Declared in:** {link(interface.path, interface.line)}']
            out += self.comparison(tables)
            out += [''] + self.function_table(tables, state) + ['']
        return '\n'.join(out).rstrip() + '\n'

    def is_proxy(self, reg):
        return reg.interface == 'IMaterialProxy'

    def render(self):
        pages = {}
        for dll, entries in self.interfaces.items():
            entries = [e for e in entries if not self.is_proxy(e[0])]
            if entries:
                pages[f'{dll}.md'] = self.dll_page(dll, entries)
        pages['material-proxies.md'] = self.proxy_page()
        pages['objects.md'] = self.objects_page(self.objects())
        pages['README.md'] = self.index()
        return pages

    def compare(self, which, function, owner, path):
        """'' if any platform's old class has this function, else 'changed' or 'added'; None without an old class"""
        found = self.classes.find(owner, 'linux', '', [path])
        old = [o for o in (self.old_functions(which, owner, p, found.path if found else path) for p in PLATFORMS) if o is not None]
        if not old:
            return None
        if any(function.key in o for o in old):
            return ''
        return 'changed' if any(function.name in o.values() for o in old) else 'added'

    def mark(self, tables, platform, function, owner):
        """The label for a function that differs from the SP SDK, or from the 2018 engine where the SDK has no such class"""
        if function.is_destructor or owner == 'IAppSystem':
            return ''
        path = tables[platform][0].path
        sp, engine = (self.compare(which, function, owner, path) for which in ('sp', 'engine'))
        if sp and engine == '':
            return {'added': 'Not in the SP SDK.', 'changed': 'Different in the SP SDK.'}[sp]
        mark = engine if sp is None else sp
        return f'{mark.capitalize()} for Black Mesa.' if mark else ''

    def status(self, tables):
        """('new' | 'engine' (not in the SP SDK) | 'sp', functions added or changed, names only the old version has,
        whether the functions in both are in another order)"""
        old = {which: [o for p, (i, _) in tables.items()
                       if (o := self.old_functions(which, i.name, p, i.path)) is not None] for which in self.old}
        state = 'sp' if old['sp'] else 'engine' if old['engine'] else 'new'
        if state == 'new':
            return state, 0, [], False
        marked = {f.key for p, (_, table) in tables.items() for _, f, owner in table if self.mark(tables, p, f, owner)}
        names = {f.name for _, table in tables.values() for _, f, _ in table}
        gone = [n for n in dict.fromkeys(n for o in old[state] for n in o.values()) if n not in names]
        moved = False
        for p, (interface, table) in tables.items():
            before = self.old_functions(state, interface.name, p, interface.path) or {}
            now = [f.key for _, f, _ in table if f.key in before]
            moved |= now != [k for k in before if k in set(now)]
        return state, len(marked), gone, moved

    def comparison(self, tables):
        """The facts to list about how the interface differs"""
        state, _, gone, moved = self.status(tables)
        out = []
        if state == 'new':
            out.append('- **New in Black Mesa**')
        elif state == 'engine':
            out.append("- **Not in the SP SDK**; compared with Valve's 2018 engine instead")
        if gone:
            out.append(f'- **Only in {"the SP SDK" if state == "sp" else "the 2018 engine"}:** ' + ', '.join(f'`{n}`' for n in gone))
        if moved:
            out.append('- **Reordered:** some functions in both versions are in a different order here')
        return out

    def dll_page(self, dll, entries):
        out = [f'# {dll}', '', f'Interfaces provided by `{dll}.dll` on Windows and `{library(dll)}` on Linux. '
               '[Back to the index](README.md).', '']
        shown = {}
        for reg, tables in entries:
            out += [f'## {reg.interface}', '']
            facts = [f'- **Version name:** `{reg.version}`' if reg.version else
                     '- **Version name:** none; `CreateInterface` returns it for any name']
            interface = next(iter(tables.values()))[0] if tables else None
            if interface:
                facts.append(f'- **Declared in:** {link(interface.path, interface.line)}')
            by = f'`{reg.implementation}` in ' if reg.implementation else f'`{reg.factory}()` in '
            also = f' on Linux, {link(*reg.windows)} on Windows' if reg.windows else ''
            facts.append(f'- **Provided by:** {by}{link(reg.path, reg.line)}{also}')
            if len(reg.platforms) == 1:
                facts.append(f'- **Only on:** {next(iter(reg.platforms)).capitalize()}')
            if not interface or not any(t for _, t in tables.values()):
                facts.append('- Not a list of functions; the name returns the object itself.')
                out += facts + ['']
                continue
            state = self.status(tables)[0]
            facts += self.comparison(tables)
            old = [v for p, v in self.sdk_versions.get(reg.macro, []) if p.startswith(('public/', 'game/'))]
            if old and reg.version not in old:
                here = any(old[0] == r.version for r, _ in entries)
                facts.append(f'- **Version name in the SP SDK:** `{old[0]}`' + ('' if here else ', which Black Mesa does not have'))
            if interface.name != reg.interface:
                facts.append(f'- **Another name for:** `{interface.name}`')
            if interface.comment:
                out += [cell(interface.comment), '']
            key = tuple((p, i.path, i.line) for p, (i, _) in tables.items())
            if key in shown:
                out += facts + ['', f'Same functions as [{shown[key]}](#{anchor(shown[key])}).', '']
                continue
            shown[key] = reg.interface
            out += facts + [''] + self.function_table(tables, state) + ['']
        return '\n'.join(out).rstrip() + '\n'

    def function_table(self, tables, state):
        rows, order = {}, []
        for platform, (_, table) in tables.items():
            for at, function, owner in table:
                key = ('~',) if function.is_destructor else function.key
                if key not in rows:
                    rows[key] = dict(function=function, owner=owner)
                    order.append(key)
                rows[key][platform] = at
        both = len(tables) == 2
        same = both and all(r.get('linux') == r.get('windows') for r in rows.values())
        first = next(iter(tables))
        if both and not same:  # functions only Windows has go where Windows has them
            order.sort(key=lambda k: (rows[k].get('linux', rows[k].get('windows', 0) + 0.5)))
            head = ['| Linux | Windows | Function | Notes |', '|--:|--:|---|---|']
        else:
            head = ['| # | Function | Notes |', '|--:|---|---|']
        out = head
        for key in order:
            row = rows[key]
            f, owner = row['function'], row['owner']
            notes = []
            mark = state != 'new' and self.mark(tables, next(p for p in PLATFORMS if p in row), f, owner)
            if mark:
                notes.append(f'**{mark}**')
            if re.search(r'Unknown\d+$', f.name):
                notes.append('Purpose not known yet.')
            if owner != tables[first][0].name:
                notes.append(f'From `{owner}`.')
            if f.comment:
                notes.append(cell(f.comment))
            at = [str(row.get(p, '–')) for p in PLATFORMS] if both and not same else [str(row[first])]
            out.append(f'| {" | ".join(at)} | {code(f.declaration)} | {" ".join(notes)} |')
        return out

    def proxy_page(self):
        out = ['# Material proxies', '',
               'Each of these is an `IMaterialProxy` that a `.vmt` can name in its `Proxies` block. '
               f'The version name is the proxy name followed by `{PROXY_SUFFIX}`. [Back to the index](README.md).', '']
        regs = [(reg, dll) for dll, entries in self.interfaces.items() for reg, _ in entries if self.is_proxy(reg)]
        tables = next(t for entries in self.interfaces.values() for r, t in entries if self.is_proxy(r))
        interface = next(iter(tables.values()))[0]
        out += [f'`IMaterialProxy` is declared in {link(interface.path, interface.line)}:', '']
        out += self.function_table(tables, '') + ['', '| Proxy | Class | Source |', '|---|---|---|']
        for reg, dll in sorted(regs, key=lambda r: r[0].version.lower()):
            name = reg.version[:-len(PROXY_SUFFIX)] if reg.version.endswith(PROXY_SUFFIX) else reg.version
            out.append(f'| `{name}` | `{reg.implementation}` | {link(reg.path, reg.line)} |')
        return '\n'.join(out) + '\n'

    def index(self):
        out = [INTRO]
        for dll, entries in self.interfaces.items():
            entries = [e for e in entries if not self.is_proxy(e[0])]
            if not entries:
                continue
            out += [f'### [{dll}]({dll}.md)', '', '| Interface | Version name | Functions | Compared with the SP SDK |', '|---|---|--:|---|']
            seen = {}
            for reg, tables in entries:
                slug = anchor(reg.interface)
                n = seen[slug] = seen.get(slug, -1) + 1
                state, added, gone, moved = self.status(tables) if tables else ('sp', 0, [], False)
                counts = [len(t) for _, t in tables.values()]
                parts = [f'{added} added or changed'] * bool(added) + [f'{len(gone)} removed'] * bool(gone) + ['reordered'] * moved
                note = {'new': 'New', 'engine': 'Not in the SDK', 'sp': ''}[state]
                note += (': ' if note and parts else '') + ', '.join(parts)
                if len(reg.platforms) == 1:
                    note = (note + ', ' if note else '') + f'{next(iter(reg.platforms)).capitalize()} only'
                total = '–' if not any(counts) else str(counts[0]) if len(set(counts)) == 1 else \
                    f'{counts[0]} Linux, {counts[1]} Windows'
                out.append(f'| [{reg.interface}]({dll}.md#{slug}{f"-{n}" if n else ""}) | {f"`{reg.version}`" if reg.version else "any"} | {total} | {note} |')
            out.append('')
        return '\n'.join(out).rstrip() + '\n'


def library(dll):
    return ('lib' if dll in ('tier0', 'vstdlib', 'togl') else '') + dll + '.so'


INTRO = f'''# Interfaces

Black Mesa is split into DLLs (engine, client, server, materialsystem and so on). They call each other through
interfaces: lists of functions that one DLL offers the others under a version name. A mod or server plugin uses the
same interfaces to call the game.

```cpp
IVEngineClient *engine = (IVEngineClient *)engineFactory( "VEngineClient015", NULL );
if ( engine && engine->IsInGame() )
\t...
```

A call goes by the function's position in the list, not its name. If a header is missing a function, or has two in the
wrong order, every call after that point runs the wrong one.

These pages list each interface, who provides it, and its functions in order.

- **Positions** are for the original 32-bit Linux and Windows games, counted from 0. When the two platforms differ,
  the table has a column for each. GCC gives a virtual destructor two positions and MSVC gives it one, and MSVC groups
  overloads together in reverse.
- **The last column below** compares each interface with Source SDK 2013 Singleplayer. Blank means it is the same.
  "6 added or changed" means 6 functions are missing from the SDK or declared differently there. "Removed" counts
  functions only the SDK has. "Reordered" means functions in both are in another order. "New" means only Black Mesa has
  the interface. "Not in the SDK" is an engine interface that Valve left out of the SDK, compared with Valve's 2018
  engine instead.
- **Not in the SP SDK** and **different in the SP SDK** mark what Valve itself changed after that SDK. The multiplayer SDK
  has some of it.
- **Notes** are the comments in the header. To improve one, edit the header.

The pages are generated. After changing an interface, run `python3 devtools/interface_docs/generate.py`.

Two pages cover the rest: [objects](objects.md) that you get by calling an interface, such as `IMatRenderContext` and
`IWorkshop`, and the [material proxies](material-proxies.md) that materials can use.

## By DLL
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--check', action='store_true', help='only report whether the pages are current')
    args = parser.parse_args()
    docs = Docs()
    for problem in docs.problems:
        print('warning:', problem, file=sys.stderr)
    pages = docs.render()
    out = ROOT / OUT
    current = {p.name: p.read_text() for p in out.glob('*.md')} if out.is_dir() else {}
    if args.check:
        stale = sorted(n for n in pages.keys() | current.keys() if pages.get(n) != current.get(n))
        if stale:
            sys.exit(f'out of date: {", ".join(stale)}; run {Path(__file__).relative_to(ROOT)}')
        return
    out.mkdir(parents=True, exist_ok=True)
    for name in current.keys() - pages.keys():
        (out / name).unlink()
    for name, text in pages.items():
        (out / name).write_text(text)


if __name__ == '__main__':
    main()
