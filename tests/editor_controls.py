"""Run after generation against a linked arm64 host with the editor entries."""
from collections import defaultdict
from pathlib import Path
import os
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
api = root / 'openee64/api'
host = Path(os.environ['OPENEE64']).resolve()
sys.path.insert(0, str(host / 'tools'))
import ee
import xbuild

ee.set_game('ee')
target = xbuild.Target(os.environ['OPENEE64_TARGET'])
third = host / 'src/ThirdParty'
inc = [xbuild.COMPAT, host / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
       *[host / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
plat = xbuild.posix_module(target, target.out / 'game', api.parent, inc, ['-O1'])


def ir(path):
    return subprocess.check_output([*plat.head(path, 'exe', ()), '-g0', '-S', '-emit-llvm', '-Xclang',
                                    '-disable-llvm-passes', '-o', '-', path], cwd=host, text=True)


calls = defaultdict(set)
source = ir(api.parent / 'ageofai.c')
for line in source.splitlines():
    if line.startswith('define '):
        fn = line.split('@')[1].split('(')[0]
    match = re.search(r'\b(?:call|invoke)\b[^@]*@(\w+)\(', line)
    if match:
        calls[fn].add(match[1])
missing = set(re.findall(r'openee64_missing\("(\w+)"', (api / 'gen/missing.h').read_text()))
assert {'cards_install', 'editor_camera_install', 'editor_formation_install', 'editor_orders_install'} <= calls['install']
assert 'terrain_cliffs_install' in calls['terrain_palette_install']
assert {'native_editor_shift', 'native_editor_control', 'eo_order'} <= calls['hook_eo_up']
assert {'native_editor_order', 'msg_as_select', 'msg_as_begin', 'msg_as_end'} <= calls['eo_send']
assert 'native_editor_brush' in calls['hook_eu_se_paint_terrain'] & calls['hook_eu_se_paint_elevation']
assert {'native_editor_rgb', 'editor_terrain_add_control'} <= calls['tf_rgb']
assert {'tp_type_put', 'se_color_list_select'} <= calls['td_add_rgb']
pending = [f for f in calls if f.startswith(('hook_ec_', 'ec_', 'hook_eo_', 'eo_', 'hook_ef_', 'ef_',
                                            'hook_tc_', 'tc_', 'cards_', 'td_add_rgb', 'tf_rgb'))]
seen = set()
while pending:
    name = pending.pop()
    if name not in seen:
        seen.add(name)
        pending.extend(calls.get(name, ()))
assert not missing & seen, sorted(missing & seen)
assert {'native_editor_turn', 'native_editor_reload', 'native_card_counts', 'map_elevation_change',
        'eeseuic_command_units_mouse_move', 'eeuic_command_units_mouse_move', 'select_these_send'} <= seen

compiled = '\n'.join(ir(api / path) for path in ['ui.cpp', 'messages.cpp', 'map.cpp', 'gen/editor.cpp',
                                                 'gen/map.cpp', 'gen/ui_forms.cpp'])
tags = set("""icon_bar_refresh icon_bar_draw_text icon_bar_left_up icon_bar_right_up status_button_draw_text
se_command_up se_command_move home_rotation_execute editor_open editor_opening_mode disable_mouse_move_execute
rotate_camera_execute rotate_free free_turn editor_camera editor_camera_floor camera_eye_z map_elevation_change
map_cliff_pass_paint mesh_set_color_set mesh_set_water_color_set map_set_texture_load map_set_texture_cliff
map_cliff_remove map_cliff_pass_load""".split())
# Three camera policies share an installer. Both brushes dispatch through one UpdateCliffs entry.
for tag in (tags - {'editor_opening_mode', 'editor_camera_floor'}) | {'map_cliff_pass_elevation'}:
    assert re.search(r'@patch_' + tag + r'\(', source), tag
    assert re.search(r'^define .*@patch_' + tag + r'\(', compiled, re.M), tag
labels = '\n'.join((api / 'gen' / path).read_text() for path in ('next.h', 'editor.cpp', 'ui_forms.cpp'))
for tag in tags:
    line = next(line for line in labels.splitlines() if re.search(r'(?:sNext_|AGE_NEXT_)' + tag + r'\b', line)
                and '$next' in line)
    symbol = re.search(r'"(_Z[^"]+)\$next"', line)[1]
    assert {symbol, symbol + '$base'} <= plat.exported, tag
    assert re.search(r'^define .*@' + symbol + r'\(', compiled, re.M) and symbol + '$next' in compiled, tag


def body(text, start):
    i = text.index(start)
    return text[i:text.index('\n}', i) + 2]


ui = (api / 'ui.cpp').read_text()
mesh = (api / 'map.cpp').read_text()
messages = (api / 'messages.cpp').read_text()
bodies = [body(ui, fn) for fn in ['static GERectangle controlRectangle(', 'extern "C" void ui_form_draw_clipped_text(',
                                  'extern "C" void native_editor_turn(', 'extern "C" int native_card_counts(',
                                  'extern "C" int native_card_base_text(', 'extern "C" int native_card_kinds(']]
bodies.extend(body(messages, fn) for fn in ['extern "C" void native_editor_order(', 'extern "C" int select_these_send('])
bodies += [mesh[mesh.index('using EditorPass ='):mesh.index('extern "C" int patch_map_set_texture_load(')],
           body(mesh, 'void EEMap::UpdateCliffs('), body(mesh, 'extern "C" void map_cliff_pass('),
           body(mesh, 'void EERemoveCliffTile('), body(mesh, 'void RTSMap::Raise(')]
dialog = (root / 'dll/engine/terrain_dialog.c').read_text(encoding='latin1')
bodies += [body(dialog, 'internal int td_add_rgb('),
           'namespace {\n' + ui[ui.index('class RGBEnter final'):ui.index('extern "C" ee_ui_control *native_editor_rgb(')]]
with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    (folder / 'controls.inc').write_text('\n'.join(bodies))
    exe = folder / 'controls'
    subprocess.run(['clang++', '-std=c++20', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', folder, Path(__file__).with_suffix('.cpp'), '-o', exe], check=True)
    subprocess.run([exe], check=True)
print(f'PASS {len(tags)} editor and card entries, direct callers, brush nesting, turn rollback, orders, RGB lifetime and clipping')
