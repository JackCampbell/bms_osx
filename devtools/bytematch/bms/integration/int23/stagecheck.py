#!/usr/bin/env python3
"""Static checks of a staged shader warm-up list (integration 23).

usage: stagecheck.py <staged game folder> <scratch dir> [user glshaders.cfg ...]
The staged bms/glbaseshaders_osx.cfg must equal the tree's list, byte for byte. Every draw state
in it, and in each user list given, is then read by ToGL's own parser: the struct
GLMContext::ShaderPreloadDrawState is cut out of togl/linuxwin/glmgr.cpp and compiled for the host.
The game ignores a state it cannot parse without a message (it guesses one instead), so a preload
without warnings does not prove that the recorded states are used.
"""
import collections
import hashlib
import re
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[5]


def main():
    game, scratch = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    staged = game / 'bms/glbaseshaders_osx.cfg'
    tree = REPO / 'devtools/bytematch/bms/macos/build/glbaseshaders_osx.cfg'
    digest = [hashlib.sha256(p.read_bytes()).hexdigest() for p in (staged, tree)]
    print('staged %s\ntree   %s\nstaged list equals the tree: %s' % (digest[0], digest[1], digest[0] == digest[1]))

    source = (REPO / 'togl/linuxwin/glmgr.cpp').read_text(errors='replace')
    start = source.index('struct GLMContext::ShaderPreloadDrawState')
    struct = source[start:source.index('\n};\n', start) + 4].replace('GLMContext::', '')
    planes = re.search(r'#define\s+kGLMUserClipPlanes\s+(\d+)',
                       (REPO / 'public/togl/linuxwin/glbase.h').read_text())[1]
    scratch.mkdir(parents=True, exist_ok=True)
    harness = scratch / 'drawstate.cpp'
    harness.write_text('\n'.join([
        '#define GL_SILENCE_DEPRECATION', '#include <OpenGL/gl.h>', '#include <OpenGL/glext.h>',
        '#include <limits.h>', '#include <stdio.h>', '#include <stdlib.h>', '#include <string.h>',
        '#define MAX(a, b) ((a) > (b) ? (a) : (b))', '#define ARRAYSIZE(a) (sizeof(a) / sizeof((a)[0]))',
        '#define kGLMUserClipPlanes ' + planes, struct,
        'int main() { static char line[4096]; while ( fgets( line, sizeof( line ), stdin ) ) {',
        '  line[strcspn( line, "\\n" )] = 0; ShaderPreloadDrawState s; const bool ok = s.Parse( line );',
        '  printf( "%d %u %zu %x %x\\n", ok, s.layoutStreams, strlen( line ), s.clipPlanes, s.halfFloatSamplers ); } }']))
    tool = scratch / 'drawstate'
    subprocess.run(['clang++', '-std=c++17', '-O1', str(harness), '-o', str(tool)], check=True)
    limit = int(re.search(r'kGLMShaderDrawStateLength = (\d+)',
                          (REPO / 'public/togl/linuxwin/cglmprogram.h').read_text())[1])
    bad = digest[0] != digest[1]
    for path in [staged, *map(Path, sys.argv[3:])]:
        text = path.read_text(errors='replace')
        rows = len(re.findall(r'^\s*"vs"\s', text, re.M))
        states = re.findall(r'^\s*"draw"\s+"([^"]*)"', text, re.M)
        parsed = subprocess.run([str(tool)], input=''.join(s + '\n' for s in states), capture_output=True,
                                text=True, check=True).stdout.splitlines()
        fields = [r.split() for r in parsed]
        failed = sum(r[0] != '1' for r in fields)
        words = collections.Counter(len(s.split()) for s in states)
        longest = max((len(s) for s in states), default=0)
        print('%s: %d rows, %d with a draw state (words: %s), %d with a layout, %d with clip planes, '
              '%d with half-float samplers, longest %d of %d characters, %d states rejected by the parser' % (
                  path.name, rows, len(states), dict(sorted(words.items())), sum(int(r[1]) > 0 for r in fields),
                  sum(r[3] != '0' for r in fields), sum(r[4] != '0' for r in fields), longest, limit - 1, failed))
        bad = bad or failed or longest >= limit
    harness.unlink()
    tool.unlink()
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
