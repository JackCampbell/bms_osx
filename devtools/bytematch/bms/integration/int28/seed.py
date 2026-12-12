"""Integration 28: a private test stage cloned from the staged game (identity.source), with a copy of the user's data.

The user's folder is only read. The stage gets its own bundle identifier (identity.py), so its first launch
starts with an empty Metal cache, and ScreenWindowed is forced to 1.
"""
import re
import shutil
import subprocess
import sys

import probe

import identity  # noqa: F401  (private i28 bundle identifier)


def clone(source, stage):
    if stage.exists():
        sys.exit('%s exists' % stage)
    subprocess.run(['cp', '-c', '-R', str(source), str(stage)], check=True)
    probe.private_identity(stage)


def user_data(stage, user, renderer, saves=False):
    """renderer: 'saved' copies the user's renderer_mac.cfg (must say metal), None leaves none (OpenGL)."""
    bms = stage / 'bms'
    for name in ('config.cfg', 'videoconfig_mac.cfg'):
        text = (user / 'cfg' / name).read_text(errors='surrogateescape')
        if 'cl_cloud_settings' in text:
            sys.exit('%s sets cl_cloud_settings' % name)
        if name.startswith('video'):
            text = re.sub(r'("ScreenWindowed"\s+)"\d"', r'\g<1>"1"', text)
        target = bms / 'cfg' / name
        target.unlink(missing_ok=True)
        target.write_text(text, errors='surrogateescape')
    (bms / 'glshaders.cfg').unlink(missing_ok=True)
    shutil.copyfile(user / 'glshaders.cfg', bms / 'glshaders.cfg')
    if renderer == 'saved':
        shutil.copyfile(user / 'cfg/renderer_mac.cfg', bms / 'cfg/renderer_mac.cfg')
        assert (bms / 'cfg/renderer_mac.cfg').read_text().startswith('renderer metal')
    if saves:
        (bms / 'save').mkdir(exist_ok=True)
        for f in (user / 'save').iterdir():
            if f.is_file():
                shutil.copy2(f, bms / 'save' / f.name)


def metal_cache(stage):
    from pathlib import Path
    root = subprocess.run(['getconf', 'DARWIN_USER_CACHE_DIR'], capture_output=True, text=True).stdout.strip()
    return Path(root) / probe.test_identifier(stage).decode()
