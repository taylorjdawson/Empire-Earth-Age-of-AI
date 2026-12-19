"""Verify the test harness callers, linked host entries and original dispatch using instrumented objects."""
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
for caller, expected in {
    "skip_intro_movies": "patch_skip_intro", "ctl_start": "patch_save_done_pop patch_phys_step",
    "install_srand": "patch_srand", "start_hook": "patch_start_exec", "trace_start": "native_trace_orders",
    "sync_trace_start": "phys_step_hooked_by", "hook_phys_step": "physics_step", "hook_start_exec": "start_msg_execute",
    "tr_train_citizens": "native_balance_production", "tr_hunt": "tr_targets", "tr_farms": "tr_targets",
    "tr_targets": "native_trace_targets", "eco_food": "native_test_hunt", "cmd_foodcheck": "native_test_drop",
    "cmd_camera": "native_test_center", "cmd_save": "native_test_save", "cmd_fmove": "native_test_stop",
    "cmd_uifire": "native_test_select", "cmd_spawn": "native_test_unit", "cmd_spawnline": "native_test_unit",
    "cmd_continent": "native_test_path_area", "cmd_aitoggle": "native_test_computer",
}.items():
    assert set(expected.split()) <= calls[caller], caller
    assert not missing & calls[caller], (caller, missing & calls[caller])

tags = 'phys_step srand start_exec save_done_pop skip_intro train_citizens gather'.split()
compiled = '\n'.join(ir(api / path) for path in ['world.cpp', 'messages.cpp', 'ai_managers.cpp',
                                                 'ui.cpp', 'map.cpp', 'player.cpp', 'unit.cpp'])
labels = (api / 'gen/next.h').read_text()
assert '_ZN9EEPhysics4TickEv$next' not in labels
for tag in tags:
    symbol = re.search(r'#define AGE_NEXT_' + tag + r' "(_Z[^"]+)\$next"', labels)[1]
    assert {symbol, symbol + '$base'} <= plat.exported, tag
    assert re.search(r'^define .*@' + symbol + r'\(', compiled, re.M) and symbol + '$next' in compiled, tag
    if tag == 'phys_step':
        assert 'RunSimulationTick' in symbol
for name in set.union(*calls.values()):
    if name.startswith(('native_test_', 'native_trace_')) or name == 'native_balance_production':
        assert re.search(r'^define .*@' + name + r'\(', compiled, re.M), name

# Substitute only the engine and the linker-provided next pointers.
bodies = []
for filename, start, last in [('world.cpp', '// One dispatch per physical tick', 'void EESeedGameRandom('),
                        ('messages.cpp', 'extern "C" void (*sNext_start_exec)', 'int native_test_save('),
                        ('ai_managers.cpp', 'extern "C" void (*sNext_gather)', 'int native_trace_targets('),
                        ('ui.cpp', 'extern "C" void *ui_control_select_event(', 'int native_test_select(')]:
    text = (api / filename).read_text()
    end = text.index('\n}', text.index(last, text.index(start))) + 2
    body = re.sub(r'extern "C" void \(\*sNext_\w+\)\([^;]*?;\n', '', text[text.index(start):end])
    bodies.append(re.sub(r'^#include .*', '', body, flags=re.M))
with tempfile.TemporaryDirectory() as tmp:
    folder = Path(tmp)
    (folder / 'harness.inc').write_text('\n'.join(bodies))
    exe = folder / 'harness'
    subprocess.run(['clang++', '-std=c++20', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', folder, '-I', api.parent, Path(__file__).with_suffix('.cpp'), '-o', exe], check=True)
    subprocess.run([exe], check=True)
print('PASS harness callers, seven native entries, tick dispatch, seed, orders, vectors, actions and UI events')
