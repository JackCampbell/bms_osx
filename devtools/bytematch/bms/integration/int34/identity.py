"""Integration 34 (lane bms-r12-occrace): test stages get private bundle identifiers com.crowbarcollective.i34*, so no
run reads or writes the game's own Metal cache, and every run uses the offline libsteam_api stand-in
(BMS_STEAMSTUB=1). Import after int23's probe module is on the path."""
import hashlib
import os

import probe

os.environ['BMS_STEAMSTUB'] = '1'
probe.test_identifier = lambda stage: b'com.crowbarcollective.i34' + hashlib.sha1(
    str(stage.resolve()).encode()).hexdigest()[:6].encode()


def source(root):
    """The staged game test stages are cloned from (renamed to mac-game only at the very end)."""
    return root / 'staging-game/game'
