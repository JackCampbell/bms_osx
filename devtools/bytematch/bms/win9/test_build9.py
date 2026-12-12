"""Build driver tests without Wine or the vendor SDK."""
from contextlib import redirect_stdout
from io import StringIO
import os
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import build9


class DependencyTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.release = Path(folder.name, "Release")
        self.release.mkdir()
        self.args = SimpleNamespace(no_ftol3=False, clean=False, deps_existing=True, reuse_deps=False,
                                    skip_existing=False, no_compile=False, no_deps=False, files=None,
                                    link=False, zi=False, chunk=25, jobs=2)
        self.module = dict(project_dir=folder.name, output="fixture", type="lib", libs=[],
                           sources=[dict(path="fixture.cpp", lang="c++")], cl=[], defines=[], includes=[])
        for mock in (patch.object(build9, "ensure_release_link"),
                     patch.object(build9.M, "module", return_value=self.module),
                     patch.object(build9.B2, "resolve_module_name", return_value="fixture")):
            mock.start()
            self.addCleanup(mock.stop)

    def test_failed_compile_with_stale_object(self):
        (self.release / "fixture.obj").touch()
        for builder in (build9.Builder9, build9.Builder9R1):
            with self.subTest(builder=builder), redirect_stdout(StringIO()), \
                    patch.object(build9.B, "run_in", return_value=(2, 0)) as run:
                with self.assertRaisesRegex(RuntimeError, "Compilation failed"):
                    builder(self.args).build("fixture")
                self.assertEqual([call.args[1] for call in run.call_args_list], ["cl"])

    def test_archive_only_dependency(self):
        archive = self.release / "fixture.lib"
        archive.touch()
        with redirect_stdout(StringIO()) as output, patch.object(build9.B, "run_in") as run:
            result = build9.Builder9(self.args).build("fixture", dep=True)
        run.assert_not_called()
        self.assertEqual(Path(result["_lib"]), archive)
        self.assertNotIn("missing object", output.getvalue())

    def test_replay_rejects_unverified_png_sources(self):
        archive = self.release / "libpng-1.5.2.tar.gz"
        archive.write_bytes(b"wrong archive")
        with patch.dict(os.environ, BMS_WIN_LIBPNG=str(archive)), patch.object(build9.B, "run_in") as run:
            with self.assertRaisesRegex(ValueError, "libpng 1.5.2"):
                build9.B2.replay_png(str(self.release.parent))
        run.assert_not_called()

    def test_compile_only_probe(self):
        self.args.files = "fixture.cpp"
        with redirect_stdout(StringIO()) as output, patch.object(build9.B, "run_in", return_value=(2, 0)):
            build9.Builder9R1(self.args).build("fixture")
        self.assertIn("FAILED", output.getvalue())
