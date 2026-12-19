"""After gen_openee64.py, run the production visible walk and part storage offline."""
import os
import re
from pathlib import Path
import subprocess
import tempfile
import sys

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path(os.environ['OPENEE64']).resolve()
assert os.environ['OPENEE64_TARGET'] == 'macos-arm64'

# Check the whole production unit against actual engine headers before isolating it.
sys.path[:0] = [str(ENGINE / 'tools'), str(ROOT / 'scripts/build')]
import ee
import xbuild
import openee64_check
import override_texts
ee.set_game('ee')
target = xbuild.Target('macos-arm64')
includes = [xbuild.COMPAT, ENGINE / 'include',
            *[ENGINE / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
            *[ENGINE / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
platform = xbuild.posix_module(target, target.out / 'game', ROOT / 'openee64', includes, ['-O1'])
override_texts.use_itanium()
texts = {}
for name in ('ageofai.c', 'api/render_parts.cpp', 'api/render_walk.cpp'):
    source = ROOT / 'openee64' / name
    texts[name] = subprocess.check_output([*platform.head(source, 'exe', ()), '-g0', '-S', '-emit-llvm',
                                           '-Xclang', '-disable-llvm-passes', '-o', '-', source], cwd=ENGINE, text=True)
_, _, conflicts, calls, external = openee64_check.inspect_ir(texts, platform)
assert not conflicts, conflicts
unknown = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unknown, unknown
for name in ('native_copy_turn', 'native_resize_parts', 'native_write_part', 'native_part_angles',
             'native_reserve_picker', 'patch_visible_walk', 'native_collect_live', 'native_visible_begin', 'native_visible_end',
             'native_read_frame', 'native_slot', 'native_first_unit', 'native_first_memory', 'native_morale'):
    assert name in calls, name

assert calls['native_reserve_picker'] == {'draw_many_install'}
assert 'patch_pick_listed' not in calls
render = (ENGINE / 'src/Empire Earth/Graphics Thread/EERenderObject.cpp').read_text()
with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    parts = (ROOT / 'openee64/api/render_parts.cpp').read_text()
    copy = (ROOT / 'dll/engine/collect_copy.c').read_text()
    (out / 'parts.inc').write_text(parts[parts.index('// Turrets use'):] +
                                   copy[copy.index('internal int cp_grow'):copy.index('internal uint32_t cp_pool_add')])
    start = render.index('unsigned long theCount = theComplex->GetModel()->mTurretParts.size();')
    (out / 'stock.inc').write_text(render[start:render.index('\n        }', start)])
    header = (ENGINE / 'include/ee/EERenderObject.h').read_text()
    (out / 'context.inc').write_text('struct EEVisibleWalk {' + header.split('struct EEVisibleWalk {', 1)[1].split('};', 1)[0] + '};')
    stock = render.split('void EERenderObject::WalkVisibleTiles(', 1)[1].split('\n}', 1)[0]
    (out / 'stock_walk.inc').write_text('void EERenderObject::stock(' + stock + '\n}')
    cpp = (ROOT / 'openee64/api/render_walk.cpp').read_text()
    live = cpp[cpp.index('extern "C" { typedef'):cpp.index('// Read the host')] + cpp[cpp.index('// A local diagnostic'):]
    (out / 'live.inc').write_text('\n'.join(line for line in live.splitlines() if '__asm__' not in line))
    c = (ROOT / 'dll/engine/collect.c').read_text()
    (out / 'gate.inc').write_text(c[c.index('internal int collect_at(void *owner'):].split('\n}', 1)[0] + '\n}')
    for test in ('render_walk', 'render_live'):
        exe = out / test
        subprocess.run(['clang++', '-std=c++17', '-ffp-contract=off', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all', '-I', ROOT / 'openee64', '-I', ENGINE / 'include', '-I', out,
                        ROOT / 'tests' / (test + '.cpp'), '-o', exe], check=True)
        subprocess.run([exe], check=True)
print('render walk: stock part vectors, copied turns and models, stock walk, mode guards, frame and slot ownership passed')
