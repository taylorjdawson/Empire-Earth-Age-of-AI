"""Offline simulation, selection, ghost-preview and menu tests with the paired arm64 bindings."""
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


def through(text, start, last):
    i = text.index(start)
    return text[i:text.index('\n}', text.index(last, i)) + 2] + '\n'


def fixture(work):
    bindings = (API / 'gen/game_api.h').read_text(encoding='latin-1').splitlines()
    prefixes = ('uint16_t herd_get_area(', 'void herd_set_area(', 'unsigned unit_area(',
                'void ui_action_queue_own(', 'void player_unselect_all(', 'int patch_order_discard(',
                'typedef void (__thiscall *player_unselect_all_fn)', 'int patch_cp_is_human(',
                'typedef char (__thiscall *player_computer_is_human_fn)')
    declarations = [line for line in bindings if line.startswith(prefixes)]
    assert len(declarations) == len(prefixes), declarations
    (work / 'declarations.inc').write_text('\n'.join(declarations) + '\n')
    god = (ROOT / 'dll/engine/godmode.c').read_text(encoding='latin-1')
    powers = (ROOT / 'dll/engine/civ_powers.c').read_text(encoding='latin-1')
    (work / 'policy.inc').write_text(
        body(god, 'internal void __thiscall hook_order_discard(')
        + body(god, 'internal char __thiscall hook_cp_is_human(')
        + powers[powers.index('#define CP_FIRST'):powers.index('internal char __thiscall cp_hook_has')]
        + powers[powers.index('internal void civ_powers_new_game'):powers.index('internal void civ_powers_install')])
    unit = (API / 'unit.cpp').read_text()
    player = (API / 'player.cpp').read_text()
    ui = (API / 'ui.cpp').read_text()
    messages = (API / 'messages.cpp').read_text()
    stock = (SRC / 'User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp').read_text()
    (work / 'unit.inc').write_text(
        body(stock, 'void EEPlaceWallLink(').replace('EEPlaceWallLink', 'stockLink')
        + unit[unit.index('// over: EEHerd::Update'):unit.index('#include "lle/GEPolygonArray.h"')]
        + through(unit, '// over: EEPlaceWallLink', 'void EEPlaceWallLink('))
    (work / 'player.inc').write_text(
        player[player.index('extern "C" bool (*sNext_build_settlement_for)'):player.index('// his hook_place_building')]
        + player[player.index('// over: EESelectClickedUnit'):player.index('extern "C" void ui_panel_again(')]
        + through(player, '// Civ powers live', 'unsigned native_remove_attributes('))
    (work / 'input.inc').write_text(through(messages, '// over: EEServer::ProcessLocalUserInput', 'uint8_t msg_get_kind('))
    (work / 'ui.inc').write_text(through(ui, '// over: EEUIFScenarioEditor::DrawBackground', 'long EEUIESPERandomMap::ProcessEvent('))
    flags = ['-g', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-I', work,
             '-I', API.parent, '-I', ROOT / 'dll', '-I', ENGINE / 'include']
    subprocess.run(['clang', '-std=c11', *flags, '-c', HERE / 'simulation_state.c', '-o', work / 'hooks.o'], check=True)
    subprocess.run(['clang++', '-std=c++17', *flags, HERE / 'simulation_state.cpp', work / 'hooks.o',
                    '-o', work / 'test'], check=True)
    subprocess.run([work / 'test'], check=True)


