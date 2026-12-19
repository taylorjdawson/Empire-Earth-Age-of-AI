"""Trace diplomacy's reachable direct C calls before optimization against a generated arm64 pair."""
from collections import defaultdict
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

ee.set_game('ee')
t = xbuild.Target(target)
folder = root / 'openee64'
third = engine / 'src/ThirdParty'
inc = [xbuild.COMPAT, engine / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
       *[engine / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
plat = xbuild.posix_module(t, t.out / 'game', folder, inc, ['-O1'])


def compile_ir(unit):
    src = folder / unit
    return subprocess.check_output([*plat.head(src, 'exe', ()), '-g0', '-S', '-emit-llvm',
                                    '-Xclang', '-disable-llvm-passes', '-o', '-', src], text=True, cwd=engine)


calls = defaultdict(set)
ir = compile_ir('ageofai.c')
for line in ir.splitlines():
    if line.startswith('define '):
        fn = line.split('@', 1)[1].split('(', 1)[0]
    elif '@' in line and ('call ' in line or 'invoke ' in line):
        match = re.search(r'\b(?:call|invoke)\b.*?@([\w.$]+)\(', line)
        if match:
            calls[fn].add(match[1])
assert 'diplomacy_screen_install' in calls['install']
assert 'patch_diplomacy_button' in calls['diplomacy_screen_install']
assert re.search(r'@patch_diplomacy_button\([^()\n]*@hook_ds_button\)', ir)
assert {'ds_open', 'eeuiemg_display_diplomacy_execute'} <= calls['hook_ds_button']
assert {'ds_make', 'ds_place', 'ui_form_show'} <= calls['ds_open']
assert {'ui_form_new', 'ui_form_add_press_hotkey', 'ui_form_set_form_update_event',
        'uim_create_bitmap_for_scaled_control', 'ds_make_players', 'ds_make_amt',
        'ds_make_items', 'ds_make_conversation'} <= calls['ds_make']
assert {'chat_type_send', 'chat_pick_send', 'chat_send'} <= calls['ds_send_text']
assert 'text_label_new' in calls['ds_label']
missing = set(re.findall(r'openee64_missing\("(\w+)"', (folder / 'api/gen/missing.h').read_text()))
# Include callbacks passed by address as roots, as their edges are indirect.
roots = {'hook_ds_button', 'ds_edit_submit', 'ds_on_update', 'ds_on_button',
         'ds_on_close', 'ds_on_escape', 'ds_on_row', 'ds_on_send'}
assert roots <= calls.keys()
pending = list(roots)
seen = set()
while pending:
    name = pending.pop()
    if name not in seen:
        seen.add(name)
        pending.extend(calls.get(name, ()))
assert not missing & seen, sorted(missing & seen)
assert 'ds_send_text' in seen and 'ds_pics_scale' in seen
ui = compile_ir('api/ui.cpp')
messages = compile_ir('api/messages.cpp')
label = re.search(r'#define AGE_NEXT_diplomacy_button "([^"]+)\$next"', (folder / 'api/gen/next.h').read_text())[1]
assert 'define i64 @' + label + '(' in ui and label + '$next' in ui
# The host's virtual call must reach the marked entry, not its stock body.
host = t.out / 'game/obj/Empire_Earth__UI_Events__EEUIEMainGameEvents.cpp.entry.ll'
with host.open() as stream:
    table, = [line for line in stream if line.startswith('@_ZTV23EEUIEMGDisplayDiplomacy =')]
assert 'ptr @' + label + ',' in table and '$base' not in table
for name in ('EEMSelectPlayerChatType', 'EEMSelectCustomPlayerForChat'):
    table = '_ZTV' + str(len(name)) + name
    assert '@' + table in messages and table in plat.exported
print('PASS diplomacy C callers, no reachable direct missing bodies, button override and chat vtables')
