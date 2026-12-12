"""Check the Scout game server link against its project source list."""
from pathlib import Path, PureWindowsPath
import re
import subprocess
import unittest


HERE = Path(__file__).resolve().parent
SERVER = HERE.parents[3] / 'game/server'
GAME = 'server_linux32_bms.mak'
SERVER_OBJECT_FLAGS = {
    'obj/activitylist.o': '--param large-unit-insns=11260',
    'obj/ai_activity.o': '--param large-unit-insns=9890',
    'obj/ai_behavior_actbusy.o': '--param large-unit-insns=15218',
    'obj/basecombatweapon_shared.o': '--param large-unit-insns=9909',
    'obj/func_movelinear.o': '-DBMS_SCOUT_MOVELINEAR',
    'obj/func_tank.o': '--param inline-unit-growth=28 --param large-unit-insns=14496 -DBMS_SCOUT_FUNC_TANK',
    'obj/nav_area.o': '--param large-unit-insns=19397',
    'obj/nav_file.o': '-DBMS_SCOUT_NAV_FILE',
    'obj/nav_generate.o': ('--param inline-unit-growth=28 --param large-unit-insns=13312 '
                           '--param max-inline-insns-single=225 -DBMS_SCOUT_NAV_GENERATE'),
    'obj/physics.o': ('--param inline-unit-growth=28 --param large-unit-insns=13435 '
                      '--param max-inline-insns-single=190 '
                      '-fdisable-tree-profile_estimate=_ZN15CCollisionEvent11FrameUpdateEv '
                      '-fdisable-tree-ivopts=_ZN15CCollisionEvent11FrameUpdateEv '
                      '-DBMS_SCOUT_PHYSICS'),
    'obj/physics_main_shared.o': '--param inline-unit-growth=29 --param large-unit-insns=12526',
    'obj/props.o': '--param inline-unit-growth=29 --param large-unit-insns=23382',
    'obj/proto_sniper.o': '--param large-unit-insns=9887',
    'obj/trains.o': '--param inline-unit-growth=28 --param large-unit-insns=9855',
    'obj/vehicle_baseserver.o': ('--param large-function-insns=350 --param large-function-growth=100 '
                                 '--param inline-unit-growth=28 --param large-unit-insns=10046'),
}


