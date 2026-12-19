"""Verify direct call paths using generated Age of AI C and an existing arm64 host's entry IR."""
import os
from pathlib import Path
import re
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
engine = Path(os.environ['OPENEE64']).resolve()
target = os.environ['OPENEE64_TARGET']
assert target == 'macos-arm64'
sys.path.insert(0, str(engine / 'tools'))
import ee
import xbuild


def calls(lines):
    """Pairs from pre-optimization IR. Direct references only, including exceptional exits."""
    for line in lines:
        if line.startswith('define '):
            caller = line.split('@', 1)[1].split('(', 1)[0].strip('"')
        elif '@' in line and ('call ' in line or 'invoke ' in line):
            match = re.search(r'\b(?:call|invoke)\b.*?@([\w.$]+)\(', line)
            if match:
                yield caller, match[1]


ee.set_game('ee')
t = xbuild.Target(target)
game = t.out / 'game'
folder = root / 'openee64'
third = engine / 'src/ThirdParty'
inc = [xbuild.COMPAT, engine / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
       *[engine / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
plat = xbuild.posix_module(t, game, folder, inc, ['-O1'])
src = folder / 'ageofai.c'
ir = subprocess.check_output([*plat.head(src, 'exe', ()), '-gline-tables-only', '-S', '-emit-llvm',
                              '-Xclang', '-disable-llvm-passes', '-o', '-', src], text=True, cwd=engine)
edges = set(calls(ir.splitlines()))
for owner, hooks in {
    'cz_install': ['patch_citizens_wanted'],
    'attack_install': ['patch_unit_node_free', 'patch_unit_release', 'patch_repair_goal'],
    'landing_install': ['patch_goalset_ask', 'patch_goalset_read'],
    'aim_install': ['patch_attack_alert'],
}.items():
    assert ('install', owner) in edges, owner
    for hook in hooks:
        assert {caller for caller, name in edges if name == hook} == {owner}, hook
assert ('hook_cit_wanted', 'unit_mgr_citizens_wanted') in edges
assert ('unit_goal', 'unit_assign_goal') in edges
assert {owner for owner, name in edges if name == 'target_skip_add'} == {'groupmove_install', 'spoils_install'}
assert ('target_skip_add', 'patch_target_ok') in edges
assert ('hook_repair_goal', 'unit_assign_goal') in edges
assert ('hook_repair_goal', 'native_discard_repair_goal') in edges

# Preserve both installers where land and ship movement share one engine entry.
rows = (root / 'scripts/build/openee64/marks.tsv').read_text().splitlines()
for target_name, suffix in [('Accelerate', 'speed_step'), ('TurnToward', 'turn_towards')]:
    installers = {row.split('\t')[0] for row in rows if '\tEEPhysicsModel::' + target_name + '\t' in row}
    assert {'patch_land_' + suffix, 'patch_ship_' + suffix} <= installers
    for hook in installers:
        assert any(name == hook for _, name in edges), hook

# Match the actual decorated targets, distinguishing a call to the overridable
# entry from a direct call to $base which would bypass the mod.
labels = dict(re.findall(r'#define AGE_NEXT_(\w+) "(.+?)\$next"', (folder / 'api/gen/next.h').read_text()))
host = []
for unit in ['AI_Thread__EECPUnitManager', 'AI_Thread__EECPCivilizationManager',
             'AI_Thread__EECPResourceManager', 'Units__EEUnit', 'User_Interface_Thread__EEFOFindNewTargetNearOldTarget']:
    with (game / 'obj' / ('Empire_Earth__' + unit + '.cpp.entry.ll')).open() as stream:
        host.extend(calls(stream))
assert sum(name == labels['target_ok'] for _, name in host) == 4
assert not any(name == labels['target_ok'] + '$base' for _, name in host)
civilization = '_ZN23EECPCivilizationManager6UpdateEm'
opening = (civilization, labels['citizens_wanted'])
update = (civilization, labels['citizen_update'])
assert (civilization, labels['repair_goal']) in host
assert host.count((labels['repair_goal'] + '$base', labels['goalset_read'])) == 1
assert host.index(opening) < host.index(update)
assert (labels['citizen_update'] + '$base', labels['citizens_wanted']) in host
assert (labels['attack_hit'] + '$base', labels['attack_alert']) in host
assert ('_ZN6EEUnit8FreeNodeEv', labels['unit_node_free']) in host
assert sum(caller.startswith('_ZN19EECPResourceManager14FerryGatherers') and name == labels['goalset_read']
           for caller, name in host) == 4
print('PASS direct C installer ownership, shared movement rows and host entry calls')
