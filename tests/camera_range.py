"""Verify the camera and editor adapter ABI and execute the extracted policies offline."""
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
api = root / 'openee64/api'
engine = Path(os.environ['OPENEE64']).resolve()
sys.path[:0] = [str(engine / 'tools'), str(root / 'scripts/build')]
import ee
import openee64_check
import override_texts
import xbuild

ee.set_game('ee')
override_texts.use_itanium()
assert os.environ['OPENEE64_TARGET'] == 'macos-arm64'
target = xbuild.Target('macos-arm64')
game = target.out / 'game'
third = engine / 'src/ThirdParty'
inc = [xbuild.COMPAT, engine / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
       *[engine / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
plat = xbuild.posix_module(target, game, api.parent, inc, ['-O1'])
texts = {}
for src in (api.parent / 'ageofai.c', api / 'engine_display.cpp', api / 'ui.cpp'):
    texts[src.name] = subprocess.check_output(
        [*plat.head(src, 'exe', ()), '-gline-tables-only', '-S', '-emit-llvm', '-Xclang',
         '-disable-llvm-passes', '-o', '-', src], text=True, cwd=engine)
overrides, labels, conflicts, calls, external = openee64_check.inspect_ir(texts, plat)
assert not conflicts, conflicts
unresolved = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unresolved, unresolved
names = dict(re.findall(r'#define AGE_NEXT_(\w+) "(.+?)\$next"', (api / 'gen/next.h').read_text()))
entries = {e['name']: e['kind'] for e in json.loads((game / 'overridable.json').read_text())}
for name in ('camera_range', 'editor_form', 'editor_resize', 'camera_wheel', 'camera_keyboard',
             'camera_hot_key', 'camera_grab', 'camera_ground', 'cursor_ground', 'quake_camera', 'frame_idle',
             'edit_focus', 'form_push', 'form_swap', 'form_pop_to', 'form_pop', 'other_resize',
             'edge_update', 'edge_frame', 'edge_action'):
    sym = names[name]
    assert sym in labels & overrides and entries[sym] == 'presentation', name
    assert {sym, sym + '$base'} <= plat.exported
for name in ('camera_shape_open', 'camera_far_at', 'camera_eye_far_at', 'camera_fov_at', 'camera_lift_reach_set',
             'native_camera_publish', 'apply_editor_layout', 'native_resize_editor', 'editor_form_init',
             'key_scroll_new', 'toggle_perspective_new', 'ui_form_add_hotkey', 'ui_form_add_press_hotkey',
             'ui_form_add_ctrl_hotkey', 'patch_editor_form', 'patch_editor_resolution', 'patch_hot_key_zoom_execute',
             'patch_key_scroll_execute', 'patch_wheel_zoom_execute', 'patch_grab_scroll_execute',
             'eeuie_keyboard_scroll_execute', 'eeuie_wheel_zoom_execute', 'eeuie_grab_scroll_execute',
             'eeuie_hot_key_zoom_execute', 'native_camera_pitch', 'native_camera_focus', 'native_edge_scroll',
             'native_frame_wait', 'native_quake_camera', 'native_edit_focus', 'native_form_changes', 'native_form_next',
             'native_resize_other', 'patch_other_resolution', 'patch_camera_lift_z', 'patch_cursor_ground_z'):
    assert name in calls and name not in external, name
    assert f'openee64_missing("{name}"' not in (api / 'gen/missing.h').read_text(), name
    assert f'int {name}(' not in (api / 'gen/left_out.cpp').read_text(), name
retail = {'tnl_vb_sysmem', 'patch_camera_sight', 'patch_camera_tilt', 'patch_view_pitch', 'patch_click_unfollow',
          'patch_click_unlock', 'patch_edit_box_keyboard', 'patch_frame_mouse', 'patch_frame_sleep',
          'patch_minimap_copy_data', 'patch_minimap_queue', 'patch_minimap_scale', 'patch_quake_center',
          'patch_quake_look_at', 'patch_scroll_execute', 'patch_scroll_timer', 'patch_ui_form_ops'}
assert not retail.intersection(calls), retail.intersection(calls)
assert 'camera_install' in calls['native_economy_aoc']
c = texts['ageofai.c']
files = dict(re.findall(r'^!(\d+) = !DIFile\(filename: "([^"]+)"', c, re.M))
sites = dict(re.findall(r'^!(\d+) = distinct !DISubprogram\(.*?file: !(\d+)', c, re.M))
owners = {fn for fn, idx in re.findall(r'^define .*?@([\w.$]+)\(.*?!dbg !(\d+)', c, re.M)
          if files.get(sites.get(idx, ''), '').endswith(('engine/display.c', 'engine/camera.c', 'engine/quake_shake.c'))}
assert {'camera_install', 'frame_install', 'quake_shake_install'} <= owners
missing = set(re.findall(r'openee64_missing\("(\w+)"', (api / 'gen/missing.h').read_text()))
left = set(re.findall(r'extern "C" int (\w+)\(', (api / 'gen/left_out.cpp').read_text()))
unbound = {name for name, callers in calls.items() if callers & owners and name in missing | left}
assert not unbound, unbound
print('PASS twenty arm64 presentation chains and adapter signatures')


def body(src, name):
    return re.search(r'^internal [^\n]*\b' + name + r'\([^;\n]*\) \{.*?^}', src, re.M | re.S).group()


def adapter(src, start, last):
    text = (api / src).read_text()
    text = text[text.index('// over: ' + start):]
    end = text.index('\n}', text.index(last)) + 2
    # Supply local function-pointer variables for the loader's seven $next slots.
    return re.sub(r'extern "C" ([^\n]+\(\*sNext_.*?\))\n    __asm__\([^\n]+;', r'extern "C" { \1; }', text[:end])


with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)
    ui = (api / 'ui.cpp').read_text()
    shared = 'extern "C" void ui_form_add_press_hotkey('
    assert ui.count(shared) == 1
    hotkey = ui[ui.index(shared):ui.index('\n}', ui.index(shared)) + 2]
    camera = (root / 'dll/engine/camera.c').read_text()
    display = (root / 'dll/engine/display.c').read_text()
    (path / 'adapters.inc').write_text(hotkey + '\n' + adapter('engine_display.cpp', 'EEGetCameraRange', 'float EEGetCameraRange(')
                                       + '\n' + adapter('ui.cpp', 'EECreateEditorForm', 'uint32_t eeuie_grab_scroll_execute('))
    constants = re.findall(r'^#define CAM_(?:FAR_OLD|FAR_PER_TILE|FAR_PER_TILE_OWN|KEY_STEP) .*', camera, re.M)
    (path / 'constants.inc').write_text('\n'.join(constants))
    (path / 'policy.inc').write_text('\n'.join(
        [body(camera, name) for name in ('camera_far_write', 'camera_shape_write', 'camera_shape_frame',
                                         'hook_key_scroll_execute', 'hook_hot_key_zoom', 'hook_grab_scroll',
                                         'hook_wheel_zoom')]
        + [body(display, name) for name in ('hook_editor_form', 'hook_editor_resolution')]))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', api.parent, '-I', engine / 'include', '-I', path, Path(__file__).with_suffix('.cpp'),
                    '-o', path / 'test'], check=True)
    subprocess.run([path / 'test'], check=True)
print('PASS live camera range, editor lifecycle, input ownership and nested events')