class ServerOrderTests(unittest.TestCase):
    def setUp(self):
        files = re.findall(r'^\s*\$File\s+"([^"]+\.cpp)"', (SERVER / 'server_bms.vpc').read_text(), re.M)
        self.project = ['obj/' + PureWindowsPath(f).stem + '.o' for f in files]
        self.project.insert(self.project.index('obj/studio.o') + 1, 'obj/memoverride.o')

    def expand(self, objects, project=GAME, nonpic=0, targets=()):
        makefile = f"""OBJ_DIR := obj
SRCROOT := {HERE.parents[3]}
OBJS := {' '.join(objects)}
SO_File := obj/server.so
LIB_File := obj/tier1.a
BMS_MAK := {project}
BMS_NONPIC := {nonpic}
COMPILE_FILE = @echo $@ $(GCC_ExtraCompilerFlags)
$(BMS_MAK) /tu_flags.mk: ;
$(OBJS):
\t$(COMPILE_FILE)
include {HERE}/tu_flags.mk
show:
\t@echo $(OBJS)
show-defines:
\t@echo $(DEFINES)
"""
        cwd = HERE.parents[3] / 'tier1' if project.startswith('tier1_') else SERVER
        return subprocess.run(['make', '-f', '-', 'GCC_ExtraCompilerFlags=-fPIC', *(targets or ['show'])],
                              cwd=cwd, input=makefile, capture_output=True, text=True)

    def test_project_order(self):
        result = self.expand(sorted(self.project))
        self.assertEqual(result.returncode, 0, result.stderr)
        expected = self.project.copy()
        expected.insert(expected.index('obj/achievement_saverestore.o'), 'obj/achievements_hlx.o')
        expected.insert(expected.index('obj/weapon_proficiency.o'), 'obj/weapon_parse.o')
        self.assertEqual(result.stdout.split(), expected)

    def test_mismatched_manifest(self):
        for objects in (self.project[1:], self.project + ['obj/other.o'], self.project + self.project[:1],
                        self.project + ['obj/achievements_hlx.o'], self.project + ['obj/weapon_parse.o']):
            result = self.expand(objects)
            self.assertNotEqual(result.returncode, 0)

    def test_game_server_declarations(self):
        for project, nonpic, expected in [
                (GAME, 0, '-DBMS_SCOUT_GAME_SERVER'),
                (GAME, 1, ''),
                ('server_linux32_srv_bms.mak', 0, ''),
                ('client_linux32_bms.mak', 0, '')]:
            with self.subTest(project=project, nonpic=nonpic):
                result = self.expand(self.project, project, nonpic, targets=['show-defines'])
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertEqual(result.stdout.strip(), expected)

    def test_other_builds_keep_their_order_and_inlining(self):
        objects = ['obj/z.o', 'obj/a.o', *SERVER_OBJECT_FLAGS]
        for project, nonpic in [('server_linux32_srv_bms.mak', 0), ('client_linux32_bms.mak', 0), (GAME, 1)]:
            with self.subTest(project=project, nonpic=nonpic):
                result = self.expand(objects, project, nonpic, targets=['show', *SERVER_OBJECT_FLAGS])
                self.assertEqual(result.returncode, 0, result.stderr)
                order, *flags = result.stdout.splitlines()
                self.assertEqual(order.split(), objects)
                self.assertEqual(flags, [f'{obj} -fPIC' for obj in SERVER_OBJECT_FLAGS])

    def test_only_pic_tier1_splits_the_pools(self):
        objects = ['obj/stringpool.o', 'obj/strtools.o']
        for project, nonpic, extra in [('tier1_linux32.mak', 0, ['obj/countedstringpool.o']),
                                       ('tier1_linux32.mak', 1, []), ('tier1_linux32_srv.mak', 0, [])]:
            result = self.expand(objects, project, nonpic)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stdout.split(), objects + extra)

    def test_only_pic_particles_uses_scout_order_and_allocator(self):
        objects = ['obj/particles.o', 'obj/particle_sort.o']
        for project, nonpic, extra in [('particles_linux32.mak', 0, ' -DBMS_SCOUT_PARTICLES'),
                                       ('particles_linux32.mak', 1, ''),
                                       ('particles_linux32_srv.mak', 0, '')]:
            with self.subTest(project=project, nonpic=nonpic):
                result = self.expand(objects, project, nonpic, targets=objects)
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertEqual(result.stdout.splitlines(),
                                 ['obj/particles.o -fPIC' + extra, 'obj/particle_sort.o -fPIC'])

    def test_flags_stay_on_their_own_objects(self):
        cases = [
            (GAME, self.project, {
                **SERVER_OBJECT_FLAGS,
                'obj/achievements_hlx.o': '-UHL2_DLL',
                'obj/weapon_parse.o': '',
                'obj/ai_allymanager.o': '-DBMS_SCOUT_ALLY_BEHAVIORS',
                'obj/npc_sentry_ceiling.o': '-DBMS_SCOUT_SENTRY_CEILING',
                'obj/achievementmgr.o': '',
            }),
            ('tier1_linux32.mak', ['obj/stringpool.o', 'obj/strtools.o'], {
                'obj/stringpool.o': '-DBMS_SCOUT_STRING_POOL_ONLY',
                'obj/countedstringpool.o': '-DBMS_SCOUT_COUNTED_POOL_ONLY',
                'obj/strtools.o': '',
            }),
        ]
        for project, objects, flags in cases:
            result = self.expand(objects, project, targets=flags)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stdout.splitlines(),
                             [f'{obj} -fPIC {flag}'.rstrip() for obj, flag in flags.items()])


if __name__ == '__main__':
    unittest.main()
