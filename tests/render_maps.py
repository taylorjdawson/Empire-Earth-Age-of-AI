"""After gen_openee64.py, run the production render maps and C collector offline."""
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
for name in ('ageofai.c', 'api/render_maps.cpp'):
    source = ROOT / 'openee64' / name
    texts[name] = subprocess.check_output([*platform.head(source, 'exe', ()), '-g0', '-S', '-emit-llvm',
                                           '-Xclang', '-disable-llvm-passes', '-o', '-', source], cwd=ENGINE, text=True)
_, _, conflicts, calls, external = openee64_check.inspect_ir(texts, platform)
assert not conflicts, conflicts
unknown = {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)}
assert not unknown, unknown
helpers = {'native_insert_unit', 'native_insert_tree', 'native_render_map', 'native_render_size', 'native_render_matches'}
assert helpers <= calls.keys() and not helpers & external
assert not {'engine_display_sort_maps_at', 'sort_map_insert', 'sort_map_clear', 'sort_map_clear_trees'} & calls.keys()

with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    code = (ROOT / 'openee64/api/render_maps.cpp').read_text()
    (out / 'maps.inc').write_text(code[code.index('// The collector'):])
    exe = out / 'render_maps'
    subprocess.run(['clang++', '-std=c++20', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', ROOT, '-I', ROOT / 'openee64', '-I', ENGINE / 'include', '-I', out,
                    ROOT / 'tests/render_maps.cpp', '-o', exe], check=True)
    subprocess.run([exe], check=True)
print('render maps: six lists, mirror, ordering, reuse, growth fallback, comparison and ABI passed')
