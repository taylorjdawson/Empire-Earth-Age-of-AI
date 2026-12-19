"""After gen_openee64.py, test the native entry points without loading the game."""
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
API = ROOT / 'openee64/api'
TARGET = os.environ['OPENEE64_TARGET']
assert TARGET == 'macos-arm64'
marks = json.loads((ENGINE / f'build/xbuild/{TARGET}/game/overridable.json').read_text())
labels = dict(re.findall(r'#define AGE_NEXT_(\w+) "(.+?)\$next"', (API / 'gen/next.h').read_text()))
generated = (API / 'gen/left_out.cpp').read_text()
owners = {
    'patch_citizens_wanted': [('citizen_update', 'EECPUnitManager::Update', 'ai'),
                              ('citizens_wanted', 'EECPUnitManager::GetWantedCitizens', 'ai')],
    'patch_repair_goal': [('repair_goal', 'EECPCivilizationManager::RepairBuildings', 'ai')],
    'patch_goalset_read': [('goalset_read', 'EEComplexUnit::SetGoal', 'simulation')],
    'patch_unit_node_free': [('unit_node_free', 'RTSUnit::FreeNode', 'simulation')],
    'patch_attack_alert': [('attack_hit', 'EEUnit::TakeHit', 'simulation'),
                           ('attack_alert', 'RTSMiniMap::Ping', 'presentation')],
}
rows = (ROOT / 'scripts/build/openee64/marks.tsv').read_text().splitlines()
for installer, chain in owners.items():
    assert installer + '(' not in generated
    entries = [row.split('\t')[1] for row in rows if row.startswith(installer + '\t')]
    assert sorted(entries) == sorted(target for _, target, _ in chain)
    for key, target, kind in chain:
        assert [m['kind'] for m in marks if m['name'] == labels[key]] == [kind], target


def section(path, start, stop='\n}'):
    text = path.read_text(encoding='latin-1')
    first = text.index(start)
    return text[first:text.index(stop, first) + len(stop)] + '\n'


with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    unit = ENGINE / 'src/RTS Engine/Units/RTSUnit.cpp'
    complex_unit = ENGINE / 'src/Empire Earth/Units/EEComplexUnit.cpp'
    (tmp / 'host.inc').write_text(section(unit, 'void RTSUnit::Unlink()') +
                                  section(unit, 'void RTSUnit::FreeNode()') +
                                  section(complex_unit, 'void EEComplexUnit::SetGoal('))
    (tmp / 'adapters.inc').write_text(
        section(API / 'ai_managers.cpp', '// over: EECPUnitManager::Update',
                'sNext_citizens_wanted(layer::obj<EECPUnitManager>(o)));\n}') +
        section(API / 'unit.cpp', 'extern "C" void unit_assign_goal(') +
        section(API / 'goal.cpp', 'extern "C" int goal_is_build(') +
        section(API / 'goal.cpp', 'extern "C" ee_unit *goal_get_building(') +
        section(API / 'unit.cpp', '// over: EECPCivilizationManager::RepairBuildings', 'sNext_attack_alert(this, inPoint);\n}'))
    (tmp / 'citizen.c').write_text('''#define internal
#define __thiscall
typedef struct ee_unit_mgr ee_unit_mgr;
typedef struct ee_player ee_player;
int unit_mgr_citizens_wanted(ee_unit_mgr*);
ee_player* unit_mgr_get_player(const ee_unit_mgr*);
int is_vanilla(ee_player*);
int unit_mgr_citizens(ee_unit_mgr*);
''' + section(ROOT / 'dll/ai/citizens.c', 'internal int __thiscall hook_cit_wanted('))
    for edition in ('Empire Earth', 'Art of Conquest/Empire Earth'):
        manager = ENGINE / 'src' / edition / 'AI Thread/EECPCivilizationManager.cpp'
        repair = section(manager, 'void EECPCivilizationManager::RepairBuildings(')
        assert repair.count('->SetGoal(') == 1
        assert 'theRepairer->SetGoal(new EEUGBuildRepair(this->mPlayer, theTarget, true), 1, 0);' in repair
    attack = ROOT / 'dll/ai/attack.c'
    (tmp / 'repair.inc').write_text(
        section(ROOT / 'dll/game/api/player.c', '#define FOR_PLAYER_UNITS', 'u##_k_++)') +
        section(attack, 'internal int repair_walker(') +
        section(attack, 'internal void __thiscall hook_repair_goal('))
    flags = ['-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
             '-I', tmp, '-I', ENGINE / 'include', '-I', ROOT / 'openee64']
    subprocess.run(['clang', '-std=c11', *flags, '-c', tmp / 'citizen.c', '-o', tmp / 'citizen.o'], check=True)
    subprocess.run(['clang', '-std=c11', *flags, '-c', ROOT / 'tests/repair_goal.c', '-o', tmp / 'repair.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, ROOT / 'tests/override_audit.cpp', tmp / 'citizen.o', tmp / 'repair.o', '-o', tmp / 'test'], check=True)
    subprocess.run([tmp / 'test'], check=True)
print('Five installers, seven marked labels and native behavior passed')