def check_target():
    sys.path[:0] = [str(ENGINE / 'tools'), str(ROOT / 'scripts/build')]
    import ee
    import openee64_check
    import xbuild
    ee.set_game('ee')
    target = xbuild.Target('macos-arm64')
    third = ENGINE / 'src/ThirdParty'
    inc = [xbuild.COMPAT, ENGINE / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
           *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    plat = xbuild.posix_module(target, target.out / 'game', API.parent, inc, ['-O1'])
    texts = {}
    for src in (API.parent / 'ageofai.c', API / 'messages.cpp', API / 'unit.cpp', API / 'player.cpp', API / 'ui.cpp',
                API / 'gen/messages.cpp', API / 'gen/player.cpp', API / 'gen/unit.cpp'):
        texts[src.relative_to(API.parent).as_posix()] = subprocess.check_output(
            [*plat.head(src, 'exe', ()), '-g0', '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes',
             '-o', '-', src], text=True, cwd=ENGINE)
    overrides, labels, conflicts, calls, external = openee64_check.inspect_ir(texts, plat)
    assert overrides == labels and not conflicts, (overrides ^ labels, conflicts)
    for tag in ('herd_update', 'energy_link', 'click_unit', 'discard_order', 'panel_commands', 'server_input',
                'client_input', 'editor_frame', 'main_multiplayer', 'sp_campaign', 'sp_civ', 'sp_learning',
                'sp_load', 'sp_menu', 'sp_random'):
        prefix = '#define AGE_NEXT_' + tag + ' "'
        name = (API / 'gen/next.h').read_text().split(prefix)[1].split('$next"')[0]
        assert name in overrides, tag
    for name in ('EEMSelectUnits', 'EEMUnselectAllUnits', 'EEMAddUnitsToSelectedGroup',
                 'EEMAddAndRemoveUnitsFromSelectedGroup'):
        assert any(name + '7ExecuteEv' in symbol for symbol in overrides), name
    expected = {
        'native_remove_attributes': {'civ_powers_step'},
        'native_herd_before': {'herd_area_install'}, 'native_herd_members': {'herd_before'},
        'herd_get_area': {'herd_before'}, 'herd_set_area': {'herd_before'}, 'unit_area': {'herd_before'},
        'native_server_send': {'sync_hook_server', 'god_cmd', 'hook_server_send'},
        'native_sp_buttons': {'player_name_install'}, 'native_main_multiplayer': {'mp_block_install'},
        'ui_action_queue_own': {'mp_allowed', 'mps_take', 'mps_host_start'},
        'patch_order_discard': {'godmode_install'}, 'patch_cp_is_human': {'godmode_install'},
        'patch_dropoff_check': {'godmode_install'}, 'patch_select_unit': {'godmode_install'},
        'patch_select_units_execute': {'godmode_install'}, 'patch_unselect_all_execute': {'godmode_install'},
        'patch_add_selected_execute': {'godmode_install'}, 'patch_toggle_selected_execute': {'godmode_install'},
        'select_unit_msg_send': {'god_click', 'hook_select_unit'}, 'server_order_seq_add': {'hook_select_unit'},
        'msg_changes_nothing': {'god_srv_send'}, 'ui_panel_again': {'playas_to', 'hook_select_unit'},
        'player_unselect_all': {'hook_order_discard'}, 'dropoff_check': {'hook_dropoff_check'},
        'native_wall_preview': {'cmd_wallghost'}, 'native_wall_line': {'hook_wall_ghosts'},
        'native_editor_frame': {'walls_install'}, 'native_energy_links': {'energy_walls_install'},
        'polygons_get_count': {'ws_skirt_make'},
        'rasterizer_create_polygon_array': {'ws_skirt_make'},
        'rasterizer_create_vertex_array': {'ws_skirt_make'},
    }
    for name, callers in expected.items():
        assert callers <= calls.get(name, set()), (name, callers, calls.get(name))
    assert not external.intersection(expected), external.intersection(expected)
    assert 'walls_install' in calls['ageofai_on_tick_end']
    retired = {'wx_make', 'wx_caps', 'patch_acquire', 'graphics_lock',
               'player_civ_attributes', 'patch_energy_wall_link', 'patch_editor_frame', 'patch_step_end', 'patch_herd_update',
               'patch_main_multiplayer', 'patch_sp_buttons', 'player_panel_is_human_ret_at', 'patch_server_send',
               'energy_wall_at_at', 'energy_wall_gate_end_at', 'energy_wall_get_links', 'energy_wall_set_links',
               'energy_wall_points_at', 'herd_update', 'player_name_wstring', 'settings_save', 'vector_free',
               'wall_line', 'wall_layout', 'wall_extend'}
    assert not retired.intersection(calls), retired.intersection(calls)
    print('PASS arm64 override chains and scoped simulation, wall and UI callers')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as path:
        fixture(Path(path))
    if args.check_target:
        check_target()
