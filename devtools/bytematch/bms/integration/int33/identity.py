"""Integration 33's test stages get private bundle identifiers com.crowbarcollective.i33*, so no run
reads or writes the game's own Metal cache, and every run uses the offline libsteam_api stand-in
(BMS_STEAMSTUB=1: launch.sh would use the real library while the user's Steam is open). Import after
int23's probe module is on the path."""
import hashlib
import os
import re

import probe

os.environ['BMS_STEAMSTUB'] = '1'
probe.test_identifier = lambda stage: b'com.crowbarcollective.i33' + hashlib.sha1(
    str(stage.resolve()).encode()).hexdigest()[:6].encode()


def source(root):
    """The game folder test stages are cloned from: the staged game, which the user does not play from (it is
    renamed to mac-game only at the very end)."""
    return root / 'staging-game/game'


def zero_failures_only(line):
    """tometal's summaries count failures: a line whose only mention of one is a count of zero is not a problem."""
    rest = re.sub(r'\b0 failed[^,;)]*', '', line)
    return rest != line and not re.search(r'fail|error|GL_INVALID|unusable', rest, re.I)
