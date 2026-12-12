"""Integration 28's test stages get private bundle identifiers com.crowbarcollective.i28*, so no run
reads or writes the game's own Metal cache, and every run uses the offline libsteam_api stand-in
(BMS_STEAMSTUB=1: launch.sh would use the real library while the user's Steam is open). Import after
int23's probe module is on the path."""
import hashlib
import os

import probe

os.environ['BMS_STEAMSTUB'] = '1'
probe.test_identifier = lambda stage: b'com.crowbarcollective.i28' + hashlib.sha1(
    str(stage.resolve()).encode()).hexdigest()[:6].encode()


def source(root):
    """The game folder test stages are cloned from: tools/pristine.py's copy when there is one (made once the
    user's own game ran from mac-game/game), else the staged game itself."""
    pristine = root / 'pristine/game'
    return pristine if pristine.is_dir() else root / 'mac-game/game'
