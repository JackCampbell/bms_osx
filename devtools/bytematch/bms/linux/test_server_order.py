"""Check the Scout game server link against its project source list."""
from pathlib import Path, PureWindowsPath
import re
import subprocess
import unittest


HERE = Path(__file__).resolve().parent
SERVER = HERE.parents[3] / 'game/server'
GAME = 'server_linux32_bms.mak'


class ServerOrderTests(unittest.TestCase):
    def setUp(self):
        files = re.findall(r'^\s*\$File\s+"([^"]+\.cpp)"', (SERVER / 'server_bms.vpc').read_text(), re.M)
        self.project = ['obj/' + PureWindowsPath(f).stem + '.o' for f in files]
        self.project.insert(self.project.index('obj/studio.o') + 1, 'obj/memoverride.o')

    def expand(self, objects, project=GAME, nonpic=0):
        makefile = f"""OBJ_DIR := obj
OBJS := {' '.join(objects)}
SO_File := obj/server.so
BMS_MAK := {project}
BMS_NONPIC := {nonpic}
include {HERE}/tu_flags.mk
show:
\t@echo $(OBJS)
"""
        return subprocess.run(['make', '-f', '-', 'show'], cwd=SERVER, input=makefile,
                              capture_output=True, text=True)

    def test_project_order(self):
        result = self.expand(sorted(self.project))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.split(), self.project)

    def test_mismatched_manifest(self):
        for objects in (self.project[1:], self.project + ['obj/other.o'], self.project + self.project[:1]):
            result = self.expand(objects)
            self.assertNotEqual(result.returncode, 0)

    def test_other_builds_keep_their_order(self):
        objects = ['obj/z.o', 'obj/a.o']
        for project, nonpic in [('server_linux32_srv_bms.mak', 0), ('client_linux32_bms.mak', 0), (GAME, 1)]:
            result = self.expand(objects, project, nonpic)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stdout.split(), objects)


if __name__ == '__main__':
    unittest.main()
