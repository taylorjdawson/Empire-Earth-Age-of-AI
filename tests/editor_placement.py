"""Check the native editor call graph and run instrumented editor adapters after generation."""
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
assert {'editor_search_install', 'editor_undo_install', 'terrain_palette_install'} <= calls['install']
assert {'native_editor_units', 'patch_se_ghost_preview'} <= calls['editor_search_install']
assert {'native_editor_terrain', 'patch_mesh_color_table', 'patch_map_paint_colors'} <= calls['terrain_palette_install']
assert {'native_editor_preview', 'ghosts_enter', 'ghosts_leave', 'ep_block_fit'} <= calls['hook_ep_preview']
assert {'native_editor_retain'} <= calls['eu_make']
assert all('native_editor_release' in calls[name] for name in ('eu_clear', 'eu_settle'))
assert {'se_unit_delete_by_id', 'eu_make', 'eu_ground_set'} <= calls['eu_apply']
pending = [f for f in calls if f.startswith(('hook_ep_', 'hook_eu_', 'hook_tp_', 'hook_tf_', 'es_', 'ep_', 'tf_', 'tp_', 'eu_'))]
seen = set()
while pending:
    name = pending.pop()
    if name not in seen:
        seen.add(name)
        pending.extend(calls.get(name, ()))
assert not missing & seen, sorted(missing & seen)
assert {'native_editor_delete', 'native_color_slots', 'se_undo_queue', 'eesea_place_unit_run'} <= seen

# Check both sides of each generated entry against this host, including the next-body fallback.
compiled = '\n'.join(ir(api / path) for path in ['ui.cpp', 'unit.cpp', 'map.cpp', 'gen/editor.cpp', 'gen/map.cpp'])
tags = {'se_' + op for op in 'blank_map random_map place_unit place_wall place_gate delete move rotate paint_area paint_terrain paint_elevation paint_mountains undo redo ghost_preview quick_read'.split()}
tags |= {'map_paint_terrain', 'map_paint_colors', 'mesh_color_table', 'ambient_can_place', 'minimap_redraw'}
for tag in tags:
    assert re.search(r'@patch_' + tag + r'\(', source)
    assert re.search(r'^define .*@patch_' + tag + r'\(', compiled, re.M)
    path = next(p for p in ('gen/editor.cpp', 'gen/map.cpp', 'gen/next.h')
                if re.search(r'(?:sNext_|AGE_NEXT_)' + tag + r'\b', (api / p).read_text()))
    line = next(line for line in (api / path).read_text().splitlines()
                if re.search(r'(?:sNext_|AGE_NEXT_)' + tag + r'\b', line) and '$next' in line)
    symbol = re.search(r'"(_Z[^"]+)\$next"', line)[1]
    assert {symbol, symbol + '$base'} <= plat.exported
    assert re.search(r'^define .*@' + symbol + r'\(', compiled, re.M) and symbol + '$next' in compiled

unit = (api / 'unit.cpp').read_text()
ui = (api / 'ui.cpp').read_text()
mesh = (api / 'map.cpp').read_text()
palette = (root / 'dll/engine/terrain_palette.c').read_text(encoding='latin1')


def part(text, start, end):
    i = text.index(start)
    return text[i:text.index(end, i)]


bodies = [
    part(unit, 'extern "C" void native_editor_preview', 'extern "C" void native_editor_retain'),
    part(ui, 'extern "C" void se_undo_queue', 'static int (*sEditorRead)'),
    'namespace {\n' + part(ui, 'using UnitsMade =', 'extern "C" void editor_units_add_control'),
    part(ui, 'extern "C" void native_editor_delete', 'extern "C" ee_ui_control *native_editor_search'),
    part(mesh, 'extern "C" float *mesh_color(', 'extern "C" ee_color_type *native_editor_color_type'),
    part(palette, '#define TP_SLOTS', 'internal void tf_panel_init'),
    part(palette, 'internal void __thiscall hook_tp_color_table', '// the current map'),
]
place = (root / 'dll/engine/editor_place.c').read_text(encoding='latin1')
undo = (root / 'dll/engine/editor_undo.c').read_text(encoding='latin1')
logic = [
    part(place, 'internal void ep_block_grid(void *v, int rows, int columns) {', 'internal void __cdecl hook_ep_preview'),
    part(undo, '#define EU_STEPS', 'internal DWORD g_eu_stroke_at'),
    part(undo, 'struct eu_late {', 'internal int eu_by_id'),
    part(undo, 'internal void eu_step_free', '#define EU_MARGIN'),
    part(undo, 'struct eu_pair {', 'internal void eu_make'),
]
with tempfile.TemporaryDirectory() as folder:
    work = Path(folder)
    (work / 'logic.inc').write_text('\n'.join(logic))
    subprocess.run(['clang', '-std=c11', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', work, Path(__file__).with_suffix('.c'), '-o', work / 'logic'], check=True)
    subprocess.run([work / 'logic'], check=True)
    (work / 'editor.inc').write_text('\n'.join(bodies))
    subprocess.run(['clang++', '-std=c++20', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', api.parent, '-I', work, Path(__file__).with_suffix('.cpp'), '-o', work / 'editor'], check=True)
    subprocess.run([work / 'editor'], check=True)
print(f'PASS {len(tags)} editor entries, direct callers, panel lifetime, preview, undo and native palette')
