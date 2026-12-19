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
for name in ('ageofai.c', 'api/render_parts.cpp'):
    source = ROOT / 'openee64' / name
    texts[name] = subprocess.check_output([*platform.head(source, 'exe', ()), '-g0', '-S', '-emit-llvm',
                                           '-Xclang', '-disable-llvm-passes', '-o', '-', source], cwd=ENGINE, text=True)
_, _, conflicts, calls, external = openee64_check.inspect_ir(texts, platform)
assert not conflicts, conflicts
unknown = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unknown, unknown
for name in ('native_copy_turn', 'native_resize_parts', 'native_write_part', 'native_part_angles'):
    assert name in calls, name

render = (ENGINE / 'src/Empire Earth/Graphics Thread/EERenderObject.cpp').read_text()
with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    parts = (ROOT / 'openee64/api/render_parts.cpp').read_text()
    copy = (ROOT / 'dll/engine/collect_copy.c').read_text()
    (out / 'parts.inc').write_text(parts[parts.index('// Turrets use'):] +
                                   copy[copy.index('internal int cp_grow'):copy.index('internal uint32_t cp_pool_add')])
    start = render.index('unsigned long theCount = theComplex->GetModel()->mTurretParts.size();')
    (out / 'stock.inc').write_text(render[start:render.index('\n        }', start)])
    exe = out / 'render_walk'
    subprocess.run(['clang++', '-std=c++17', '-ffp-contract=off', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', ROOT / 'openee64', '-I', ENGINE / 'include', '-I', out,
                    ROOT / 'tests/render_walk.cpp', '-o', exe], check=True)
    subprocess.run([exe], check=True)
print('render walk: stock part vectors, copied turns and full-width models passed')
