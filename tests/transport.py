"""After native generation, run python -IB tests/transport.py with OPENEE64 set."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()


def section(path, start, stop):
    text = path.read_text(encoding='latin-1')
    i = text.index(start)
    return text[i:text.index(stop, i)]


# A shared retail address does not identify a native class. Check the actual landing
# subgroup methods, their source units, and the override marks together.
tables = ROOT / 'scripts/build/openee64'


def rows(file, prefix):
    for line in (tables / file).read_text().splitlines():
        if line.startswith(prefix):
            yield line.split('\t')


names = {key: (target, path) for _, key, target, path in rows('names.tsv', 'function\t')}
marks = {(row[1], row[3]) for row in rows('marks.tsv', 'patch_asg_')}
for hook, cls, method in [('sea_transport_update', 'EECPASGSeaTransport', 'Update'),
                          ('sea_update', 'EECPASGSea', 'Update'), ('air_update', 'EECPASGAir', 'Update'),
                          ('air_give_goal', 'EECPASGAir', 'GiveGoal')]:
    target, source = names['EECPAttackSubGroup.' + hook]
    assert target == cls + '::' + method and (target, source) in marks
    assert target + '(' in (ENGINE / source).read_text(encoding='latin-1')


with tempfile.TemporaryDirectory() as folder:
    work = Path(folder)
    landing = ROOT / 'dll/ai/landing.c'
    terrain = section(ENGINE / 'include/ee/EEMap.h', 'enum EETerrainType {', '\n};') + '\n};\n'
    dock = section(ROOT / 'openee64/api/map.cpp', 'extern "C" int dock_shore_ok(', 'extern "C" ee_grid_cell')
    space = section(ROOT / 'openee64/api/map.cpp', 'extern "C" int space_dock_ok(', 'extern "C" void tile_change_kind(')
    (work / 'docks.inc').write_text(terrain + dock + space)
    (work / 'filters.inc').write_text(section(landing, 'internal int ld_transport_slot(', 'internal void ld_fu_watch('))
    (work / 'adapters.inc').write_text(section(ROOT / 'openee64/api/unit.cpp', '// over: EECPPersonnel::UnloadTransport',
                                              '// over: EEBuildWallGhosts'))
    sources = section(landing, 'enum { LD_FU_SUBGROUP', 'internal void ld_fu_native(')
    watch = section(landing, 'internal struct ld_fu {', 'internal void ld_fu_check(')
    dispatch = section(landing, 'internal void ld_fu_watch(', '#else')
    (work / 'watch.inc').write_text(sources + watch + dispatch + '#endif\n')
    (work / 'retry.inc').write_text(section(landing, 'internal unsigned g_ld_retry_refused;', "// the game's idle-transport"))
    (work / 'destination.inc').write_text(section(ROOT / 'openee64/api/goal.cpp', 'extern "C" int goal_get_unload_x(',
                                                 'extern "C" int goal_get_water2_x('))
    (work / 'ferry.inc').write_text(section(ENGINE / 'src/Empire Earth/AI Thread/EECPResourceManager.cpp',
                                           'bool EECPResourceManager::FerryGatherers(', '// The container tile'))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', work, '-I', ENGINE / 'include', '-I', ROOT / 'openee64',
                    ROOT / 'tests/transport.cpp', '-o', work / 'fixture'], check=True)
    subprocess.run([work / 'fixture'], check=True)
