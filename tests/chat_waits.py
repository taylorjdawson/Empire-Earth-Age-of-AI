"""Exercise the native chat and synchronization policies and verify their generated arm64 chains."""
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
for src in (api.parent / 'ageofai.c', api / 'game.cpp', api / 'ui.cpp'):
    texts[src.name] = subprocess.check_output(
        [*plat.head(src, 'exe', ()), '-gline-tables-only', '-S', '-emit-llvm', '-Xclang',
         '-disable-llvm-passes', '-o', '-', src], text=True, cwd=engine)
overrides, labels, conflicts, calls, external = openee64_check.inspect_ir(texts, plat)
assert not conflicts, conflicts
unresolved = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unresolved, unresolved
names = dict(re.findall(r'#define AGE_NEXT_(\w+) "(.+?)\$next"', (api / 'gen/next.h').read_text()))
entries = {e['name']: e['kind'] for e in json.loads((game / 'overridable.json').read_text())}
for tag, kind in [('chat_name', 'presentation'), ('sim_wait', 'simulation'), ('send_wait', 'simulation')]:
    sym = names[tag]
    assert sym in labels & overrides and entries[sym] == kind, sym
    assert {sym, sym + '$base'} <= plat.exported
missing = set(re.findall(r'openee64_missing\("(\w+)"', (api / 'gen/missing.h').read_text()))
left = set(re.findall(r'extern "C" int (\w+)\(', (api / 'gen/left_out.cpp').read_text()))
for name, expected in {
    'native_chat_name': {'chat_install'},
    'patch_send_wait': {'chat_install', 'ctl_start'},
    'patch_sim_wait': {'chat_install', 'ctl_start'},
    'server_wait_any': {'hook_speed_send', 'hook_send_wait'},
    'ts_wait': {'hook_speed_wait', 'hook_sim_wait'},
    'server_get_waiting': {'hook_send_wait'},
}.items():
    assert calls[name] == expected and name not in external | missing | left, name
for name in ('patch_chat_line_draw_text', 'eeuic_chat_line_clip_at', 'eeuic_chat_line_get_drawn',
             'eeuic_chat_line_get_title', 'eeuic_chat_line_set_title', 'text_get_extent_left', 'text_get_extent_right',
             'text_set_string', 'WaitForMultipleObjects'):
    assert name not in calls, name
owners = {'hook_send_wait', 'hook_speed_send', 'hook_sim_wait', 'hook_speed_wait', 'chat_name_pieces',
          'chat_line_to', 'sim_drained', 'sim_started'}
assert not {n for n in missing | left if calls.get(n, set()) & owners}
print('PASS chat and two timing chains, real callers and generated arm64 ABI')


def body(src, start):
    i = src.index(start)
    return src[i:src.index('\n}', i) + 2]


def chain(file, start, last):
    text = (api / file).read_text()
    text = text[text.index('// over: ' + start):text.index('\n}', text.index(last)) + 2]
    return re.sub(r'extern "C" ([^\n]+\(\*sNext_.*?\))\n    __asm__\([^\n]+;', r'extern "C" { \1; }', text)


chat = (root / 'dll/voice/chat.c').read_text()
control = (root / 'dll/test/control.c').read_text()
ui = engine / 'src/Empire Earth/User Interface Thread'
main = (ui / 'EEUIFMainGame.cpp').read_text()
line = (ui / 'EEUICChatLine.cpp').read_text()
assert 'this->DisplayChatLine(inColor, inName, inText, inFlags);' in main
assert 'theName = "";' in body(main, 'void EEUIFMainGame::DisplayChatLine(')
assert '*this->mDrawnName = *this->mName;' in body(line, 'long EEUICChatLine::CopyData()')
assert 'if (!g_autotest && (!patch_sim_wait(hook_speed_wait) || !patch_send_wait(hook_speed_send))' in chat
assert 'if (g_set.vanilla_compatible) return;' in body(chat, 'internal void chat_install(')
assert 'patch_sim_wait(hook_sim_wait), b = patch_send_wait(hook_send_wait)' in control
assert '#define WAIT_TIMEOUT 258u' in (root / 'dll/base/os.h').read_text()
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'chains.inc').write_text('\n'.join([
        chain('ui.cpp', 'EEDrawChatName', 'void EEDrawChatName('),
        chain('game.cpp', 'RTSWaitForTimerTick', 'extern "C" LONG server_get_waiting('),
        body(line, 'long EEUICChatLine::DrawTextA()'),
        chat[chat.index('#define CHAT_ARROW'):chat.index('internal void chat_line_to(')],
        body(chat, 'internal int chat_name_pieces('),
        body(chat, 'internal long __thiscall hook_speed_wait('),
        body(chat, '#define SPEED_TICK_MS'),
        body(control, 'internal long __thiscall hook_sim_wait('),
        control[control.index('internal int sim_drained('):control.index('internal void run_on_game_thread(', control.index('internal int sim_drained('))],
    ]))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', api.parent, '-I', engine / 'include', '-I', out,
                    Path(__file__).with_suffix('.cpp'), '-o', out / 'test'], check=True)
    subprocess.run([out / 'test'], check=True)
print('PASS copied chat title, expiry, font lifetime, event priority, speed and autotest policies')
