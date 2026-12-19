"""After generation, exercise native save and map operations against the paired engine."""
import argparse
import os
import re
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
API = HERE.parent / 'openee64/api'
ENGINE = Path(os.environ['OPENEE64']).resolve()
GAME = ENGINE / 'src/Empire Earth'
ADAPTERS = ('setup_get_start_epoch', 'setup_get_variant', 'map_types_add', 'unit_board',
             'unit_set_yaw', 'transform_orient', 'building_level_ground', 'building_keeps_ground',
             'mesh_set_z', 'mesh_compute_normal', 'mesh_compute_shorelines',
             'unit_type_get_no_slope_rule', 'unit_type_set_no_slope_rule')


def body(file, head):
    text = file.read_text(encoding='latin-1')
    i = text.index(head)
    return text[i:text.index('\n}', i) + 2] + '\n'


def fixture(work):
    goals = GAME / 'Units/EEUGBuildRepair.cpp'
    repair = body(goals, 'long EEUGBuildRepair::RepairPointers(')
    assert 'if (USavedID(this->mTarget) != -1)' in repair and 'else\n        this->mTarget = NULL;' in repair
    assert 'EEUGBuildRepair::Save(' not in (ENGINE / 'src/Art of Conquest/Empire Earth/Units/EEUGBuildRepair.cpp').read_text()
    (work / 'stock.inc').write_text(
        body(goals, 'long EEUGBuildRepair::Save(')
        + body(GAME / 'Units/EEComplexUnit.cpp', 'long EEComplexUnit::LoadCargo(')
        + body(ENGINE / 'src/Low-Level Engine/Graphics Engine/GETransformation.cpp',
               'void GETransformation::SetOrientationYPR(float'))
    missing = (API / 'gen/missing.h').read_text(encoding='latin-1')
    for name in ADAPTERS:
        assert f'openee64_missing("{name}"' not in missing
    source = (API / 'random_map.cpp').read_text()
    generated = API / 'gen/game_api.h'
    retail = HERE.parent / 'dll/game/api'
    values = (retail / 'gen/unit_type.c').read_text(encoding='latin-1')
    checks = ''
    for name in ('farm', 'granary', 'granary_improved', 'camera_marker'):
        key = 'value_unit_type_type_' + name
        ids = re.findall(rf'\b{key} = (\d+);', values)
        assert len(ids) >= 2 and len(set(ids)) == 1
        checks += f'constexpr int {key} = {ids[0]};\n'
    adapters = source[source.index('extern "C" int building_keeps_ground('):source.index('extern "C" int setup_get_start_epoch(')]
    (work / 'ground.inc').write_text(
        checks + body(retail / 'random_map.c', 'internal inline int building_keeps_ground(').replace(
            'internal inline int building_keeps_ground', 'int retail_keeps_ground')
        + adapters + body(generated, 'int building_level_ground(ee_map *map,'))
    placement = 'Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp'
    for src in (ENGINE / 'src', ENGINE / 'src/Art of Conquest'):
        assert '!theClass->mBuildsOnElevation && !theMap->IsTileFlat(inX, inY)' in (src / placement).read_text()
    lines = (API / 'gen/unit_type.cpp').read_text().splitlines()
    slope = [line for line in lines if re.search(r'unit_type_(get|set)_no_slope_rule\(', line)]
    assert len(slope) == 2
    (work / 'slope.inc').write_text(
        '\n'.join(slope) + '\n' + body(API / 'ai_managers.cpp', 'extern "C" int native_economy_aoc(')
        + body(HERE.parent / 'dll/engine/type_fixes.c', 'internal void type_fixes_step('))
    (work / 'registration.inc').write_text(body(HERE.parent / 'dll/engine/mapgen.c', 'internal void mapgen_types_add('))
    start = source.index('extern "C" int setup_get_start_epoch(')
    (work / 'native.inc').write_text(source[start:source.index('// over: EERandomMap::CreateRandomMap', start)])
    subprocess.run(['clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', work, '-I', ENGINE / 'include', '-I', API.parent,
                    HERE / 'simulation.cpp', '-o', work / 'test'], check=True)
    subprocess.run([work / 'test'], check=True)


def check_target():
    # Match the pre-optimization stage of the strict pre-link check for the affected units.
    sys.path.insert(0, str(ENGINE / 'tools'))
    import ee
    import xbuild
    ee.set_game('ee')
    target = xbuild.Target('macos-arm64')
    third = ENGINE / 'src/ThirdParty'
    inc = [xbuild.COMPAT, ENGINE / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
           *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    plat = xbuild.posix_module(target, target.out / 'game', API.parent, inc, ['-O1'])
    calls, definitions = set(), set()
    for src in (API.parent / 'ageofai.c', API / 'random_map.cpp', API / 'gen/unit_type.cpp'):
        text = subprocess.check_output([*plat.head(src, 'exe', ()), '-g0', '-S', '-emit-llvm', '-Xclang',
                                        '-disable-llvm-passes', '-o', '-', src], text=True, cwd=ENGINE)
        definitions.update(re.findall(r'^define [^\n@]*@(\w+)\(', text, re.M))
        if src.suffix == '.c':
            calls.update(re.findall(r'\b(?:call|invoke) [^\n@]*@(\w+)\(', text))
    assert {'patch_build_condition', 'patch_build_replaced', 'native_economy_aoc'} <= calls
    assert calls.isdisjoint({'build_goal_get_0x3c', 'build_goal_set_0x3c', 'build_goal_save', 'patch_build_save'})
    assert set(ADAPTERS) <= calls & definitions, set(ADAPTERS) - (calls & definitions)
    print('PASS scoped arm64 IR for map calls, slope access and build-retry wiring')


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--check-target', action='store_true')
args = parser.parse_args()
with tempfile.TemporaryDirectory() as folder:
    fixture(Path(folder))
if args.check_target:
    check_target()
