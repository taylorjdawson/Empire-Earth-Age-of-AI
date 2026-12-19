"""Offline diplomacy and simulation checks with the paired arm64 host."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
API = ROOT / 'openee64/api'
ENGINE = Path(os.environ['OPENEE64']).resolve()
SRC = ENGINE / 'src/Empire Earth'


def body(text, start):
    i = text.index(start)
    return text[i:text.index('\n}', i) + 2] + '\n'


def fixture(work):
    bindings = (API / 'gen/game_api.h').read_text(encoding='latin-1').splitlines()
    prefixes = ('int player_get_index(', 'int player_get_stance(', 'void player_set_stance(', 'void game_set_stance(',
                'int player_allied_both(', 'typedef int (__thiscall *player_allied_both_fn)',
                'typedef void (__thiscall *world_set_stance_fn)', 'int patch_set_stance(', 'int patch_allied_both(')
    declarations = [line for line in bindings if line.startswith(prefixes)]
    assert len(declarations) == len(prefixes), declarations
    (work / 'declarations.inc').write_text('\n'.join(declarations) + '\n')
    for file, start in [('neutral', '// over: EEWorld::SetDiplomaticStance'),
                        ('simulation_state', '// over: EEFindShotLocation')]:
        source = (API / (file + '.cpp')).read_text()
        (work / (file + '.inc')).write_text(source[source.index(start):])
    host = (SRC / 'Empire Earth/EEGameOptions.cpp').read_text()
    menu = (SRC / 'Empire Earth/EEGameOptionChoices.cpp').read_text()
    world = (SRC / 'Empire Earth/EEWorld.cpp').read_text()
    allies = (SRC / 'Map/EEMap.cpp').read_text()
    sectors = (SRC / 'AI Thread/EEAIContinentManager.cpp').read_text()
    grid = body(sectors, 'void EEAIContinentManager::CreatePathSectors(')
    (work / 'sectors.inc').write_text(
        body(sectors, 'bool EEUseGiganticPathSectors(').replace('EEUseGiganticPathSectors', 'stockSectorClass')
        + 'static bool region(long theSize, long sector, long size) { long theSectorSize = 7, gEEAIRegionSize = 0;\n'
        + grid[grid.index('    if (theSize <= 0x2a)'):grid.index('    EEAIPathSectorMachine* theStorage')]
        + '    return theSectorSize == sector && gEEAIRegionSize == size;\n}\n')
    (work / 'host.inc').write_text(
        body(host, 'void EEGameOptions::GetMapDimensions(') + body(menu, 'static long EENextUnitLimit(')
        + body(menu, 'bool EEFindDisplayedGameOptionChoice(')
        + body(world, 'void EEWorld::SetDiplomaticStance(').replace('::SetDiplomaticStance', '::stockStance')
        + body(allies, 'bool EEPlayer::IsAlliedWith(').replace('::IsAlliedWith', '::stockAllied'))
    strings = (API.parent / 'Strings/0409.txt').read_text()
    assert strings.splitlines()[1:] == ['ageofai_map_size_' + size.lower() + ' = ' + size
                                       for size in ('Enormous', 'Colossal', 'Titanic')]
    flags = ['-g', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-I', work,
             '-I', API.parent, '-I', ROOT / 'dll', '-I', ENGINE / 'include']
    subprocess.run(['clang', '-std=c11', *flags, '-c', HERE / 'neutral_state.c',
                    '-o', work / 'hooks.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, HERE / 'neutral_state.cpp', work / 'hooks.o',
                    '-o', work / 'test'], check=True)
    subprocess.run([work / 'test'], check=True)


def check_target():
    sys.path[:0] = [str(ENGINE / 'tools'), str(ROOT / 'scripts/build')]
    import ee
    import openee64_check
    import override_texts
    import xbuild
    ee.set_game('ee')
    target = xbuild.Target('macos-arm64')
    third = ENGINE / 'src/ThirdParty'
    inc = [xbuild.COMPAT, ENGINE / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
           *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    plat = xbuild.posix_module(target, target.out / 'game', API.parent, inc, ['-O1'])
    texts = {}
    for src in (API.parent / 'ageofai.c', API / 'neutral.cpp', API / 'simulation_state.cpp', API / 'setup.cpp'):
        texts[src.relative_to(API.parent).as_posix()] = subprocess.check_output(
            [*plat.head(src, 'exe', ()), '-g0', '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes',
             '-o', '-', src], text=True, cwd=ENGINE)
    overrides, labels, conflicts, calls, external = openee64_check.inspect_ir(texts, plat)
    override_texts.use_itanium()
    missing = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
    assert not missing, missing
    assert overrides == labels and not conflicts, (overrides ^ labels, conflicts)
    for tag in ('stance', 'allied', 'teams', 'add_team', 'passable', 'gate_enemies', 'gate_passer',
                'healable', 'heal_work', 'shot', 'missile', 'reload', 'marker_cap', 'game_text', 'sector_choice'):
        prefix = '#define AGE_NEXT_' + tag + ' "'
        name = (API / 'gen/next.h').read_text().split(prefix)[1].split('$next"')[0]
        assert name in overrides, tag
    expected = {
        'patch_set_stance': {'neutral_install'}, 'patch_allied_both': {'neutral_install'},
        'native_neutral_scans': {'neutral_install'}, 'player_allied_both': {'cmd_neutral'},
        'native_reload': {'reload_install'}, 'unit_aim': {'hook_aim', 'hook_missile_aim'},
        'patch_aim': {'aim_install'}, 'patch_missile_aim': {'aim_install'},
        'native_limit_steps': {'pop_limit_install'}, 'native_map_size': {'map_sizes_install'},
        'native_map_tiles': {'map_scale_tiles'}, 'native_game_strings': {'game_strings_install'},
        'patch_order_marks_all': {'groupmove_install'},
    }
    for name, callers in expected.items():
        assert callers <= calls.get(name, set()), (name, callers, calls.get(name))
    assert not external.intersection(expected), external.intersection(expected)
    replaced = {'patch_reload_stores', 'patch_reload_wait', 'patch_limit_steps', 'patch_map_scales',
                'patch_resource_string', 'patch_gate_scans', 'patch_healable', 'patch_heal_work',
                'patch_lets_pass', 'patch_teams_build', 'patch_team_refit', 'heal_goal_work'}
    assert not replaced.intersection(calls), replaced.intersection(calls)
    print('PASS arm64 target callers and 15 paired override chains')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as path:
        fixture(Path(path))
    if args.check_target:
        check_target()
