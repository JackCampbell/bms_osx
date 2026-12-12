"""Stage the game-owned Linux libraries without Docker, downloads or a Steam installation."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest


class GameLibrariesTest(unittest.TestCase):
    def test_game_folder(self):
        with tempfile.TemporaryDirectory() as tmp:
            game = Path(tmp, "Black Mesa")
            stage = Path(tmp, "build inputs")
            source = game / "bin"
            source.mkdir(parents=True)
            env = dict(os.environ, BMS_GAME_DIR=str(game), STANDINS=str(stage))
            cmd = ["bash", str(Path(__file__).with_name("standins.sh")), "--game-libs-only"]
            missing = subprocess.run(cmd, env=env, capture_output=True, text=True)
            self.assertNotEqual(missing.returncode, 0)
            self.assertIn(str(source / "libsteam_api.so"), missing.stderr)
            self.assertFalse(stage.exists())
            files = {
                "libsteam_api.so": "lib/public/linux32/libsteam_api.so",
                "libopenvr_api.so": "lib/public/linux32/libopenvr_api.so",
                "libSDL2-2.0.so.0": "lib/public/linux32/libSDL2.so",
                "libtcmalloc_minimal.so.4": "syslib/libtcmalloc_minimal.so",
            }
            for name in files:
                (source / name).write_text(name)
            subprocess.run(cmd, env=env, check=True)
            for name, output in files.items():
                self.assertEqual((stage / output).read_text(), name)
                self.assertEqual((source / name).read_text(), name)
            self.assertFalse((stage / "STANDINS.txt").exists())
