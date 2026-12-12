import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

import game_functions as game


class RuntimeFunctionsTest(unittest.TestCase):
    def test_only_playable_projects(self):
        win = game.windows_projects()
        self.assertIn("server_bms", win)
        self.assertIn("client_bms", win)
        self.assertFalse(set(win) & {"hammer", "unitlib", "dedicated", "vbsp", "tier1", "particles"})
        self.assertTrue(game.CORE <= set(game.GAME_MODULES))
        self.assertFalse(any(p.endswith("_srv") for p in game.GAME_MODULES))
        self.assertNotIn("srcds_linux", game.GAME_MODULES)

    def test_no_credit_for_search_hits_or_wrong_targets(self):
        rows = [dict(status=s, size=i, found=True) for i, s in enumerate(
            ("exact", "unnamed", "wrong_target", "named_diff"), start=1)]
        c = game.score(rows)
        self.assertEqual((c["exact"], c["named"], c["total"]), (1, 3, 4))
        self.assertEqual((c["exact_bytes"], c["named_bytes"], c["all_bytes"]), (1, 8, 10))
        self.assertEqual(game.percent(0, 0), "-")

    def test_windows_project_objects_only(self):
        own = game.windows_objects("engine")
        self.assertIn("cl_main.obj", own)
        rows = [dict(tu=tu, status="exact", size=10)
                for tu in ("CL_MAIN.obj", "jerror.obj", "bzlib.obj", "utlbuffer.obj")]
        c = game.score(rows, own)
        self.assertEqual((c["total"], c["excluded"]), (1, 3))
        self.assertIn("bms_input_win.obj", game.windows_objects("client_bms"))
        self.assertIn("moc_blackmesauiinstance.obj", game.windows_objects("blackmesaui"))

    def test_linux_extra_files_and_missing_modules(self):
        with TemporaryDirectory() as tmp:
            folder = Path(tmp)
            for project in ("server", "server_srv", "hammer", "lib_jpeg_client"):
                (folder / (project + ".json")).write_text(json.dumps([dict(status="exact", size=7)]))
            rows = dict(game.measure("linux", folder))
            self.assertIsNone(rows["client"])
            self.assertEqual([name for name, c in rows.items() if c], ["server"])

    def test_wrong_image_rejected(self):
        with TemporaryDirectory() as tmp:
            folder = Path(tmp)
            (folder / "engine.json").write_text(json.dumps(dict(retail="bin/hammer.dll")))
            with self.assertRaisesRegex(ValueError, "Unexpected retail"):
                list(game.measure("windows", folder))
