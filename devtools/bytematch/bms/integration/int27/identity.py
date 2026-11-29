"""Integration 27's test stages get private bundle identifiers com.crowbarcollective.i27*, so no run
reads or writes the game's own Metal cache. Import after int23's probe module is on the path."""
import hashlib

import probe

probe.test_identifier = lambda stage: b'com.crowbarcollective.i27' + hashlib.sha1(
    str(stage.resolve()).encode()).hexdigest()[:6].encode()
