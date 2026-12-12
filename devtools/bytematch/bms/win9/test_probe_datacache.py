from collections import Counter
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from probe_datacache import check_references, map_fields, prepare_fresh, probe


class FreshBuildTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.src = self.root / "src"
        self.release = self.src / "datacache/Release"
        self.release.mkdir(parents=True)
        self.deps = self.root / "deps"

    def test_release_sources_and_dependency_archives(self):
        archives = []
        for library in ("tier0", "tier1", "tier2", "tier3", "interfaces", "vstdlib"):
            archive = Path(library, "Release", library + ".lib")
            archives.append(archive)
            (self.deps / archive).parent.mkdir(parents=True)
            (self.deps / archive).write_text(library)
        with patch.object(probe, "prepare", return_value=self.src) as prepare:
            src, files = prepare_fresh(self.root, self.deps)
        self.assertCountEqual(files, ("datacache.cpp", "mdlcache.cpp", "memoverride.cpp",
                                      "pointeroverride.asm", "precachesystem.cpp", "resourceaccesscontrol.cpp",
                                      "studio.cpp", "studio_virtualmodel.cpp", "studiobyteswap.cpp"))
        prepare.assert_called_once_with(self.root, {"datacache": files}, ())
        for archive in archives:
            self.assertEqual((src / archive).read_text(), archive.stem)

    def test_reject_cached_datacache_object(self):
        (self.release / "mdlcache.obj").touch()
        with patch.object(probe, "prepare", return_value=self.src), self.assertRaisesRegex(ValueError, "empty"):
            prepare_fresh(self.root, self.deps)

    def test_missing_archive_stops_before_build(self):
        with patch.object(probe, "prepare", return_value=self.src), self.assertRaises(FileNotFoundError):
            prepare_fresh(self.root, self.deps)


class MapFieldsTest(unittest.TestCase):
    def test_only_name_pointer_is_compared_separately(self):
        image = bytearray(range(40))
        expected = map_fields(image, 8)
        for offset in range(24):
            with self.subTest(offset=offset):
                changed = image.copy()
                changed[8 + offset] ^= 1
                self.assertEqual(map_fields(changed, 8) == expected, 8 <= offset < 12)

    def test_reject_truncated_record(self):
        with self.assertRaisesRegex(ValueError, "Truncated datamap"):
            map_fields(bytes(27), 4)


class ReferencesTest(unittest.TestCase):
    def setUp(self):
        self.classes = ("mstudio_modelvertexdata_t", "mstudio_meshvertexdata_t", "mstudioboneweight_t")
        self.refs = Counter({(name, 0): 2 for name in self.classes})
        self.refs.update((name, field) for name in self.classes for field in (4, 12))
        self.names = Counter(self.classes)
        self.embedded = Counter((name, 0) for name in self.classes)

    def test_reference_distribution(self):
        check_references(self.classes, self.refs, self.names, self.embedded)

    def test_same_totals_with_wrong_targets(self):
        first, second = self.classes[:2]
        for counts, old, new, error in (
                (self.refs, (first, 4), (first, 12), "field"),
                (self.refs, (first, 0), (second, 0), "class"),
                (self.names, first, second, "name operand"),
                (self.embedded, (first, 0), (second, 0), "embedded")):
            with self.subTest(error=error):
                counts[old] -= 1
                counts[new] += 1
                with self.assertRaisesRegex(ValueError, error):
                    check_references(self.classes, self.refs, self.names, self.embedded)
                counts[old] += 1
                counts[new] -= 1
